// GDB remote serial protocol target adapter.
//
// The adapter owns a TCP connection to a program that speaks RSP (gdbserver,
// qemu -g, lldb-server gdbserver) and maps the DebugAdapter operations onto
// protocol packets. Everything the server sends is untrusted: the framing
// decoder and every reply parser are bounded and checked
// (gdb_remote_protocol.h).

#include "donkey/debug/gdb_remote.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#include "donkey/debug/condition.h"
#include "donkey/decode/decode.h"
#include "gdb_remote_protocol.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace donkey::debug {

namespace {

#if defined(_WIN32)
using SocketHandle = SOCKET;
constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
int last_socket_error() {
  return WSAGetLastError();
}
void close_socket(SocketHandle socket) {
  ::closesocket(socket);
}
bool socket_in_progress(int error) {
  return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS;
}
bool socket_interrupted(int error) {
  return error == WSAEINTR;
}
#else
using SocketHandle = int;
constexpr SocketHandle kInvalidSocket = -1;
int last_socket_error() {
  return errno;
}
void close_socket(SocketHandle socket) {
  ::close(socket);
}
bool socket_in_progress(int error) {
  return error == EINPROGRESS || error == EAGAIN || error == EWOULDBLOCK;
}
bool socket_interrupted(int error) {
  return error == EINTR;
}
#endif

/// A peer that closes mid-flood must surface as a write diagnostic, not as
/// SIGPIPE terminating the process (where the platform offers the choice).
#if defined(MSG_NOSIGNAL)
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif

std::string socket_error_text(int error) {
  std::error_code code(error, std::system_category());
  std::string text = code.message();
  if (text.empty()) {
    text = "socket error " + std::to_string(error);
  }
  return text;
}

/// One-time socket library setup. On Windows WSAStartup is never undone: the
/// library may outlive any adapter, and cleanup at process exit would race
/// with sockets other components still hold.
bool ensure_sockets() {
#if defined(_WIN32)
  static const bool ready = [] {
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
  }();
  return ready;
#else
  return true;
#endif
}

bool set_blocking(SocketHandle socket, bool blocking) {
#if defined(_WIN32)
  u_long mode = blocking ? 0 : 1;
  return ::ioctlsocket(socket, FIONBIO, &mode) == 0;
#else
  const int flags = ::fcntl(socket, F_GETFL, 0);
  if (flags < 0) {
    return false;
  }
  return ::fcntl(socket, F_SETFL, blocking ? (flags & ~O_NONBLOCK) : (flags | O_NONBLOCK)) == 0;
#endif
}

/// A blocking-with-timeout TCP byte stream. Timeouts are implemented with
/// select() so the same code runs on Windows and POSIX.
class TcpTransport final : public remote::Transport {
 public:
  explicit TcpTransport(SocketHandle socket) : socket_(socket) {}
  ~TcpTransport() override { close(); }
  TcpTransport(const TcpTransport&) = delete;
  TcpTransport& operator=(const TcpTransport&) = delete;

  Result<std::size_t> read(std::span<std::byte> buffer, int timeout_ms) override {
    if (socket_ == kInvalidSocket) {
      return disconnected<std::size_t>();
    }
    while (true) {
      fd_set read_set;
      FD_ZERO(&read_set);
      FD_SET(socket_, &read_set);
      timeval timeout{};
      timeval* timeout_ptr = nullptr;
      if (timeout_ms >= 0) {
        timeout.tv_sec = timeout_ms / 1000;
        timeout.tv_usec = (timeout_ms % 1000) * 1000;
        timeout_ptr = &timeout;
      }
#if defined(_WIN32)
      const int ready = ::select(0, &read_set, nullptr, nullptr, timeout_ptr);
#else
      const int ready =
          ::select(static_cast<int>(socket_) + 1, &read_set, nullptr, nullptr, timeout_ptr);
#endif
      if (ready == 0) {
        return make_error<std::size_t>(Status::InternalError, "debug.rsp_timeout",
                                       "the GDB server did not answer in time");
      }
      if (ready < 0) {
        const int error = last_socket_error();
        if (socket_interrupted(error)) {
          continue;
        }
        return make_error<std::size_t>(
            Status::InternalError, "debug.rsp_socket",
            "waiting for the GDB server failed: " + socket_error_text(error));
      }
      const int received = ::recv(socket_, reinterpret_cast<char*>(buffer.data()),
                                  static_cast<int>(buffer.size()), 0);
      if (received == 0) {
        return std::size_t{0};
      }
      if (received < 0) {
        const int error = last_socket_error();
        if (socket_interrupted(error)) {
          continue;
        }
        return make_error<std::size_t>(
            Status::InternalError, "debug.rsp_socket",
            "reading from the GDB server failed: " + socket_error_text(error));
      }
      return static_cast<std::size_t>(received);
    }
  }

  Result<bool> write(std::span<const std::byte> data) override {
    if (socket_ == kInvalidSocket) {
      return disconnected<bool>();
    }
    std::size_t sent = 0;
    while (sent < data.size()) {
      const int written = ::send(socket_, reinterpret_cast<const char*>(data.data() + sent),
                                 static_cast<int>(data.size() - sent), kSendFlags);
      if (written < 0) {
        const int error = last_socket_error();
        if (socket_interrupted(error)) {
          continue;
        }
        return make_error<bool>(Status::InternalError, "debug.rsp_socket",
                                "writing to the GDB server failed: " + socket_error_text(error));
      }
      if (written == 0) {
        return make_error<bool>(Status::InternalError, "debug.rsp_socket",
                                "the GDB server closed the connection");
      }
      sent += static_cast<std::size_t>(written);
    }
    return true;
  }

  void close() noexcept override {
    if (socket_ != kInvalidSocket) {
      close_socket(socket_);
      socket_ = kInvalidSocket;
    }
  }

 private:
  template <typename T>
  static Result<T> disconnected() {
    return make_error<T>(Status::InvalidInput, "debug.rsp_disconnected",
                         "the GDB server connection is closed");
  }

  SocketHandle socket_;
};

bool connect_socket(SocketHandle socket, const addrinfo* address, int timeout_ms,
                    std::string& error) {
  if (!set_blocking(socket, false)) {
    error = "the socket cannot be made non-blocking";
    return false;
  }
  if (::connect(socket, address->ai_addr, static_cast<int>(address->ai_addrlen)) != 0) {
    const int connect_error = last_socket_error();
    if (!socket_in_progress(connect_error)) {
      error = socket_error_text(connect_error);
      return false;
    }
    fd_set write_set;
    FD_ZERO(&write_set);
    FD_SET(socket, &write_set);
    timeval timeout{};
    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;
    const int ready = ::select(static_cast<int>(socket) + 1, nullptr, &write_set, nullptr,
                               timeout_ms >= 0 ? &timeout : nullptr);
    if (ready == 0) {
      error = "the connection timed out";
      return false;
    }
    if (ready < 0) {
      const int select_error = last_socket_error();
      if (!socket_interrupted(select_error)) {
        error = socket_error_text(select_error);
        return false;
      }
    }
    int pending = 0;
    socklen_t length = sizeof(pending);
    if (::getsockopt(socket, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&pending), &length) !=
        0) {
      error = socket_error_text(last_socket_error());
      return false;
    }
    if (pending != 0) {
      error = socket_error_text(pending);
      return false;
    }
  }
  set_blocking(socket, true);  // best effort; reads use select() anyway
  return true;
}

Result<std::unique_ptr<remote::Transport>> connect_transport(const std::string& host,
                                                             std::uint16_t port, int timeout_ms) {
  using TransportResult = Result<std::unique_ptr<remote::Transport>>;
  if (!ensure_sockets()) {
    return make_error<std::unique_ptr<remote::Transport>>(
        Status::InternalError, "debug.rsp_socket_init", "the socket library could not start");
  }
  addrinfo hints{};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  addrinfo* resolved = nullptr;
  const std::string service = std::to_string(port);
  const int status = ::getaddrinfo(host.c_str(), service.c_str(), &hints, &resolved);
  if (status != 0 || resolved == nullptr) {
    return make_error<std::unique_ptr<remote::Transport>>(
        Status::InvalidInput, "debug.rsp_resolve_failed", "cannot resolve " + host + ":" + service);
  }
  std::string last_error;
  std::unique_ptr<remote::Transport> transport;
  for (addrinfo* address = resolved; address != nullptr && !transport; address = address->ai_next) {
    const SocketHandle socket =
        ::socket(address->ai_family, address->ai_socktype, address->ai_protocol);
    if (socket == kInvalidSocket) {
      last_error = socket_error_text(last_socket_error());
      continue;
    }
    std::string error;
    if (!connect_socket(socket, address, timeout_ms, error)) {
      last_error = error;
      close_socket(socket);
      continue;
    }
    int one = 1;
    ::setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one),
                 sizeof(one));
    transport = std::make_unique<TcpTransport>(socket);
  }
  ::freeaddrinfo(resolved);
  if (!transport) {
    return make_error<std::unique_ptr<remote::Transport>>(
        Status::InternalError, "debug.rsp_connect_failed",
        "cannot connect to " + host + ":" + service +
            (last_error.empty() ? std::string() : ": " + last_error));
  }
  return TransportResult(std::move(transport));
}

}  // namespace

struct GdbRemoteAdapter::Impl {
  static constexpr std::size_t kMaxMemoryRead = 16 * 1024 * 1024;
  static constexpr std::size_t kMaxXml = 256 * 1024;
  static constexpr std::size_t kMaxXfer = 1024 * 1024;
  static constexpr std::size_t kMaxXferFiles = 32;
  static constexpr int kMaxXferDepth = 8;
  static constexpr std::size_t kMaxWatchpoints = 64;

  using WatchKey = std::tuple<std::uint8_t, std::uint64_t, std::uint8_t>;

  static std::optional<char> watch_packet_type(WatchKind kind) noexcept {
    switch (kind) {
      case WatchKind::Write:
        return '2';
      case WatchKind::Read:
        return '3';
      case WatchKind::ReadWrite:
        return '4';
    }
    return std::nullopt;
  }

  static std::size_t watch_kind_index(WatchKind kind) noexcept {
    switch (kind) {
      case WatchKind::Write:
        return 0;
      case WatchKind::Read:
        return 1;
      case WatchKind::ReadWrite:
        return 2;
    }
    return 0;
  }

  GdbRemoteEndpoint endpoint;
  SessionState state = SessionState::Disconnected;
  AddressTranslator translator;
  std::unique_ptr<remote::Client> client;
  remote::ServerFeatures features;
  std::optional<remote::TargetDescription> description;
  bool registers_loaded = false;
  bool little_endian = true;
  std::size_t pointer_size = 8;
  std::string architecture;
  bool vcont = false;
  StopInfo stop;
  std::uint64_t current_thread = 0;
  std::uint64_t next_breakpoint_id = 1;
  std::map<std::uint64_t, std::uint64_t> breakpoint_ids;          // id -> address
  std::map<std::uint64_t, std::uint64_t> breakpoint_addresses;    // address -> id
  std::map<std::uint64_t, BreakCondition> breakpoint_conditions;  // address -> condition
  std::map<std::uint64_t, std::uint64_t> breakpoint_hits;         // id -> hit count
  std::uint64_t next_watchpoint_id = 1;
  std::map<std::uint64_t, Watchpoint> watchpoints;  // id -> watchpoint
  std::map<WatchKey, std::uint64_t> watchpoint_keys;
  // Tracks whether Z2 (write), Z3 (read) or Z4 (access) has been accepted by
  // the current server with "OK". Stays false until proven supported, and
  // resets to false if that packet later gets an empty reply or on close.
  std::array<bool, 3> watchpoint_supported{};
  bool pending_step = false;
  /// The conditional breakpoint a silent step has disarmed and not yet armed
  /// again. It outlives a step that timed out, so the later stop re-arms it.
  std::optional<std::uint64_t> silent_step_address;

  void forget_breakpoint(std::uint64_t address) {
    const auto id = breakpoint_addresses.find(address);
    if (id != breakpoint_addresses.end()) {
      breakpoint_hits.erase(id->second);
      breakpoint_ids.erase(id->second);
      breakpoint_addresses.erase(id);
    }
    breakpoint_conditions.erase(address);
  }

  void reset_watchpoints() {
    // Keep `next_watchpoint_id` monotonically increasing across reconnections so a stale
    // removal handle from an earlier connection can never match a watch on the new one.
    watchpoints.clear();
    watchpoint_keys.clear();
    watchpoint_supported.fill(false);
  }

  void invalidate_connection() {
    if (client) {
      client->close();
      client.reset();
    }
    reset_watchpoints();
    state = SessionState::Error;
  }

  bool disarm_watchpoints_for_close() {
    bool synced = true;
    if (client && state == SessionState::Stopped) {
      for (const auto& [id, watch] : watchpoints) {
        (void)id;
        if (const auto type = watch_packet_type(watch.kind)) {
          const std::string packet = std::string("z") + *type + "," +
                                     remote::hex_encode(watch.address) + "," +
                                     remote::hex_encode(watch.length);
          if (auto reply = client->request(packet); !reply) {
            // Stop immediately on timeout/transport failure so cleanup is bounded and a
            // delayed reply can never be consumed by a subsequent `D` command.
            client->close();
            client.reset();
            synced = false;
            break;
          }
        }
      }
    }
    watchpoints.clear();
    watchpoint_keys.clear();
    watchpoint_supported.fill(false);
    return synced;
  }

  [[nodiscard]] bool connected() const noexcept { return client != nullptr; }

  Result<bool> require_connected(const char* action) const {
    if (!connected()) {
      return make_error<bool>(Status::InvalidInput, "debug.rsp_not_connected",
                              std::string(action) + " needs a connected GDB remote target");
    }
    return true;
  }

  Result<bool> require_stopped(const char* action) const {
    if (!connected()) {
      return make_error<bool>(Status::InvalidInput, "debug.rsp_not_connected",
                              std::string(action) + " needs a connected GDB remote target");
    }
    if (state != SessionState::Stopped) {
      return make_error<bool>(Status::InvalidInput, "debug.not_stopped",
                              std::string(action) + " needs a stopped target");
    }
    return true;
  }

  static Result<bool> unexpected_reply(const char* what, const std::string& reply) {
    if (!reply.empty() && reply[0] == 'E') {
      return make_error<bool>(
          Status::InternalError, "debug.rsp_remote_error",
          std::string(what) + " was refused by the GDB server (error " + reply.substr(1) + ")");
    }
    return make_error<bool>(Status::InternalError, "debug.rsp_unexpected_reply",
                            std::string(what) + " got an unexpected reply: " + reply.substr(0, 32));
  }

  /// The described register with this name, if any. Empty names never match:
  /// a description may contain unnamed registers, but they are not addressable
  /// by name. This is the one name-to-number mapping shared by `g`, `p`, `P`
  /// and `G`.
  [[nodiscard]] const remote::TargetRegister* find_register(std::string_view name) const {
    if (name.empty() || !description) {
      return nullptr;
    }
    for (const remote::TargetRegister& reg : description->registers) {
      if (reg.name == name) {
        return &reg;
      }
    }
    return nullptr;
  }

  /// Split a `g` reply into one hexadecimal field per described register, in
  /// description order (the same layout `p` replies to one by one and `G`
  /// sends back). With `require_complete` a reply holding fewer registers is
  /// an error; otherwise a reply ending exactly on a register boundary may
  /// hold a prefix of the set, as `read_registers` has always allowed. A
  /// reply ending mid-field or running past the described set is an error
  /// either way.
  [[nodiscard]] Result<std::vector<std::string_view>> split_register_fields(
      std::string_view payload, bool require_complete) const {
    using Fields = std::vector<std::string_view>;
    std::vector<std::string_view> fields;
    if (!description) {
      return make_error<Fields>(Status::Unsupported, "debug.rsp_no_register_description",
                                "the target does not describe its registers");
    }
    fields.reserve(description->registers.size());
    std::size_t pos = 0;
    for (const remote::TargetRegister& reg : description->registers) {
      const std::size_t bytes = reg.size_bytes();
      if (bytes == 0) {
        fields.emplace_back();
        continue;
      }
      if (pos + bytes * 2 > payload.size()) {
        if (require_complete) {
          return make_error<Fields>(Status::InternalError, "debug.rsp_register_mismatch",
                                    "the g reply is shorter than the register description "
                                    "(register `" +
                                        reg.name + "` is missing)");
        }
        if (pos != payload.size()) {
          return make_error<Fields>(
              Status::InternalError, "debug.rsp_register_mismatch",
              "the g reply ends in the middle of register `" + reg.name + "`");
        }
        break;  // the server returned only the registers it has
      }
      fields.push_back(payload.substr(pos, bytes * 2));
      pos += bytes * 2;
    }
    if (pos < payload.size()) {
      return make_error<Fields>(Status::InternalError, "debug.rsp_register_mismatch",
                                "the g reply is longer than the register description");
    }
    return fields;
  }

  /// Decode one register field (a `g` slice or a whole `p` reply) in the
  /// target byte order. An `x`-marked field is unavailable and yields no
  /// value; a field wider than 64 bits is consumed but yields no value
  /// either, because `RegisterValue` cannot carry it.
  [[nodiscard]] Result<std::optional<std::uint64_t>> decode_register_value(
      std::string_view text, std::size_t bytes) const {
    const bool unavailable =
        std::any_of(text.begin(), text.end(), [](char c) { return c == 'x' || c == 'X'; });
    if (unavailable) {
      return std::optional<std::uint64_t>{};
    }
    auto decoded = remote::hex_decode(text);
    if (!decoded) {
      return Result<std::optional<std::uint64_t>>(decoded.diagnostic());
    }
    if (bytes == 0 || bytes > 8) {
      return std::optional<std::uint64_t>{};
    }
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < decoded.value().size(); ++i) {
      const std::size_t index = little_endian ? i : decoded.value().size() - 1 - i;
      value |= std::to_integer<std::uint64_t>(decoded.value()[i]) << (8 * index);
    }
    return std::optional<std::uint64_t>(value);
  }

  /// Encode one register value at the described width, for `P` and `G`.
  /// A value that does not fit is refused rather than silently truncated.
  [[nodiscard]] Result<std::string> encode_register_value(std::uint64_t value,
                                                          const remote::TargetRegister& reg) const {
    const std::size_t bytes = reg.size_bytes();
    if (bytes == 0) {
      return make_error<std::string>(Status::Unsupported, "debug.register_too_wide",
                                     "register `" + reg.name + "` has zero size");
    }
    if (bytes > 8) {
      return make_error<std::string>(Status::Unsupported, "debug.register_too_wide",
                                     "register `" + reg.name + "` is wider than 64 bits");
    }
    if (bytes < 8 && (value >> (bytes * 8)) != 0) {
      return make_error<std::string>(Status::InvalidInput, "debug.register_value_overflow",
                                     "the value does not fit in register `" + reg.name + "` (" +
                                         std::to_string(bytes) + " bytes)");
    }
    return remote::hex_encode(value, bytes, little_endian);
  }

  Result<std::string> read_xfer(const std::string& object, const std::string& annex,
                                std::size_t max_total) {
    std::string out;
    constexpr std::size_t kChunk = 0x400;
    while (true) {
      if (out.size() >= max_total) {
        return make_error<std::string>(Status::ResourceLimit, "debug.rsp_xfer_limit",
                                       "the transferred object is larger than the limit");
      }
      const std::size_t length = std::min(kChunk, max_total - out.size());
      const std::string packet = "qXfer:" + object + ":read:" + annex + ":" +
                                 remote::hex_encode(out.size()) + "," + remote::hex_encode(length);
      auto reply = client->request(packet);
      if (!reply) {
        return reply;
      }
      const std::string& payload = reply.value();
      if (payload.empty()) {
        return out;  // the object is not supported; the caller decides what that means
      }
      if (payload[0] == 'E') {
        return make_error<std::string>(
            Status::Unsupported, "debug.rsp_xfer_refused",
            "the GDB server refused qXfer:" + object + " (error " + payload.substr(1) + ")");
      }
      if (payload[0] != 'm' && payload[0] != 'l') {
        return make_error<std::string>(Status::InvalidInput, "debug.rsp_malformed",
                                       "a qXfer reply must start with m or l");
      }
      out.append(payload, 1, std::string::npos);
      if (payload[0] == 'l') {
        break;
      }
      if (payload.size() == 1) {
        return make_error<std::string>(Status::InvalidInput, "debug.rsp_malformed",
                                       "a qXfer chunk is empty but promises more");
      }
    }
    return out;
  }

  Result<bool> load_registers() {
    if (registers_loaded) {
      return true;
    }
    if (!features.xfer_features) {
      return make_error<bool>(
          Status::Unsupported, "debug.rsp_no_register_description",
          "the target does not describe its registers (no qXfer:features:read)");
    }
    auto main = read_xfer("features", "target.xml", kMaxXml);
    if (!main) {
      return Result<bool>(main.diagnostic());
    }
    if (main.value().empty()) {
      return make_error<bool>(Status::Unsupported, "debug.rsp_no_register_description",
                              "the target sent no register description");
    }
    auto parsed = remote::parse_target_xml(main.value());
    if (!parsed) {
      return Result<bool>(parsed.diagnostic());
    }
    remote::TargetDescription merged = std::move(parsed.value());
    std::vector<std::pair<std::string, int>> queue;
    for (std::string& include : merged.includes) {
      queue.emplace_back(std::move(include), 1);
    }
    merged.includes.clear();
    std::set<std::string> seen;
    std::size_t files = 0;
    while (!queue.empty() && files < kMaxXferFiles) {
      std::pair<std::string, int> next = std::move(queue.front());
      queue.erase(queue.begin());
      if (next.second > kMaxXferDepth || !seen.insert(next.first).second) {
        continue;
      }
      ++files;
      auto included = read_xfer("features", next.first, kMaxXml);
      if (!included) {
        return Result<bool>(included.diagnostic());
      }
      if (included.value().empty()) {
        continue;
      }
      auto more = remote::parse_target_xml(included.value());
      if (!more) {
        return Result<bool>(more.diagnostic());
      }
      if (merged.architecture.empty()) {
        merged.architecture = more.value().architecture;
      }
      for (remote::TargetRegister& reg : more.value().registers) {
        const bool exists = std::any_of(
            merged.registers.begin(), merged.registers.end(),
            [&reg](const remote::TargetRegister& other) { return other.number == reg.number; });
        if (!exists) {
          merged.registers.push_back(std::move(reg));
        }
      }
      for (std::string& include : more.value().includes) {
        queue.emplace_back(std::move(include), next.second + 1);
      }
    }
    if (merged.registers.empty()) {
      return make_error<bool>(Status::Unsupported, "debug.rsp_no_register_description",
                              "the target description names no registers");
    }
    std::sort(merged.registers.begin(), merged.registers.end(),
              [](const remote::TargetRegister& a, const remote::TargetRegister& b) {
                return a.number < b.number;
              });
    if (!merged.architecture.empty()) {
      architecture = merged.architecture;
    }
    description = std::move(merged);
    registers_loaded = true;
    return true;
  }

  [[nodiscard]] Architecture target_architecture() const {
    if (architecture == "i386:x86-64" || architecture == "x86-64" || architecture == "x86_64" ||
        architecture == "i386:x86_64") {
      return Architecture::X86_64;
    }
    if (architecture == "i386" || architecture == "x86") {
      return Architecture::X86;
    }
    if (architecture == "aarch64" || architecture == "arm64") {
      return Architecture::AArch64;
    }
    if (architecture == "arm") {
      return Architecture::Arm;
    }
    if (architecture == "riscv:rv64") {
      return Architecture::RiscV64;
    }
    return Architecture::Unknown;
  }

  void apply_stop(const remote::StopReply& reply) {
    StopInfo info;
    info.thread_id = reply.thread_id != 0 ? reply.thread_id : current_thread;
    switch (reply.kind) {
      case remote::StopReply::Kind::Exited:
        info.reason = StopReason::Exited;
        info.exit_code = reply.exit_code;
        info.description = "the target exited with code " + std::to_string(reply.exit_code);
        state = SessionState::Exited;
        break;
      case remote::StopReply::Kind::ExitedWithSignal:
        info.reason = StopReason::Exited;
        info.exit_code = -1;
        info.description = "the target was terminated by signal " + std::to_string(reply.signal);
        state = SessionState::Exited;
        break;
      case remote::StopReply::Kind::Signal: {
        info.address = reply.address;
        const bool trap = reply.signal == 5;
        const std::string write_watch = reply.field("watch");
        const std::string read_watch = reply.field("rwatch");
        const std::string access_watch = reply.field("awatch");
        const auto has_field = [&](std::string_view name) {
          return std::any_of(reply.fields.begin(), reply.fields.end(),
                             [name](const auto& kv) { return kv.first == name; });
        };
        const bool is_bp_marker = has_field("swbreak") || has_field("hwbreak");
        if (!write_watch.empty() || !read_watch.empty() || !access_watch.empty()) {
          info.reason = StopReason::Watchpoint;
          const char* kind = !write_watch.empty()  ? "write"
                             : !read_watch.empty() ? "read"
                                                   : "access";
          info.description =
              std::string(kind) + " watchpoint hit at 0x" + remote::hex_encode(info.address);
        } else if (trap && pending_step && !is_bp_marker) {
          info.reason = StopReason::SingleStep;
        } else if (trap) {
          info.reason = StopReason::Breakpoint;
          info.description = reply.address != 0
                                 ? "breakpoint at 0x" + remote::hex_encode(reply.address)
                                 : "breakpoint";
        } else if (reply.signal == 2) {
          info.reason = StopReason::UserPause;
          info.description = "interrupted";
        } else {
          info.reason = StopReason::Signal;
          info.description = "stopped by signal " + std::to_string(reply.signal);
        }
        state = SessionState::Stopped;
        pending_step = false;
        break;
      }
    }
    stop = info;
    if (info.thread_id != 0) {
      current_thread = info.thread_id;
    }
  }

  /// Read packets until a stop reply arrives or the timeout expires. A
  /// timeout with nothing readable is StopInfo{None}, not an error. The
  /// timeout is total across skipped output packets: console output flooding
  /// in on a running target cannot keep this (or `poll_packet`'s callers)
  /// alive past it. A zero timeout still polls once, so `poll_events` can
  /// consume a stop that is already waiting.
  Result<StopInfo> receive_stop(int timeout_ms) {
    const bool bounded = timeout_ms >= 0;
    const auto deadline =
        bounded ? std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms)
                : std::chrono::steady_clock::time_point{};
    bool first_poll = true;
    while (true) {
      int poll_timeout_ms = timeout_ms;
      if (bounded && !first_poll) {
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   deadline - std::chrono::steady_clock::now())
                                   .count();
        if (remaining <= 0) {
          return StopInfo{};
        }
        poll_timeout_ms = remaining > std::numeric_limits<int>::max()
                              ? std::numeric_limits<int>::max()
                              : static_cast<int>(remaining);
      }
      first_poll = false;
      auto packet = client->poll_packet(poll_timeout_ms);
      if (!packet) {
        state = SessionState::Error;
        return Result<StopInfo>(packet.diagnostic());
      }
      if (!packet.value()) {
        return StopInfo{};
      }
      const std::string& payload = *packet.value();
      if (!payload.empty() && (payload[0] == 'O' || payload[0] == 'N')) {
        if (bounded && std::chrono::steady_clock::now() >= deadline) {
          return StopInfo{};  // total timeout spent skipping output
        }
        continue;  // console output or a notification, not a stop
      }
      auto reply = remote::parse_stop_reply(payload);
      if (!reply) {
        state = SessionState::Error;
        return Result<StopInfo>(reply.diagnostic());
      }
      apply_stop(reply.value());
      return stop;
    }
  }
};

namespace {

std::optional<std::uint64_t> program_counter(const std::vector<RegisterValue>& registers) {
  for (const RegisterValue& reg : registers) {
    if (reg.name == "rip" || reg.name == "eip" || reg.name == "pc") {
      return reg.value;
    }
  }
  return std::nullopt;
}

}  // namespace

GdbRemoteAdapter::GdbRemoteAdapter(GdbRemoteEndpoint endpoint) : impl_(std::make_unique<Impl>()) {
  impl_->endpoint = std::move(endpoint);
}

GdbRemoteAdapter::~GdbRemoteAdapter() {
  if (impl_ && impl_->client) {
    impl_->client->close();
  }
}

DebugCapabilities GdbRemoteAdapter::capabilities() const noexcept {
  DebugCapabilities caps;
  caps.can_launch = false;
  caps.can_attach = true;
  caps.can_step = true;
  caps.can_read_memory = true;
  caps.can_write_memory = true;
  caps.can_software_breakpoints = true;
  caps.can_hardware_breakpoints = false;
  caps.can_hardware_watchpoints =
      impl_ && impl_->connected() &&
      std::any_of(impl_->watchpoint_supported.begin(), impl_->watchpoint_supported.end(),
                  [](bool supported) { return supported; });
  return caps;
}

Result<bool> GdbRemoteAdapter::launch(const LaunchConfig& /*config*/) {
  return make_error<bool>(Status::Unsupported, "debug.remote_launch_unsupported",
                          "a GDB remote target is started by its server program; start "
                          "gdbserver or qemu -g and connect to its port");
}

Result<bool> GdbRemoteAdapter::connect(const GdbRemoteEndpoint& endpoint) {
  Impl& d = *impl_;
  if (d.client) {
    d.client->close();
    d.client.reset();
  }
  d.description.reset();
  d.registers_loaded = false;
  d.features = remote::ServerFeatures{};
  d.breakpoint_ids.clear();
  d.breakpoint_addresses.clear();
  d.breakpoint_conditions.clear();
  d.breakpoint_hits.clear();
  d.reset_watchpoints();
  d.stop = StopInfo{};
  d.current_thread = 0;
  d.little_endian = true;
  d.pointer_size = 8;
  d.architecture.clear();
  d.vcont = false;
  d.pending_step = false;
  d.silent_step_address.reset();
  if (endpoint.port == 0) {
    d.state = SessionState::Error;
    return make_error<bool>(Status::InvalidInput, "debug.invalid_endpoint",
                            "a GDB remote endpoint needs a TCP port");
  }
  d.state = SessionState::Attaching;
  auto transport = connect_transport(endpoint.host, endpoint.port, endpoint.timeout_ms);
  if (!transport) {
    d.state = SessionState::Error;
    return Result<bool>(transport.diagnostic());
  }
  remote::RspOptions options;
  options.timeout_ms = endpoint.timeout_ms;
  d.client = std::make_unique<remote::Client>(std::move(transport.value()), options);
  d.endpoint = endpoint;

  auto supported = d.client->request(
      "qSupported:multiprocess+;swbreak+;hwbreak+;vContSupported+;xmlRegisters=i386;"
      "QStartNoAckMode+");
  if (!supported) {
    d.client->close();
    d.client.reset();
    d.state = SessionState::Error;
    return Result<bool>(supported.diagnostic());
  }
  d.features = remote::parse_qsupported(supported.value());
  if (d.features.packet_size > 0) {
    d.client->set_max_packet_size(std::min(d.features.packet_size, remote::kDefaultMaxPacket));
  }
  if (d.features.no_ack_mode) {
    auto enabled = d.client->request("QStartNoAckMode");
    if (enabled && enabled.value() == "OK") {
      d.client->set_no_ack_mode(true);
    }
  }
  d.vcont = d.features.vcont;

  auto initial = d.client->request("?");
  if (!initial) {
    d.client->close();
    d.client.reset();
    d.state = SessionState::Error;
    return Result<bool>(initial.diagnostic());
  }
  auto reply = remote::parse_stop_reply(initial.value());
  if (!reply) {
    d.client->close();
    d.client.reset();
    d.state = SessionState::Error;
    return Result<bool>(reply.diagnostic());
  }
  d.apply_stop(reply.value());

  // Host and process facts. They are optional: a target that does not
  // describe itself still debugs, with registers named by the target
  // description alone.
  for (const char* query : {"qHostInfo", "qProcessInfo"}) {
    auto info = d.client->request(query);
    if (!info || info.value().empty() || info.value()[0] == 'E') {
      continue;
    }
    std::size_t start = 0;
    const std::string& text = info.value();
    while (start < text.size()) {
      std::size_t end = text.find(';', start);
      if (end == std::string::npos) {
        end = text.size();
      }
      const std::string item = text.substr(start, end - start);
      start = end + 1;
      const std::size_t colon = item.find(':');
      if (colon == std::string::npos) {
        continue;
      }
      const std::string key = item.substr(0, colon);
      const std::string value = item.substr(colon + 1);
      if (key == "arch" && d.architecture.empty()) {
        d.architecture = value;
      } else if (key == "endian") {
        d.little_endian = value != "big";
      } else if (key == "ptrsize") {
        auto parsed = remote::parse_hex_u64(value);
        if (parsed && parsed.value() > 0 && parsed.value() <= 8) {
          d.pointer_size = static_cast<std::size_t>(parsed.value());
        }
      }
    }
  }
  auto current = d.client->request("qC");
  if (current && current.value().size() > 2 && current.value().compare(0, 2, "QC") == 0) {
    auto thread = remote::parse_hex_u64(std::string_view(current.value()).substr(2));
    if (thread) {
      d.current_thread = thread.value();
    }
  }
  return true;
}

Result<bool> GdbRemoteAdapter::attach(std::uint32_t pid) {
  if (pid == 0 || pid > 0xffff) {
    impl_->state = SessionState::Error;
    return make_error<bool>(Status::InvalidInput, "debug.invalid_pid",
                            "a GDB remote target is reached by TCP port; the value must be a "
                            "port between 1 and 65535");
  }
  return connect(
      GdbRemoteEndpoint{"127.0.0.1", static_cast<std::uint16_t>(pid), impl_->endpoint.timeout_ms});
}

Result<bool> GdbRemoteAdapter::detach() {
  Impl& d = *impl_;
  Result<bool> outcome = true;
  if (d.client) {
    if (d.disarm_watchpoints_for_close() && d.client) {
      auto reply = d.client->request("D");
      if (!reply) {
        outcome = Result<bool>(reply.diagnostic());
      } else if (reply.value() != "OK") {
        outcome = Impl::unexpected_reply("detach", reply.value());
      }
      d.client->close();
      d.client.reset();
    }
  }
  d.state = SessionState::Detached;
  d.stop = StopInfo{};
  return outcome;
}

Result<bool> GdbRemoteAdapter::terminate() {
  Impl& d = *impl_;
  if (d.client) {
    if (d.disarm_watchpoints_for_close() && d.client) {
      (void)d.client->send("k");  // the kill packet has no reply
      d.client->close();
      d.client.reset();
    }
  }
  d.state = SessionState::Exited;
  return true;
}

Result<bool> GdbRemoteAdapter::resume() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("continue"); !ok) {
    return ok;
  }
  auto sent = d.client->send(d.vcont ? "vCont;c" : "c");
  if (!sent) {
    return sent;
  }
  d.state = SessionState::Running;
  d.stop = StopInfo{};
  return true;
}

Result<bool> GdbRemoteAdapter::pause() {
  Impl& d = *impl_;
  if (auto ok = d.require_connected("pause"); !ok) {
    return ok;
  }
  if (d.state != SessionState::Running) {
    return make_error<bool>(Status::InvalidInput, "debug.invalid_state",
                            "cannot pause unless the target is running");
  }
  auto interrupted = d.client->interrupt();
  if (!interrupted) {
    return interrupted;
  }
  auto event = d.receive_stop(d.endpoint.timeout_ms);
  if (!event) {
    return Result<bool>(event.diagnostic());
  }
  if (event.value().reason == StopReason::None) {
    return make_error<bool>(Status::InternalError, "debug.rsp_timeout",
                            "the target did not stop after an interrupt");
  }
  if (auto finished = finish_silent_step(false); !finished) {
    return Result<bool>(finished.diagnostic());
  }
  return true;
}

Result<bool> GdbRemoteAdapter::step_into() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("step"); !ok) {
    return ok;
  }
  d.pending_step = true;
  std::string packet;
  if (d.vcont && d.current_thread != 0) {
    packet = "vCont;s:" + remote::hex_encode(d.current_thread);
  } else if (d.vcont) {
    packet = "vCont;s";
  } else {
    packet = "s";
  }
  auto reply = d.client->request_stop(packet, d.endpoint.timeout_ms);
  if (!reply) {
    d.state = SessionState::Running;  // the step was sent; its stop may still arrive
    return Result<bool>(reply.diagnostic());
  }
  auto parsed = remote::parse_stop_reply(reply.value());
  if (!parsed) {
    d.state = SessionState::Error;
    return Result<bool>(parsed.diagnostic());
  }
  d.apply_stop(parsed.value());
  return true;
}

Result<bool> GdbRemoteAdapter::step_over() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("step over"); !ok) {
    return ok;
  }
  auto registers = read_registers();
  std::uint64_t pc = 0;
  if (registers) {
    for (const RegisterValue& reg : registers.value()) {
      if (reg.name == "rip" || reg.name == "eip" || reg.name == "pc") {
        pc = reg.value;
        break;
      }
    }
  }
  if (pc == 0) {
    return step_into();
  }
  auto bytes = read_memory(pc, 16);
  if (!bytes) {
    return step_into();
  }
  auto decoder =
      Decoder::create(d.target_architecture(), d.little_endian ? Endian::Little : Endian::Big);
  if (!decoder) {
    return step_into();
  }
  auto instruction = decoder.value().decode_one(bytes.value(), pc);
  if (!instruction || instruction.value().classification != InstructionClass::Call ||
      instruction.value().length == 0) {
    return step_into();
  }
  const std::uint64_t return_address = pc + instruction.value().length;
  // A user breakpoint at the return address already stops there and stays.
  const bool own_breakpoint = d.breakpoint_addresses.count(return_address) == 0;
  if (own_breakpoint) {
    auto armed = d.client->request("Z0," + remote::hex_encode(return_address) + ",1");
    if (!armed || armed.value() != "OK") {
      return step_into();
    }
  }
  const auto disarm = [&] {
    if (own_breakpoint && d.client) {
      (void)d.client->request("z0," + remote::hex_encode(return_address) + ",1");
    }
  };
  auto reply = d.client->request_stop(d.vcont ? "vCont;c" : "c", d.endpoint.timeout_ms);
  if (!reply) {
    disarm();
    d.state = SessionState::Running;
    return Result<bool>(reply.diagnostic());
  }
  auto parsed = remote::parse_stop_reply(reply.value());
  if (!parsed) {
    disarm();
    d.state = SessionState::Error;
    return Result<bool>(parsed.diagnostic());
  }
  d.apply_stop(parsed.value());

  // A conditional breakpoint inside the callee whose condition is false is
  // stepped past here too, sharing one deadline across the whole wait.
  const auto step_deadline =
      std::chrono::steady_clock::now() + std::chrono::milliseconds(d.endpoint.timeout_ms);
  while (d.state == SessionState::Stopped && d.stop.reason == StopReason::Breakpoint &&
         !d.breakpoint_conditions.empty()) {
    auto now = read_registers();
    if (now && program_counter(now.value()) == return_address) {
      break;
    }
    const auto left_before_filter = std::chrono::duration_cast<std::chrono::milliseconds>(
                                        step_deadline - std::chrono::steady_clock::now())
                                        .count();
    if (left_before_filter <= 0) {
      disarm();
      return make_error<bool>(Status::InternalError, "debug.rsp_timeout",
                              "the target did not stop after stepping over");
    }
    auto filtered = filter_conditional_stop(d.stop, static_cast<int>(left_before_filter));
    if (!filtered) {
      disarm();
      return Result<bool>(filtered.diagnostic());
    }
    if (d.silent_step_address) {
      disarm();
      return make_error<bool>(Status::InternalError, "debug.rsp_timeout",
                              "the target did not stop after stepping past a conditional "
                              "breakpoint");
    }
    if (d.state != SessionState::Running) {
      break;
    }
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                          step_deadline - std::chrono::steady_clock::now())
                          .count();
    if (left <= 0) {
      disarm();
      return make_error<bool>(Status::InternalError, "debug.rsp_timeout",
                              "the target did not stop after stepping over");
    }
    auto next = d.receive_stop(static_cast<int>(left));
    if (!next || next.value().reason == StopReason::None) {
      disarm();
      return next ? make_error<bool>(Status::InternalError, "debug.rsp_timeout",
                                     "the target did not stop after stepping over")
                  : Result<bool>(next.diagnostic());
    }
  }
  disarm();
  return true;
}

Result<bool> GdbRemoteAdapter::step_out() {
  return make_error<bool>(Status::Unsupported, "debug.remote_step_out",
                          "step out is not implemented for GDB remote targets");
}

Result<Breakpoint> GdbRemoteAdapter::set_breakpoint(std::uint64_t address) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("set a breakpoint"); !ok) {
    return Result<Breakpoint>(ok.diagnostic());
  }
  const auto existing = d.breakpoint_addresses.find(address);
  if (existing != d.breakpoint_addresses.end()) {
    Breakpoint breakpoint;
    breakpoint.id = existing->second;
    breakpoint.address = address;
    return breakpoint;
  }
  auto reply = d.client->request("Z0," + remote::hex_encode(address) + ",1");
  if (!reply) {
    return Result<Breakpoint>(reply.diagnostic());
  }
  if (reply.value() != "OK") {
    auto refusal = Impl::unexpected_reply("insert breakpoint", reply.value());
    return Result<Breakpoint>(refusal.diagnostic());
  }
  Breakpoint breakpoint;
  breakpoint.id = d.next_breakpoint_id++;
  breakpoint.address = address;
  d.breakpoint_ids[breakpoint.id] = address;
  d.breakpoint_addresses[address] = breakpoint.id;
  return breakpoint;
}

Result<Breakpoint> GdbRemoteAdapter::set_conditional_breakpoint(std::uint64_t address,
                                                                const std::string& condition) {
  Impl& d = *impl_;
  auto parsed = parse_break_condition(condition);
  if (!parsed) {
    return Result<Breakpoint>(parsed.diagnostic());
  }
  if (auto ok = d.require_stopped("set a conditional breakpoint"); !ok) {
    return Result<Breakpoint>(ok.diagnostic());
  }
  if (!parsed.value().memory) {
    auto loaded = d.load_registers();
    if (!loaded) {
      return Result<Breakpoint>(loaded.diagnostic());
    }
    const remote::TargetRegister* reg = d.find_register(parsed.value().register_name);
    if (reg == nullptr || reg->size_bytes() == 0 || reg->size_bytes() > 8) {
      return make_error<Breakpoint>(
          Status::InvalidInput, "debug.condition_register",
          "the target has no 1..8 byte register named `" + parsed.value().register_name + "`");
    }
  }
  if (d.breakpoint_addresses.contains(address)) {
    return make_error<Breakpoint>(Status::InvalidInput, "debug.breakpoint_exists",
                                  "a breakpoint is already set at that address; remove it "
                                  "before setting a conditional one");
  }
  auto created = set_breakpoint(address);
  if (!created) {
    return created;
  }
  d.breakpoint_conditions[address] = parsed.value();
  d.breakpoint_hits[created.value().id] = 0;
  created.value().condition = condition;
  return created;
}

Result<bool> GdbRemoteAdapter::remove_breakpoint(std::uint64_t id_or_address) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("remove a breakpoint"); !ok) {
    return ok;
  }
  std::uint64_t address = 0;
  const auto by_id = d.breakpoint_ids.find(id_or_address);
  if (by_id != d.breakpoint_ids.end()) {
    address = by_id->second;
  } else {
    const auto by_address = d.breakpoint_addresses.find(id_or_address);
    if (by_address == d.breakpoint_addresses.end()) {
      return make_error<bool>(Status::InvalidInput, "debug.no_breakpoint",
                              "no breakpoint has that id or address");
    }
    address = id_or_address;
  }
  auto reply = d.client->request("z0," + remote::hex_encode(address) + ",1");
  if (!reply) {
    return Result<bool>(reply.diagnostic());
  }
  if (reply.value() != "OK") {
    return Impl::unexpected_reply("remove breakpoint", reply.value());
  }
  const auto id = d.breakpoint_addresses.find(address);
  if (id != d.breakpoint_addresses.end()) {
    d.breakpoint_hits.erase(id->second);
    d.breakpoint_ids.erase(id->second);
    d.breakpoint_addresses.erase(id);
  }
  d.breakpoint_conditions.erase(address);
  if (d.silent_step_address == address) {
    d.silent_step_address.reset();
  }
  return true;
}

Result<Watchpoint> GdbRemoteAdapter::set_watchpoint(std::uint64_t address, std::uint8_t length,
                                                    WatchKind kind) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("set a watchpoint"); !ok) {
    return Result<Watchpoint>(ok.diagnostic());
  }
  const auto type = Impl::watch_packet_type(kind);
  if (!type) {
    return make_error<Watchpoint>(Status::InvalidInput, "debug.watch_kind",
                                  "unknown watchpoint kind");
  }
  if (length != 1 && length != 2 && length != 4 && length != 8) {
    return make_error<Watchpoint>(Status::InvalidInput, "debug.watch_length",
                                  "a watchpoint covers 1, 2, 4 or 8 bytes");
  }
  if (address > std::numeric_limits<std::uint64_t>::max() - (length - 1)) {
    return make_error<Watchpoint>(Status::InvalidInput, "debug.bad_address",
                                  "the watchpoint range overflows the address space");
  }
  const Impl::WatchKey key{static_cast<std::uint8_t>(kind), address, length};
  if (d.watchpoint_keys.contains(key)) {
    return make_error<Watchpoint>(Status::InvalidInput, "debug.duplicate_watchpoint",
                                  "an identical watchpoint is already set");
  }
  if (d.watchpoints.size() >= Impl::kMaxWatchpoints) {
    return make_error<Watchpoint>(Status::ResourceLimit, "debug.watch_slots",
                                  "too many hardware watchpoints are active");
  }
  const std::string packet = std::string("Z") + *type + "," + remote::hex_encode(address) + "," +
                             remote::hex_encode(length);
  auto reply = d.client->request(packet);
  if (!reply) {
    // An indeterminate `Z` exchange leaves the RSP response stream unsynchronized.
    d.invalidate_connection();
    return Result<Watchpoint>(reply.diagnostic());
  }
  const std::size_t index = Impl::watch_kind_index(kind);
  if (reply.value().empty()) {
    d.watchpoint_supported[index] = false;
    return make_error<Watchpoint>(
        Status::Unsupported, "debug.watchpoints_unsupported",
        std::string("the GDB server does not support watchpoint packet Z") + *type);
  }
  if (reply.value() != "OK") {
    auto refusal = Impl::unexpected_reply("insert watchpoint", reply.value());
    return Result<Watchpoint>(refusal.diagnostic());
  }
  d.watchpoint_supported[index] = true;
  Watchpoint watch;
  watch.id = d.next_watchpoint_id++;
  watch.address = address;
  watch.length = length;
  watch.kind = kind;
  d.watchpoints[watch.id] = watch;
  d.watchpoint_keys[key] = watch.id;
  return watch;
}

Result<bool> GdbRemoteAdapter::remove_watchpoint(std::uint64_t id) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("remove a watchpoint"); !ok) {
    return ok;
  }
  const auto found = d.watchpoints.find(id);
  if (found == d.watchpoints.end()) {
    return make_error<bool>(Status::InvalidInput, "debug.no_watchpoint",
                            "no hardware watchpoint has that id");
  }
  const Watchpoint watch = found->second;
  const auto type = Impl::watch_packet_type(watch.kind);
  if (!type) {
    return make_error<bool>(Status::InvalidInput, "debug.watch_kind", "unknown watchpoint kind");
  }
  const std::string packet = std::string("z") + *type + "," + remote::hex_encode(watch.address) +
                             "," + remote::hex_encode(watch.length);
  auto reply = d.client->request(packet);
  if (!reply) {
    // An indeterminate `z` exchange leaves the RSP response stream unsynchronized.
    d.invalidate_connection();
    return Result<bool>(reply.diagnostic());
  }
  if (reply.value().empty()) {
    d.watchpoint_supported[Impl::watch_kind_index(watch.kind)] = false;
    return make_error<bool>(
        Status::Unsupported, "debug.watchpoints_unsupported",
        std::string("the GDB server does not support watchpoint packet z") + *type);
  }
  if (reply.value() != "OK") {
    return Impl::unexpected_reply("remove watchpoint", reply.value());
  }
  const Impl::WatchKey key{static_cast<std::uint8_t>(watch.kind), watch.address, watch.length};
  d.watchpoint_keys.erase(key);
  d.watchpoints.erase(found);
  return true;
}

Result<std::vector<std::byte>> GdbRemoteAdapter::read_memory(std::uint64_t address,
                                                             std::size_t size) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("read memory"); !ok) {
    return Result<std::vector<std::byte>>(ok.diagnostic());
  }
  if (size > Impl::kMaxMemoryRead) {
    return make_error<std::vector<std::byte>>(Status::ResourceLimit, "debug.read_too_large",
                                              "a memory read is limited to 16 MiB");
  }
  if (size > 0 && address > UINT64_MAX - (size - 1)) {
    return make_error<std::vector<std::byte>>(Status::InvalidInput, "debug.bad_address",
                                              "the read range overflows the address space");
  }
  const std::size_t packet_size = d.client->max_packet_size();
  const std::size_t max_chunk =
      packet_size > 32 ? std::max<std::size_t>(1, (packet_size - 32) / 2) : 1;
  std::vector<std::byte> out;
  out.reserve(size);
  while (out.size() < size) {
    const std::size_t length = std::min(max_chunk, size - out.size());
    const std::uint64_t at = address + out.size();
    auto reply = d.client->request("m" + remote::hex_encode(at) + "," + remote::hex_encode(length));
    if (!reply) {
      return Result<std::vector<std::byte>>(reply.diagnostic());
    }
    const std::string& payload = reply.value();
    if (!payload.empty() && payload[0] == 'E') {
      return make_error<std::vector<std::byte>>(Status::InternalError, "debug.rsp_remote_error",
                                                "reading 0x" + remote::hex_encode(at) +
                                                    " was refused by the GDB server (error " +
                                                    payload.substr(1) + ")");
    }
    auto bytes = remote::hex_decode(payload);
    if (!bytes) {
      return Result<std::vector<std::byte>>(bytes.diagnostic());
    }
    if (bytes.value().empty()) {
      return make_error<std::vector<std::byte>>(Status::InternalError, "debug.rsp_malformed",
                                                "the GDB server returned no bytes for a memory "
                                                "read");
    }
    if (bytes.value().size() > length) {
      return make_error<std::vector<std::byte>>(
          Status::InternalError, "debug.rsp_malformed",
          "the GDB server returned more bytes than were requested");
    }
    out.insert(out.end(), bytes.value().begin(), bytes.value().end());
  }
  return out;
}

Result<std::size_t> GdbRemoteAdapter::write_memory(std::uint64_t address,
                                                   std::span<const std::byte> data) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("write memory"); !ok) {
    return Result<std::size_t>(ok.diagnostic());
  }
  if (data.size() > Impl::kMaxMemoryRead) {
    return make_error<std::size_t>(Status::ResourceLimit, "debug.write_too_large",
                                   "a memory write is limited to 16 MiB");
  }
  if (data.size() > 0 && address > UINT64_MAX - (data.size() - 1)) {
    return make_error<std::size_t>(Status::InvalidInput, "debug.bad_address",
                                   "the write range overflows the address space");
  }
  const std::size_t packet_size = d.client->max_packet_size();
  const std::size_t max_chunk =
      packet_size > 40 ? std::max<std::size_t>(1, (packet_size - 40) / 2) : 1;
  std::size_t written = 0;
  while (written < data.size()) {
    const std::size_t length = std::min(max_chunk, data.size() - written);
    const std::string packet = "M" + remote::hex_encode(address + written) + "," +
                               remote::hex_encode(length) + ":" +
                               remote::hex_encode(data.subspan(written, length));
    auto reply = d.client->request(packet);
    if (!reply) {
      return Result<std::size_t>(reply.diagnostic());
    }
    if (reply.value() != "OK") {
      auto refusal = Impl::unexpected_reply("write memory", reply.value());
      return Result<std::size_t>(refusal.diagnostic());
    }
    written += length;
  }
  return written;
}

Result<std::vector<RegisterValue>> GdbRemoteAdapter::read_registers() {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("read registers"); !ok) {
    return Result<std::vector<RegisterValue>>(ok.diagnostic());
  }
  auto loaded = d.load_registers();
  if (!loaded) {
    return Result<std::vector<RegisterValue>>(loaded.diagnostic());
  }
  auto reply = d.client->request("g");
  if (!reply) {
    return Result<std::vector<RegisterValue>>(reply.diagnostic());
  }
  const std::string& payload = reply.value();
  if (!payload.empty() && payload[0] == 'E') {
    return make_error<std::vector<RegisterValue>>(
        Status::InternalError, "debug.rsp_remote_error",
        "reading registers was refused by the GDB server (error " + payload.substr(1) + ")");
  }
  auto fields = d.split_register_fields(payload, false);
  if (!fields) {
    return Result<std::vector<RegisterValue>>(fields.diagnostic());
  }
  std::vector<RegisterValue> out;
  const auto& registers = d.description->registers;
  for (std::size_t i = 0; i < fields.value().size() && i < registers.size(); ++i) {
    const remote::TargetRegister& reg = registers[i];
    const std::size_t bytes = reg.size_bytes();
    if (bytes == 0) {
      continue;
    }
    auto decoded = d.decode_register_value(fields.value()[i], bytes);
    if (!decoded) {
      return Result<std::vector<RegisterValue>>(decoded.diagnostic());
    }
    if (!decoded.value() || reg.name.empty()) {
      continue;  // unavailable, wider than 64 bits, or unnamed
    }
    out.push_back(
        RegisterValue{reg.name, decoded.value().value(), static_cast<std::uint8_t>(bytes)});
  }
  return out;
}

Result<RegisterValue> GdbRemoteAdapter::read_register(const std::string& name) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("read a register"); !ok) {
    return Result<RegisterValue>(ok.diagnostic());
  }
  auto loaded = d.load_registers();
  if (!loaded) {
    return Result<RegisterValue>(loaded.diagnostic());
  }
  const remote::TargetRegister* found = d.find_register(name);
  if (found == nullptr) {
    return make_error<RegisterValue>(Status::InvalidInput, "debug.no_register",
                                     "the target has no register named `" + name + "`");
  }
  const std::size_t bytes = found->size_bytes();
  if (bytes == 0 || bytes > 8) {
    return make_error<RegisterValue>(Status::Unsupported, "debug.register_too_wide",
                                     "register `" + name + "` is wider than 64 bits");
  }
  auto reply = d.client->request("p" + remote::hex_encode(found->number));
  if (!reply) {
    return Result<RegisterValue>(reply.diagnostic());
  }
  const std::string& payload = reply.value();
  if (!payload.empty() && payload[0] == 'E') {
    return make_error<RegisterValue>(Status::InternalError, "debug.rsp_remote_error",
                                     "reading register `" + name +
                                         "` was refused by the GDB server (error " +
                                         payload.substr(1) + ")");
  }
  if (payload.size() != bytes * 2) {
    return make_error<RegisterValue>(
        Status::InternalError, "debug.rsp_register_mismatch",
        "the p reply for register `" + name + "` has " + std::to_string(payload.size()) +
            " hexadecimal characters, expected " + std::to_string(bytes * 2));
  }
  auto decoded = d.decode_register_value(payload, bytes);
  if (!decoded) {
    return Result<RegisterValue>(decoded.diagnostic());
  }
  if (!decoded.value()) {
    return make_error<RegisterValue>(Status::Unsupported, "debug.rsp_register_unavailable",
                                     "register `" + name + "` is unavailable on the target");
  }
  return RegisterValue{found->name, decoded.value().value(), static_cast<std::uint8_t>(bytes)};
}

Result<bool> GdbRemoteAdapter::write_register(const std::string& name, std::uint64_t value) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("write a register"); !ok) {
    return ok;
  }
  auto loaded = d.load_registers();
  if (!loaded) {
    return loaded;
  }
  const remote::TargetRegister* found = d.find_register(name);
  if (found == nullptr) {
    return make_error<bool>(Status::InvalidInput, "debug.no_register",
                            "the target has no register named `" + name + "`");
  }
  auto text = d.encode_register_value(value, *found);
  if (!text) {
    return Result<bool>(text.diagnostic());
  }
  auto reply = d.client->request("P" + remote::hex_encode(found->number) + "=" + text.value());
  if (!reply) {
    return Result<bool>(reply.diagnostic());
  }
  if (reply.value() != "OK") {
    return Impl::unexpected_reply("write register", reply.value());
  }
  return true;
}

Result<bool> GdbRemoteAdapter::write_registers(std::span<const RegisterValue> values) {
  Impl& d = *impl_;
  if (auto ok = d.require_stopped("write registers"); !ok) {
    return ok;
  }
  if (values.empty()) {
    return make_error<bool>(Status::InvalidInput, "debug.no_register_values",
                            "writing registers with G needs at least one register value");
  }
  auto loaded = d.load_registers();
  if (!loaded) {
    return loaded;
  }
  // Validate and encode every assignment before any packet is sent, so a
  // bad entry cannot leave a half-applied set behind.
  std::map<std::uint32_t, std::string> encoded;
  for (const RegisterValue& entry : values) {
    const remote::TargetRegister* found = d.find_register(entry.name);
    if (found == nullptr) {
      return make_error<bool>(Status::InvalidInput, "debug.no_register",
                              "the target has no register named `" + entry.name + "`");
    }
    if (encoded.contains(found->number)) {
      return make_error<bool>(Status::InvalidInput, "debug.duplicate_register",
                              "register `" + entry.name + "` is given more than once");
    }
    auto text = d.encode_register_value(entry.value, *found);
    if (!text) {
      return Result<bool>(text.diagnostic());
    }
    encoded.emplace(found->number, std::move(text.value()));
  }
  // G must carry every described register. Registers the caller did not name
  // are preserved verbatim from a g reply that matches the description
  // exactly; anything else would mean inventing their values.
  auto current = d.client->request("g");
  if (!current) {
    return Result<bool>(current.diagnostic());
  }
  const std::string& payload = current.value();
  if (!payload.empty() && payload[0] == 'E') {
    return make_error<bool>(Status::InternalError, "debug.rsp_remote_error",
                            "reading registers before G was refused by the GDB server (error " +
                                payload.substr(1) + ")");
  }
  auto fields = d.split_register_fields(payload, true);
  if (!fields) {
    return Result<bool>(fields.diagnostic());
  }
  std::string packet = "G";
  const auto& registers = d.description->registers;
  for (std::size_t i = 0; i < registers.size(); ++i) {
    const remote::TargetRegister& reg = registers[i];
    const auto replacement = encoded.find(reg.number);
    if (replacement != encoded.end()) {
      packet.append(replacement->second);
      continue;
    }
    const std::string_view field = fields.value()[i];
    const bool unavailable =
        std::any_of(field.begin(), field.end(), [](char c) { return c == 'x' || c == 'X'; });
    if (unavailable) {
      return make_error<bool>(
          Status::Unsupported, "debug.rsp_register_unavailable",
          "register `" + reg.name + "` is unavailable on the target and G cannot preserve it");
    }
    auto decoded = remote::hex_decode(field);
    if (!decoded) {
      return Result<bool>(decoded.diagnostic());
    }
    packet.append(field);
  }
  auto reply = d.client->request(packet);
  if (!reply) {
    // An indeterminate `z` exchange leaves the RSP response stream unsynchronized.
    d.invalidate_connection();
    return Result<bool>(reply.diagnostic());
  }
  if (reply.value() != "OK") {
    return Impl::unexpected_reply("write registers", reply.value());
  }
  return true;
}

Result<std::vector<StackFrame>> GdbRemoteAdapter::call_stack() {
  Impl& d = *impl_;
  auto registers = read_registers();
  if (!registers) {
    return Result<std::vector<StackFrame>>(registers.diagnostic());
  }
  std::uint64_t pc = 0;
  std::uint64_t sp = 0;
  std::uint64_t fp = 0;
  for (const RegisterValue& reg : registers.value()) {
    if (reg.name == "rip" || reg.name == "eip" || reg.name == "pc") {
      pc = reg.value;
    } else if (reg.name == "rsp" || reg.name == "esp" || reg.name == "sp") {
      sp = reg.value;
    } else if (reg.name == "rbp" || reg.name == "ebp" || reg.name == "x29" || reg.name == "fp") {
      fp = reg.value;
    }
  }
  StackFrame frame;
  frame.index = 0;
  frame.instruction_pointer = pc;
  frame.stack_pointer = sp;
  frame.frame_pointer = fp;
  frame.static_address = d.translator.runtime_to_static(pc);
  return std::vector<StackFrame>{frame};
}

Result<std::vector<DebugThread>> GdbRemoteAdapter::threads() {
  Impl& d = *impl_;
  if (auto ok = d.require_connected("list threads"); !ok) {
    return Result<std::vector<DebugThread>>(ok.diagnostic());
  }
  std::vector<std::uint64_t> ids;
  bool done = false;
  auto reply = d.client->request("qfThreadInfo");
  while (!done) {
    if (!reply) {
      return Result<std::vector<DebugThread>>(reply.diagnostic());
    }
    if (!reply.value().empty() && reply.value()[0] == 'E') {
      auto refusal = Impl::unexpected_reply("list threads", reply.value());
      return Result<std::vector<DebugThread>>(refusal.diagnostic());
    }
    auto parsed = remote::parse_thread_list(reply.value(), ids);
    if (!parsed) {
      return Result<std::vector<DebugThread>>(parsed.diagnostic());
    }
    done = parsed.value();
    if (!done) {
      reply = d.client->request("qsThreadInfo");
    }
  }
  std::uint64_t current = d.current_thread;
  auto current_reply = d.client->request("qC");
  if (current_reply && current_reply.value().size() > 2 &&
      current_reply.value().compare(0, 2, "QC") == 0) {
    auto id = remote::parse_hex_u64(std::string_view(current_reply.value()).substr(2));
    if (id) {
      current = id.value();
      d.current_thread = current;
    }
  }
  std::vector<DebugThread> out;
  out.reserve(ids.size());
  std::size_t named = 0;
  for (std::uint64_t id : ids) {
    DebugThread thread;
    thread.id = id;
    thread.is_current = id == current;
    if (id == d.stop.thread_id) {
      thread.stop_reason = d.stop.reason;
    }
    // Names cost one round trip each; a target with thousands of threads must
    // not stall the session, so only the first few are asked.
    if (named < 64) {
      ++named;
      auto extra = d.client->request("qThreadExtraInfo," + remote::hex_encode(id));
      if (extra && !extra.value().empty() && extra.value()[0] != 'E') {
        auto text = remote::hex_decode(extra.value());
        if (text) {
          for (std::byte byte : text.value()) {
            if (thread.name.size() >= 128) {
              break;
            }
            const char c = static_cast<char>(byte);
            thread.name.push_back((c >= 0x20 && c < 0x7f) ? c : '?');
          }
        }
      }
    }
    out.push_back(std::move(thread));
  }
  return out;
}

Result<std::vector<DebugModule>> GdbRemoteAdapter::modules() {
  Impl& d = *impl_;
  if (auto ok = d.require_connected("list modules"); !ok) {
    return Result<std::vector<DebugModule>>(ok.diagnostic());
  }
  if (!d.features.xfer_libraries) {
    return std::vector<DebugModule>{};
  }
  auto xml = d.read_xfer("libraries", "", Impl::kMaxXfer);
  if (!xml) {
    return Result<std::vector<DebugModule>>(xml.diagnostic());
  }
  if (xml.value().empty()) {
    return std::vector<DebugModule>{};
  }
  auto libraries = remote::parse_libraries_xml(xml.value());
  if (!libraries) {
    return Result<std::vector<DebugModule>>(libraries.diagnostic());
  }
  std::vector<DebugModule> out;
  out.reserve(libraries.value().size());
  for (const remote::RemoteLibrary& library : libraries.value()) {
    DebugModule module;
    module.name = std::filesystem::path(library.name).filename().string();
    module.path = library.name;
    module.base_address = library.load_address;
    out.push_back(std::move(module));
  }
  return out;
}

Result<StopInfo> GdbRemoteAdapter::filter_conditional_stop(const StopInfo& info,
                                                           int step_timeout_ms) {
  Impl& d = *impl_;
  if (d.breakpoint_conditions.empty()) {
    return info;
  }
  // The expedited registers of a stop reply are in target byte order and their
  // numbers are the target's, so the program counter comes from a register
  // read through the target description. The reply's address is the fallback.
  std::uint64_t bp_address = info.address;
  std::optional<std::vector<RegisterValue>> regs;
  auto read_all = read_registers();
  if (read_all) {
    regs = std::move(read_all.value());
    if (const auto pc = program_counter(*regs)) {
      bp_address = *pc;
    }
  }
  if (bp_address == 0) {
    d.stop.description +=
        read_all ? std::string(
                       " (its condition could not be evaluated: the program counter "
                       "register is unavailable)")
                 : " (its condition could not be evaluated: " + read_all.diagnostic().message + ")";
    return d.stop;
  }
  const auto found = d.breakpoint_conditions.find(bp_address);
  if (found == d.breakpoint_conditions.end()) {
    return info;
  }
  const BreakCondition condition = found->second;
  std::uint64_t operand = 0;
  if (condition.memory) {
    auto bytes = read_memory(condition.address, 8);
    if (!bytes) {
      d.stop.address = bp_address;
      d.stop.description +=
          " (its condition could not be evaluated: " + bytes.diagnostic().message + ")";
      return d.stop;
    }
    for (std::size_t i = 0; i < 8; ++i) {
      // Condition API (condition.h) specifies eight-byte little-endian memory words.
      operand |= std::to_integer<std::uint64_t>(bytes.value()[i]) << (8 * i);
    }
  } else {
    if (!regs) {
      auto read = read_registers();
      if (!read) {
        d.stop.address = bp_address;
        d.stop.description +=
            " (its condition could not be evaluated: " + read.diagnostic().message + ")";
        return d.stop;
      }
      regs = std::move(read.value());
    }
    bool found_reg = false;
    for (const RegisterValue& reg : *regs) {
      if (reg.name == condition.register_name) {
        operand = reg.value;
        found_reg = true;
        break;
      }
    }
    if (!found_reg) {
      d.stop.address = bp_address;
      d.stop.description += " (its condition could not be evaluated: register `" +
                            condition.register_name + "` is unavailable)";
      return d.stop;
    }
  }
  if (condition_holds(condition, operand)) {
    const auto id = d.breakpoint_addresses.find(bp_address);
    if (id != d.breakpoint_addresses.end()) {
      ++d.breakpoint_hits[id->second];
    }
    d.stop.address = bp_address;
    return d.stop;
  }

  const std::string addr_hex = remote::hex_encode(bp_address);
  auto removed = d.client->request("z0," + addr_hex + ",1");
  if (!removed) {
    d.invalidate_connection();
    return Result<StopInfo>(removed.diagnostic());
  }
  if (removed.value() != "OK") {
    d.stop.address = bp_address;
    d.stop.description += " (could not disarm conditional breakpoint at 0x" + addr_hex + ")";
    return d.stop;
  }

  std::string step_packet;
  if (d.vcont && d.current_thread != 0) {
    step_packet = "vCont;s:" + remote::hex_encode(d.current_thread);
  } else if (d.vcont) {
    step_packet = "vCont;s";
  } else {
    step_packet = "s";
  }
  auto sent = d.client->send(step_packet);
  if (!sent) {
    d.invalidate_connection();
    return Result<StopInfo>(sent.diagnostic());
  }
  d.pending_step = true;
  d.silent_step_address = bp_address;
  d.state = SessionState::Running;
  auto step_event = d.receive_stop(step_timeout_ms);
  if (!step_event) {
    d.pending_step = false;
    return step_event;
  }
  if (step_event.value().reason == StopReason::None) {
    return StopInfo{};  // still running; silent_step_address stays armed for the delayed stop
  }
  return finish_silent_step(true);
}

Result<StopInfo> GdbRemoteAdapter::finish_silent_step(bool resume_after) {
  Impl& d = *impl_;
  if (!d.silent_step_address || d.state == SessionState::Running) {
    return d.stop;
  }
  const std::uint64_t bp_address = *d.silent_step_address;
  d.silent_step_address.reset();
  if (d.state != SessionState::Stopped) {
    return d.stop;
  }
  const std::string addr_hex = remote::hex_encode(bp_address);
  auto rearm = d.client->request("Z0," + addr_hex + ",1");
  if (!rearm) {
    d.invalidate_connection();
    return Result<StopInfo>(rearm.diagnostic());
  }
  if (rearm.value() != "OK") {
    d.forget_breakpoint(bp_address);
    d.stop.description += " (could not re-arm conditional breakpoint at 0x" + addr_hex + ")";
    return d.stop;
  }
  if (d.stop.reason != StopReason::SingleStep || !resume_after) {
    return d.stop;
  }

  auto sent = d.client->send(d.vcont ? "vCont;c" : "c");
  if (!sent) {
    return Result<StopInfo>(sent.diagnostic());
  }
  d.state = SessionState::Running;
  d.stop = StopInfo{};
  return StopInfo{};
}

Result<StopInfo> GdbRemoteAdapter::poll_events() {
  Impl& d = *impl_;
  if (!d.client || d.state != SessionState::Running) {
    return d.stop;
  }
  auto event = d.receive_stop(0);
  if (!event || event.value().reason == StopReason::None) {
    return event;
  }
  if (d.silent_step_address) {
    return finish_silent_step(true);
  }
  if (event.value().reason != StopReason::Breakpoint) {
    return event;
  }
  return filter_conditional_stop(event.value(), 0);
}

Result<StopInfo> GdbRemoteAdapter::wait_for_event(int timeout_ms) {
  Impl& d = *impl_;
  if (!d.client || d.state != SessionState::Running) {
    return d.stop;
  }
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
  while (true) {
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                          deadline - std::chrono::steady_clock::now())
                          .count();
    if (left <= 0) {
      return StopInfo{};
    }
    auto event = d.receive_stop(static_cast<int>(left));
    if (!event) {
      return event;
    }
    if (event.value().reason != StopReason::None && d.silent_step_address) {
      event = finish_silent_step(true);
      if (!event) {
        return event;
      }
    } else if (event.value().reason == StopReason::Breakpoint) {
      const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
                                 deadline - std::chrono::steady_clock::now())
                                 .count();
      event =
          filter_conditional_stop(event.value(), remaining > 0 ? static_cast<int>(remaining) : 0);
      if (!event) {
        return event;
      }
    }
    if (event.value().reason != StopReason::None) {
      return event;
    }
    if (std::chrono::steady_clock::now() >= deadline) {
      return StopInfo{};
    }
  }
}

SessionState GdbRemoteAdapter::state() const noexcept {
  return impl_->state;
}

const AddressTranslator& GdbRemoteAdapter::address_translator() const noexcept {
  return impl_->translator;
}

std::unique_ptr<GdbRemoteAdapter> create_gdb_remote_adapter(GdbRemoteEndpoint endpoint) {
  return std::make_unique<GdbRemoteAdapter>(std::move(endpoint));
}

}  // namespace donkey::debug
