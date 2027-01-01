// GDB remote serial protocol: the framing codec and reply parsers directly,
// and the GdbRemoteAdapter against an in-process mock GDB server (a real TCP
// socket on loopback, speaking the protocol). No real target is needed.

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "donkey/debug/debug.h"
#include "donkey/debug/gdb_remote.h"
#include "gdb_remote_protocol.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <csignal>
#endif

namespace {

namespace remote = donkey::debug::remote;
using donkey::debug::GdbRemoteAdapter;
using donkey::debug::GdbRemoteEndpoint;
using donkey::debug::SessionState;
using donkey::debug::StopReason;

// --- sockets -----------------------------------------------------------------

#if defined(_WIN32)
using TestSocket = SOCKET;
constexpr TestSocket kNoSocket = INVALID_SOCKET;
void test_close(TestSocket socket) {
  ::closesocket(socket);
}
void ensure_test_sockets() {
  static const bool ready = [] {
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
  }();
  (void)ready;
}
#else
using TestSocket = int;
constexpr TestSocket kNoSocket = -1;
void test_close(TestSocket socket) {
  ::close(socket);
}
void ensure_test_sockets() {}
#endif

bool wait_readable(TestSocket socket, int timeout_ms) {
  fd_set read_set;
  FD_ZERO(&read_set);
  FD_SET(socket, &read_set);
  timeval timeout{};
  timeout.tv_sec = timeout_ms / 1000;
  timeout.tv_usec = (timeout_ms % 1000) * 1000;
  return ::select(static_cast<int>(socket) + 1, &read_set, nullptr, nullptr, &timeout) > 0;
}

#if defined(MSG_NOSIGNAL)
constexpr int kTestSendFlags = MSG_NOSIGNAL;
#else
constexpr int kTestSendFlags = 0;
#endif

bool send_all(TestSocket socket, const std::string& data) {
  std::size_t sent = 0;
  while (sent < data.size()) {
    const int written =
        ::send(socket, data.data() + sent, static_cast<int>(data.size() - sent), kTestSendFlags);
    if (written <= 0) {
      return false;
    }
    sent += static_cast<std::size_t>(written);
  }
  return true;
}

// --- child processes (the real-gdbserver integration test) -----------------------

/// A spawned helper program whose lifetime the test owns. Its output is
/// discarded; terminate() kills it and reaps it.
class ChildProcess {
 public:
  static std::unique_ptr<ChildProcess> spawn(const std::string& command_line) {
#if defined(_WIN32)
    SECURITY_ATTRIBUTES attributes{};
    attributes.nLength = sizeof(attributes);
    attributes.bInheritHandle = TRUE;
    HANDLE null_output =
        CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &attributes, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOA startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = null_output;
    startup.hStdError = null_output;
    PROCESS_INFORMATION info{};
    std::string command = command_line;
    const BOOL created = CreateProcessA(nullptr, command.data(), nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW, nullptr, nullptr, &startup, &info);
    if (null_output != INVALID_HANDLE_VALUE) {
      CloseHandle(null_output);
    }
    if (!created) {
      return nullptr;
    }
    CloseHandle(info.hThread);
    auto child = std::unique_ptr<ChildProcess>(new ChildProcess());
    child->process_ = info.hProcess;
    return child;
#else
    const pid_t pid = ::fork();
    if (pid < 0) {
      return nullptr;
    }
    if (pid == 0) {
      const std::string redirected = command_line + " >/dev/null 2>&1";
      ::execl("/bin/sh", "sh", "-c", redirected.c_str(), static_cast<char*>(nullptr));
      ::_exit(127);
    }
    auto child = std::unique_ptr<ChildProcess>(new ChildProcess());
    child->pid_ = pid;
    return child;
#endif
  }

  ~ChildProcess() { terminate(); }
  ChildProcess(const ChildProcess&) = delete;
  ChildProcess& operator=(const ChildProcess&) = delete;

  bool running() const {
#if defined(_WIN32)
    return process_ != nullptr && WaitForSingleObject(process_, 0) == WAIT_TIMEOUT;
#else
    if (pid_ <= 0) {
      return false;
    }
    int status = 0;
    return ::waitpid(pid_, &status, WNOHANG) == 0;
#endif
  }

  void terminate() {
#if defined(_WIN32)
    if (process_ != nullptr) {
      TerminateProcess(process_, 1);
      WaitForSingleObject(process_, 5000);
      CloseHandle(process_);
      process_ = nullptr;
    }
#else
    if (pid_ > 0) {
      ::kill(pid_, SIGKILL);
      int status = 0;
      ::waitpid(pid_, &status, 0);
      pid_ = 0;
    }
#endif
  }

 private:
  ChildProcess() = default;
#if defined(_WIN32)
  HANDLE process_ = nullptr;
#else
  pid_t pid_ = 0;
#endif
};

std::string find_in_path(const std::string& name) {
  const char* path = std::getenv("PATH");
  if (path == nullptr) {
    return {};
  }
  const std::string text = path;
#if defined(_WIN32)
  constexpr char kSeparator = ';';
  const std::vector<std::string> extensions = {"", ".exe"};
#else
  constexpr char kSeparator = ':';
  const std::vector<std::string> extensions = {""};
#endif
  std::size_t start = 0;
  while (start <= text.size()) {
    std::size_t end = text.find(kSeparator, start);
    if (end == std::string::npos) {
      end = text.size();
    }
    const std::string directory = text.substr(start, end - start);
    start = end + 1;
    for (const std::string& extension : extensions) {
      const std::filesystem::path candidate = std::filesystem::path(directory) / (name + extension);
      std::error_code error;
      if (std::filesystem::is_regular_file(candidate, error)) {
        return candidate.string();
      }
    }
  }
  return {};
}

std::uint16_t find_free_port() {
  ensure_test_sockets();
  const TestSocket socket = ::socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = 0;
  ::bind(socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
  socklen_t length = sizeof(address);
  ::getsockname(socket, reinterpret_cast<sockaddr*>(&address), &length);
  const std::uint16_t port = ntohs(address.sin_port);
  test_close(socket);
  return port;
}

// --- mock GDB server -----------------------------------------------------------

/// What the mock replies to one client packet.
struct MockReply {
  bool send = true;       ///< false: send nothing (the client must time out)
  std::string payload;    ///< the reply payload, or the raw bytes when `raw`
  bool raw = false;       ///< send `payload` verbatim instead of framing it
  bool skip_ack = false;  ///< do not acknowledge the client packet (send a NAK instead)
  std::string retry_raw;  ///< sent when the client NAKs the frame just sent
  bool close_after = false;
  /// When set, this (already framed) chunk is sent again and again until the
  /// server is stopped or the send fails, instead of `payload`. Simulates a
  /// peer flooding the client with output bytes.
  std::string flood_raw;
};

/// A minimal RSP server on a loopback TCP socket. It frames and checks the
/// client's packets independently of the library's codec, records what it
/// received, and lets each test script the replies.
class MockGdbServer {
 public:
  using Handler = std::function<MockReply(const std::string& packet)>;

  MockGdbServer() { open_listener(); }
  ~MockGdbServer() { stop(); }
  MockGdbServer(const MockGdbServer&) = delete;
  MockGdbServer& operator=(const MockGdbServer&) = delete;

  std::uint16_t port() const { return port_; }
  void set_handler(Handler handler) { handler_ = std::move(handler); }
  void start() {
    thread_ = std::thread([this] { run(); });
  }

  void stop() {
    stopping_ = true;
    if (thread_.joinable()) {
      thread_.join();
    }
    if (listener_ != kNoSocket) {
      test_close(listener_);
      listener_ = kNoSocket;
    }
  }

  std::vector<std::string> packets() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return packets_;
  }
  std::vector<char> control_bytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return control_;
  }

 private:
  void open_listener() {
    ensure_test_sockets();
    listener_ = ::socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    ::setsockopt(listener_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one),
                 sizeof(one));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;
    ::bind(listener_, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
    ::listen(listener_, 1);
    socklen_t length = sizeof(address);
    ::getsockname(listener_, reinterpret_cast<sockaddr*>(&address), &length);
    port_ = ntohs(address.sin_port);
  }

  void run() {
    while (!stopping_) {
      if (!wait_readable(listener_, 50)) {
        continue;
      }
      TestSocket client = ::accept(listener_, nullptr, nullptr);
      if (client == kNoSocket) {
        continue;
      }
      serve(client);
      test_close(client);
    }
  }

  void serve(TestSocket client) {
    std::string raw;
    enum class State { Idle, Payload, ChecksumHigh, ChecksumLow } state = State::Idle;
    unsigned received_checksum = 0;
    unsigned checksum = 0;
    while (!stopping_) {
      if (!wait_readable(client, 50)) {
        continue;
      }
      char buffer[512];
      const int count = ::recv(client, buffer, sizeof(buffer), 0);
      if (count <= 0) {
        return;
      }
      for (int i = 0; i < count; ++i) {
        const char c = buffer[i];
        switch (state) {
          case State::Idle:
            if (c == '$') {
              raw.clear();
              checksum = 0;
              state = State::Payload;
            } else if (c == '+' || c == '-') {
              std::string retry;
              {
                std::lock_guard<std::mutex> lock(mutex_);
                control_.push_back(c);
                if (c == '-') {
                  retry = std::move(retry_frame_);
                  retry_frame_.clear();
                }
              }
              if (!retry.empty()) {
                send_all(client, retry);
              }
            } else if (c == '\x03') {
              on_packet(std::string("\x03", 1), client);
            }
            break;
          case State::Payload:
            if (c == '#') {
              state = State::ChecksumHigh;
            } else {
              raw.push_back(c);
              checksum += static_cast<unsigned char>(c);
            }
            break;
          case State::ChecksumHigh: {
            const int digit = hex_value(c);
            if (digit < 0) {
              state = State::Idle;
              break;
            }
            received_checksum = static_cast<unsigned>(digit) << 4;
            state = State::ChecksumLow;
            break;
          }
          case State::ChecksumLow: {
            const int digit = hex_value(c);
            state = State::Idle;
            if (digit < 0) {
              break;
            }
            received_checksum |= static_cast<unsigned>(digit);
            if ((received_checksum & 0xffU) == (checksum & 0xffU)) {
              on_packet(raw, client);
            }
            break;
          }
        }
      }
    }
  }

  void on_packet(const std::string& packet, TestSocket client) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      packets_.push_back(packet);
    }
    const MockReply reply = handler_ ? handler_(packet) : MockReply{};
    if (!no_ack_mode_ && !reply.skip_ack) {
      send_all(client, "+");
    }
    if (!reply.flood_raw.empty()) {
      while (!stopping_ && send_all(client, reply.flood_raw)) {
      }
      return;
    }
    if (!reply.send) {
      return;
    }
    std::string bytes;
    if (reply.raw) {
      bytes = reply.payload;
    } else {
      bytes = remote::encode_packet(reply.payload);
    }
    {
      std::lock_guard<std::mutex> lock(mutex_);
      retry_frame_ = reply.retry_raw;
    }
    send_all(client, bytes);
    if (!reply.raw && packet == "QStartNoAckMode" && reply.payload == "OK") {
      no_ack_mode_ = true;
    }
    if (reply.close_after) {
      test_close(client);
    }
  }

  static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
      return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
      return c - 'a' + 10;
    }
    return -1;
  }

  TestSocket listener_ = kNoSocket;
  std::uint16_t port_ = 0;
  std::atomic<bool> stopping_{false};
  std::thread thread_;
  Handler handler_;
  bool no_ack_mode_ = false;
  mutable std::mutex mutex_;
  std::vector<std::string> packets_;
  std::vector<char> control_;
  std::string retry_frame_;
};

// --- the fake target the mock server emulates -----------------------------------

struct FakeTarget {
  static constexpr std::uint64_t kMemoryBase = 0x1000;

  enum class MemoryFault { None, Malformed, Truncated, Oversized, Timeout, BadChecksum, Nak };

  std::uint16_t packet_size = 0x400;
  bool offer_no_ack = true;
  bool support_vcont = true;
  bool hold_continue = false;
  bool exit_on_continue = false;
  bool console_before_stop = false;
  bool flood_output_on_continue = false;
  int exit_code = 0;
  bool watch_on_continue = false;
  std::string watch_stop_payload = "T05watch:1000;thread:1;";
  /// One-shot reply payload overrides for the register and watchpoint packets,
  /// so tests can hand the adapter malformed, empty, or refused replies.
  std::optional<std::string> next_p_reply;
  std::optional<std::string> next_g_reply;
  std::optional<std::string> next_G_reply;
  std::optional<std::string> next_Z_reply;
  std::optional<std::string> next_z_reply;
  std::function<std::optional<MockReply>(const std::string&)> interceptor;
  std::string last_g_write_payload;  ///< hex after `G`, as received
  MemoryFault next_memory_fault = MemoryFault::None;
  std::uint64_t rip = 0x1010;
  std::uint64_t rsp = 0x2000;
  std::uint64_t rbp = 0x2000;
  std::uint64_t rax = 0x42;
  std::uint32_t eflags = 0x202;
  std::vector<std::byte> memory = std::vector<std::byte>(0x1000);
  std::map<std::uint64_t, std::uint64_t> breakpoints;
  std::map<std::string, bool> watchpoints;  ///< "<type>,<addr>,<len>" -> active

  FakeTarget() {
    for (std::size_t i = 0; i < memory.size(); ++i) {
      memory[i] = static_cast<std::byte>(i & 0xffU);
    }
  }

  std::string register_payload() const {
    return remote::hex_encode(rax, 8) + remote::hex_encode(rip, 8) + remote::hex_encode(rsp, 8) +
           remote::hex_encode(rbp, 8) + remote::hex_encode(eflags, 4) + std::string(32, '1');
  }

  static std::string target_xml() {
    return "<?xml version=\"1.0\"?>\n"
           "<!DOCTYPE target SYSTEM \"gdb-target.dtd\">\n"
           "<target>\n"
           "  <architecture>i386:x86-64</architecture>\n"
           "  <xi:include href=\"x86-64-core.xml\"/>\n"
           "</target>\n";
  }

  static std::string core_xml() {
    return "<?xml version=\"1.0\"?>\n"
           "<feature name=\"org.gnu.gdb.i386.core\">\n"
           "  <reg name=\"rax\" bitsize=\"64\" type=\"int64\" regnum=\"0\"/>\n"
           "  <reg name=\"rip\" bitsize=\"64\" type=\"code_ptr\" regnum=\"1\"/>\n"
           "  <reg name=\"rsp\" bitsize=\"64\" type=\"data_ptr\" regnum=\"2\"/>\n"
           "  <reg name=\"rbp\" bitsize=\"64\" type=\"data_ptr\" regnum=\"3\"/>\n"
           "  <reg name=\"eflags\" bitsize=\"32\" type=\"i386_eflags\" regnum=\"4\"/>\n"
           "  <reg name=\"xmm0\" bitsize=\"128\" type=\"vec128\" regnum=\"5\"/>\n"
           "</feature>\n";
  }

  static std::string libraries_xml() {
    return "<library-list><library name=\"/lib/libc.so.6\" lm=\"0x7f0000000000\"/>"
           "</library-list>";
  }

  /// A qXfer chunk: at most 96 bytes, so that a short document still needs the
  /// client's continuation path.
  static MockReply xfer(const std::string& content, std::uint64_t offset, std::uint64_t length) {
    MockReply reply;
    if (offset >= content.size()) {
      reply.payload = "l";
      return reply;
    }
    const std::size_t at = static_cast<std::size_t>(offset);
    const std::size_t count =
        std::min<std::size_t>({content.size() - at, static_cast<std::size_t>(length), 96});
    const bool more = at + count < content.size();
    reply.payload = std::string(more ? "m" : "l") + content.substr(at, count);
    return reply;
  }

  static bool parse_xfer(const std::string& packet, std::string& object, std::string& annex,
                         std::uint64_t& offset, std::uint64_t& length) {
    const std::string prefix = "qXfer:";
    if (packet.rfind(prefix, 0) != 0) {
      return false;
    }
    const std::size_t object_end = packet.find(':', prefix.size());
    if (object_end == std::string::npos) {
      return false;
    }
    object = packet.substr(prefix.size(), object_end - prefix.size());
    const std::string read = ":read:";
    if (packet.compare(object_end, read.size(), read) != 0) {
      return false;
    }
    const std::size_t annex_start = object_end + read.size();
    const std::size_t annex_end = packet.find(':', annex_start);
    if (annex_end == std::string::npos) {
      return false;
    }
    annex = packet.substr(annex_start, annex_end - annex_start);
    const std::size_t comma = packet.find(',', annex_end);
    if (comma == std::string::npos) {
      return false;
    }
    auto parsed_offset = remote::parse_hex_u64(
        std::string_view(packet).substr(annex_end + 1, comma - annex_end - 1));
    auto parsed_length = remote::parse_hex_u64(std::string_view(packet).substr(comma + 1));
    if (!parsed_offset || !parsed_length) {
      return false;
    }
    offset = parsed_offset.value();
    length = parsed_length.value();
    return true;
  }

  MockReply read_memory(const std::string& packet) {
    MockReply reply;
    if (next_memory_fault != MemoryFault::None) {
      const MemoryFault fault = next_memory_fault;
      next_memory_fault = MemoryFault::None;
      switch (fault) {
        case MemoryFault::Malformed:
          reply.payload = "zzzz";
          return reply;
        case MemoryFault::Truncated:
          reply.raw = true;
          reply.payload = "$m1000,4";
          reply.close_after = true;
          return reply;
        case MemoryFault::Oversized:
          reply.raw = true;
          reply.payload = "$" + std::string(2000, 'a');
          return reply;
        case MemoryFault::Timeout:
          reply.send = false;
          return reply;
        case MemoryFault::BadChecksum: {
          reply.raw = true;
          reply.payload = "$m1000,4#00";
          reply.retry_raw = remote::encode_packet(
              remote::hex_encode(std::span<const std::byte>(memory.data(), 4)));
          return reply;
        }
        case MemoryFault::Nak:
          reply.raw = true;
          reply.skip_ack = true;
          reply.payload = "-";
          return reply;
        case MemoryFault::None:
          break;
      }
    }
    const std::size_t comma = packet.find(',');
    if (comma == std::string::npos) {
      reply.payload = "E01";
      return reply;
    }
    auto address = remote::parse_hex_u64(std::string_view(packet).substr(1, comma - 1));
    auto length = remote::parse_hex_u64(std::string_view(packet).substr(comma + 1));
    if (!address || !length || address.value() < kMemoryBase ||
        address.value() - kMemoryBase > memory.size() ||
        length.value() > memory.size() - (address.value() - kMemoryBase)) {
      reply.payload = "E01";
      return reply;
    }
    reply.payload = remote::hex_encode(std::span<const std::byte>(
        memory.data() + (address.value() - kMemoryBase), static_cast<std::size_t>(length.value())));
    return reply;
  }

  MockReply write_memory(const std::string& packet) {
    MockReply reply;
    const std::size_t comma = packet.find(',');
    const std::size_t colon = packet.find(':');
    if (comma == std::string::npos || colon == std::string::npos) {
      reply.payload = "E01";
      return reply;
    }
    auto address = remote::parse_hex_u64(std::string_view(packet).substr(1, comma - 1));
    auto length =
        remote::parse_hex_u64(std::string_view(packet).substr(comma + 1, colon - comma - 1));
    auto bytes = remote::hex_decode(std::string_view(packet).substr(colon + 1));
    if (!address || !length || !bytes || address.value() < kMemoryBase ||
        address.value() - kMemoryBase > memory.size() || length.value() != bytes.value().size() ||
        length.value() > memory.size() - (address.value() - kMemoryBase)) {
      reply.payload = "E01";
      return reply;
    }
    std::copy(bytes.value().begin(), bytes.value().end(),
              memory.begin() + static_cast<std::ptrdiff_t>(address.value() - kMemoryBase));
    reply.payload = "OK";
    return reply;
  }

  MockReply write_register(const std::string& packet) {
    MockReply reply;
    const std::size_t equals = packet.find('=');
    if (equals == std::string::npos) {
      reply.payload = "E01";
      return reply;
    }
    auto number = remote::parse_hex_u64(std::string_view(packet).substr(1, equals - 1));
    auto bytes = remote::hex_decode(std::string_view(packet).substr(equals + 1));
    if (!number || !bytes) {
      reply.payload = "E01";
      return reply;
    }
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < bytes.value().size() && i < 8; ++i) {
      value |= std::to_integer<std::uint64_t>(bytes.value()[i]) << (8 * i);
    }
    switch (number.value()) {
      case 0:
        rax = value;
        break;
      case 1:
        rip = value;
        break;
      case 2:
        rsp = value;
        break;
      case 3:
        rbp = value;
        break;
      case 4:
        eflags = static_cast<std::uint32_t>(value);
        break;
      default:
        reply.payload = "E01";
        return reply;
    }
    reply.payload = "OK";
    return reply;
  }

  MockReply read_register(const std::string& packet) {
    MockReply reply;
    if (next_p_reply) {
      reply.payload = std::move(next_p_reply.value());
      next_p_reply.reset();
      return reply;
    }
    auto number = remote::parse_hex_u64(std::string_view(packet).substr(1));
    if (!number) {
      reply.payload = "E01";
      return reply;
    }
    switch (number.value()) {
      case 0:
        reply.payload = remote::hex_encode(rax, 8);
        break;
      case 1:
        reply.payload = remote::hex_encode(rip, 8);
        break;
      case 2:
        reply.payload = remote::hex_encode(rsp, 8);
        break;
      case 3:
        reply.payload = remote::hex_encode(rbp, 8);
        break;
      case 4:
        reply.payload = remote::hex_encode(eflags, 4);
        break;
      case 5:  // xmm0, as in register_payload
        reply.payload = std::string(32, '1');
        break;
      default:
        reply.payload = "E01";
        break;
    }
    return reply;
  }

  MockReply write_all_registers(const std::string& packet) {
    MockReply reply;
    if (next_G_reply) {
      reply.payload = std::move(next_G_reply.value());
      next_G_reply.reset();
      return reply;
    }
    auto bytes = remote::hex_decode(std::string_view(packet).substr(1));
    // rax, rip, rsp, rbp (8 each), eflags (4) and xmm0 (16).
    if (!bytes || bytes.value().size() != 52) {
      reply.payload = "E01";
      return reply;
    }
    last_g_write_payload = packet.substr(1);
    const auto word = [&bytes](std::size_t offset, std::size_t count) {
      std::uint64_t value = 0;
      for (std::size_t i = 0; i < count; ++i) {
        value |= std::to_integer<std::uint64_t>(bytes.value()[offset + i]) << (8 * i);
      }
      return value;
    };
    rax = word(0, 8);
    rip = word(8, 8);
    rsp = word(16, 8);
    rbp = word(24, 8);
    eflags = static_cast<std::uint32_t>(word(32, 4));
    reply.payload = "OK";
    return reply;
  }

  MockReply handle(const std::string& packet) {
    if (interceptor) {
      if (auto intercepted = interceptor(packet)) {
        return *intercepted;
      }
    }
    MockReply reply;
    if (packet == "\x03") {
      reply.payload = "T02thread:1;";
      return reply;
    }
    if (packet.rfind("qSupported", 0) == 0) {
      reply.payload = "PacketSize=" + remote::hex_encode(packet_size) + ";" +
                      (offer_no_ack ? "QStartNoAckMode+;" : "") +
                      (support_vcont ? "vContSupported+;" : "") +
                      "qXfer:features:read+;qXfer:libraries:read+;"
                      "swbreak+;hwbreak+;";
      return reply;
    }
    if (packet == "QStartNoAckMode") {
      reply.payload = "OK";
      return reply;
    }
    if (packet == "?") {
      reply.payload = "T05thread:1;";
      return reply;
    }
    if (packet == "qHostInfo") {
      reply.payload = "arch:i386:x86-64;endian:little;ptrsize:8;";
      return reply;
    }
    if (packet == "qProcessInfo") {
      reply.payload = "pid:1234;endian:little;ptrsize:8;";
      return reply;
    }
    if (packet == "qC") {
      reply.payload = "QC1";
      return reply;
    }
    if (packet == "qfThreadInfo") {
      reply.payload = "m1,2";
      return reply;
    }
    if (packet == "qsThreadInfo") {
      reply.payload = "l";
      return reply;
    }
    if (packet.rfind("qThreadExtraInfo,", 0) == 0) {
      reply.payload = remote::hex_encode("worker");
      return reply;
    }
    if (packet == "qAttached") {
      reply.payload = "1";
      return reply;
    }
    if (packet == "vCont?") {
      reply.payload = "vCont;c;C;s;S";
      return reply;
    }
    if (packet == "g") {
      if (next_g_reply) {
        reply.payload = std::move(next_g_reply.value());
        next_g_reply.reset();
        return reply;
      }
      reply.payload = register_payload();
      return reply;
    }
    if (packet.rfind("p", 0) == 0) {
      return read_register(packet);
    }
    if (packet.rfind("P", 0) == 0) {
      return write_register(packet);
    }
    if (packet.rfind("G", 0) == 0) {
      return write_all_registers(packet);
    }
    if (packet.rfind("m", 0) == 0) {
      return read_memory(packet);
    }
    if (packet.rfind("M", 0) == 0) {
      return write_memory(packet);
    }
    if (packet.rfind("Z0,", 0) == 0 || packet.rfind("z0,", 0) == 0) {
      const bool insert = packet[0] == 'Z';
      const std::size_t comma = packet.find(',', 3);
      auto address = remote::parse_hex_u64(std::string_view(packet).substr(3, comma - 3));
      if (!address) {
        reply.payload = "E01";
        return reply;
      }
      if (insert) {
        breakpoints[address.value()] = address.value();
      } else {
        breakpoints.erase(address.value());
      }
      reply.payload = "OK";
      return reply;
    }
    if (packet.rfind("Z2,", 0) == 0 || packet.rfind("Z3,", 0) == 0 || packet.rfind("Z4,", 0) == 0 ||
        packet.rfind("z2,", 0) == 0 || packet.rfind("z3,", 0) == 0 || packet.rfind("z4,", 0) == 0) {
      const bool insert = packet[0] == 'Z';
      auto& override_reply = insert ? next_Z_reply : next_z_reply;
      if (override_reply) {
        reply.payload = std::move(override_reply.value());
        override_reply.reset();
        return reply;
      }
      const std::string key = packet.substr(1);
      if (insert) {
        watchpoints[key] = true;
      } else {
        watchpoints.erase(key);
      }
      reply.payload = "OK";
      return reply;
    }
    if (packet == "c" || packet == "vCont;c") {
      if (flood_output_on_continue) {
        reply.flood_raw = remote::encode_packet("Ohello");
        reply.send = false;
        return reply;
      }
      if (hold_continue) {
        reply.send = false;
        return reply;
      }
      if (exit_on_continue) {
        reply.payload = "W" + remote::hex_encode(static_cast<std::uint64_t>(exit_code));
        return reply;
      }
      if (console_before_stop) {
        reply.raw = true;
        reply.payload =
            remote::encode_packet("Ohello") +
            remote::encode_packet(watch_on_continue ? watch_stop_payload : "T05thread:1;");
        return reply;
      }
      reply.payload = watch_on_continue ? watch_stop_payload : "T05thread:1;";
      return reply;
    }
    if (packet == "s" || packet.rfind("vCont;s", 0) == 0) {
      reply.payload = "S05";
      return reply;
    }
    if (packet == "D") {
      reply.payload = "OK";
      return reply;
    }
    if (packet == "k") {
      reply.send = false;
      reply.close_after = true;
      return reply;
    }
    std::string object;
    std::string annex;
    std::uint64_t offset = 0;
    std::uint64_t length = 0;
    if (parse_xfer(packet, object, annex, offset, length)) {
      if (object == "features" && annex == "target.xml") {
        return xfer(target_xml(), offset, length);
      }
      if (object == "features" && annex == "x86-64-core.xml") {
        return xfer(core_xml(), offset, length);
      }
      if (object == "libraries" && annex.empty()) {
        return xfer(libraries_xml(), offset, length);
      }
    }
    reply.payload = "";  // an unsupported packet gets an empty reply
    return reply;
  }
};

// --- scripted/flooding transport for direct Client tests -------------------------

/// A transport that serves scripted chunks in order, then (when `repeat`
/// is set) cycles those bytes forever, ignoring the caller's timeout the
/// way a peer whose bytes are always already waiting would. Writes are
/// recorded.
class ScriptedTransport final : public remote::Transport {
 public:
  std::vector<std::string> script;
  std::string_view repeat;
  std::string written;
  std::size_t reads = 0;

  donkey::Result<std::size_t> read(std::span<std::byte> buffer, int timeout_ms) override {
    ++reads;
    (void)timeout_ms;
    if (script_index_ < script.size()) {
      const std::string& chunk = script[script_index_];
      const std::size_t count = std::min(buffer.size(), chunk.size() - script_offset_);
      if (count > 0) {
        std::memcpy(buffer.data(), chunk.data() + script_offset_, count);
      }
      script_offset_ += count;
      if (script_offset_ >= chunk.size()) {
        ++script_index_;
        script_offset_ = 0;
      }
      return count;
    }
    if (!repeat.empty()) {
      for (std::size_t i = 0; i < buffer.size(); ++i) {
        buffer[i] = static_cast<std::byte>(static_cast<unsigned char>(repeat[repeat_offset_]));
        repeat_offset_ = (repeat_offset_ + 1) % repeat.size();
      }
      return buffer.size();
    }
    return std::size_t{0};
  }

  donkey::Result<bool> write(std::span<const std::byte> data) override {
    written.append(reinterpret_cast<const char*>(data.data()), data.size());
    return true;
  }

  void close() noexcept override {}

 private:
  std::size_t script_index_ = 0;
  std::size_t script_offset_ = 0;
  std::size_t repeat_offset_ = 0;
};

remote::RspOptions client_options(int timeout_ms) {
  remote::RspOptions options;
  options.timeout_ms = timeout_ms;
  return options;
}

// --- fixtures -------------------------------------------------------------------

class GdbRemoteTest : public ::testing::Test {
 protected:
  void SetUp() override {
    server_.set_handler([this](const std::string& packet) { return target_.handle(packet); });
    server_.start();
  }
  void TearDown() override { server_.stop(); }

  std::unique_ptr<GdbRemoteAdapter> connect_adapter(int timeout_ms = 500) {
    auto adapter = std::make_unique<GdbRemoteAdapter>(
        GdbRemoteEndpoint{"127.0.0.1", server_.port(), timeout_ms});
    if (!adapter->attach(server_.port())) {
      return nullptr;
    }
    return adapter;
  }

  MockGdbServer server_;
  FakeTarget target_;
};

// --- framing and decoding ---------------------------------------------------------

remote::DecodeEvent decode_bytes(const std::string& bytes, remote::PacketDecoder& decoder) {
  remote::DecodeEvent last;
  for (char c : bytes) {
    auto event = decoder.feed(static_cast<std::byte>(static_cast<unsigned char>(c)));
    if (event.kind != remote::EventKind::None) {
      last = std::move(event);
    }
  }
  return last;
}

TEST(GdbRemote, PacketEncodingCarriesItsChecksum) {
  EXPECT_EQ(remote::encode_packet("abc"), "$abc#26");
  EXPECT_EQ(remote::encode_packet(""), "$#00");
}

TEST(GdbRemote, PacketDecoderReadsAFrame) {
  remote::PacketDecoder decoder;
  auto event = decode_bytes(remote::encode_packet("Hello"), decoder);
  ASSERT_EQ(event.kind, remote::EventKind::Packet);
  EXPECT_EQ(event.payload, "Hello");
}

TEST(GdbRemote, PacketDecoderUnescapesBinaryPayload) {
  std::string binary;
  for (int c = 0; c < 256; ++c) {
    binary.push_back(static_cast<char>(c));
  }
  remote::PacketDecoder decoder;
  auto event = decode_bytes(remote::encode_packet(binary), decoder);
  ASSERT_EQ(event.kind, remote::EventKind::Packet);
  EXPECT_EQ(event.payload, binary);
}

TEST(GdbRemote, PacketDecoderExpandsRunLengthEncoding) {
  remote::PacketDecoder decoder;
  // 'a' + '*' + ' ' (space): repeat 'a' three more times.
  auto event = decode_bytes("$a* #ab", decoder);
  ASSERT_EQ(event.kind, remote::EventKind::Packet);
  EXPECT_EQ(event.payload, "aaaa");
}

TEST(GdbRemote, PacketDecoderRejectsABadChecksum) {
  remote::PacketDecoder decoder;
  auto event = decode_bytes("$abc#00", decoder);
  EXPECT_EQ(event.kind, remote::EventKind::Error);
  EXPECT_FALSE(event.error.empty());
}

TEST(GdbRemote, PacketDecoderRejectsANonHexChecksum) {
  remote::PacketDecoder decoder;
  auto event = decode_bytes("$abc#zz", decoder);
  EXPECT_EQ(event.kind, remote::EventKind::Error);
}

TEST(GdbRemote, PacketDecoderWaitsForATruncatedFrame) {
  remote::PacketDecoder decoder;
  auto event = decode_bytes("$abc", decoder);
  EXPECT_EQ(event.kind, remote::EventKind::None);
  EXPECT_TRUE(decoder.in_packet());
  event = decode_bytes("#26", decoder);
  EXPECT_EQ(event.kind, remote::EventKind::Packet);
  EXPECT_EQ(event.payload, "abc");
  EXPECT_FALSE(decoder.in_packet());
}

TEST(GdbRemote, PacketDecoderRejectsAnOversizedFrame) {
  remote::PacketDecoder decoder(4);
  auto event = decode_bytes("$aaaaa", decoder);
  EXPECT_EQ(event.kind, remote::EventKind::Error);
  EXPECT_NE(event.error.find("larger"), std::string::npos);
}

TEST(GdbRemote, PacketDecoderReportsAcksAndNaks) {
  remote::PacketDecoder decoder;
  EXPECT_EQ(decoder.feed(std::byte{'+'}).kind, remote::EventKind::Ack);
  EXPECT_EQ(decoder.feed(std::byte{'-'}).kind, remote::EventKind::Nak);
}

TEST(GdbRemote, RunLengthExpansionIsBounded) {
  auto expanded = remote::expand_run_length("a* ", 10);
  ASSERT_TRUE(expanded);
  EXPECT_EQ(expanded.value(), "aaaa");
  EXPECT_FALSE(remote::expand_run_length("a*", 10));
  EXPECT_FALSE(remote::expand_run_length("* ", 10));
  EXPECT_FALSE(remote::expand_run_length("a* ", 3));
}

TEST(GdbRemote, UnescapingIsBounded) {
  auto unescaped = remote::unescape_payload("}\n", 10);
  ASSERT_TRUE(unescaped);
  EXPECT_EQ(unescaped.value(), "*");
  EXPECT_FALSE(remote::unescape_payload("}", 10));
  EXPECT_FALSE(remote::unescape_payload("}\n}\n", 1));
}

TEST(GdbRemote, HexEncodingNamesByteOrder) {
  EXPECT_EQ(remote::hex_encode(0x1234, 2, true), "3412");
  EXPECT_EQ(remote::hex_encode(0x1234, 2, false), "1234");
  EXPECT_EQ(remote::hex_encode(0x1234), "1234");
  EXPECT_EQ(remote::hex_encode(0), "0");
  EXPECT_EQ(remote::hex_encode(0x1000), "1000");
}

TEST(GdbRemote, HexDecodingRejectsBadInput) {
  auto bytes = remote::hex_decode("3412");
  ASSERT_TRUE(bytes);
  EXPECT_EQ(std::to_integer<int>(bytes.value()[0]), 0x34);
  EXPECT_EQ(std::to_integer<int>(bytes.value()[1]), 0x12);
  EXPECT_FALSE(remote::hex_decode("123"));
  EXPECT_FALSE(remote::hex_decode("zz"));
}

// --- qSupported ---------------------------------------------------------------

TEST(GdbRemote, QSupportedFeaturesAreParsed) {
  const auto features = remote::parse_qsupported(
      "PacketSize=400;QStartNoAckMode+;vContSupported+;qXfer:features:read+;"
      "qXfer:libraries:read-;multiprocess-;xmlRegisters=i386");
  EXPECT_EQ(features.packet_size, 0x400U);
  EXPECT_TRUE(features.no_ack_mode);
  EXPECT_TRUE(features.vcont);
  EXPECT_TRUE(features.xfer_features);
  EXPECT_FALSE(features.xfer_libraries);
  EXPECT_TRUE(features.has("multiprocess"));
  EXPECT_EQ(features.value("multiprocess"), "-");
  EXPECT_EQ(features.value("xmlRegisters"), "i386");
}

TEST(GdbRemote, QSupportedWithoutFeaturesKeepsDefaults) {
  const auto features = remote::parse_qsupported("");
  EXPECT_EQ(features.packet_size, 0U);
  EXPECT_FALSE(features.no_ack_mode);
  EXPECT_FALSE(features.vcont);
  EXPECT_FALSE(features.xfer_features);
}

// --- stop replies and threads ---------------------------------------------------

TEST(GdbRemote, StopRepliesAreParsed) {
  auto stopped = remote::parse_stop_reply("T05thread:1;06:0000;watch:1000;");
  ASSERT_TRUE(stopped);
  EXPECT_EQ(stopped.value().kind, remote::StopReply::Kind::Signal);
  EXPECT_EQ(stopped.value().signal, 5);
  EXPECT_EQ(stopped.value().thread_id, 1U);
  EXPECT_EQ(stopped.value().address, 0x1000U);
  ASSERT_EQ(stopped.value().registers.count(6), 1U);
  EXPECT_EQ(stopped.value().registers.at(6), 0U);

  auto plain = remote::parse_stop_reply("S0b");
  ASSERT_TRUE(plain);
  EXPECT_EQ(plain.value().signal, 11);

  auto exited = remote::parse_stop_reply("W07");
  ASSERT_TRUE(exited);
  EXPECT_EQ(exited.value().kind, remote::StopReply::Kind::Exited);
  EXPECT_EQ(exited.value().exit_code, 7);

  auto killed = remote::parse_stop_reply("X0b");
  ASSERT_TRUE(killed);
  EXPECT_EQ(killed.value().kind, remote::StopReply::Kind::ExitedWithSignal);
  EXPECT_EQ(killed.value().signal, 11);
}

TEST(GdbRemote, MalformedStopRepliesAreRejected) {
  EXPECT_FALSE(remote::parse_stop_reply(""));
  EXPECT_FALSE(remote::parse_stop_reply("T"));
  EXPECT_FALSE(remote::parse_stop_reply("T05thread"));
  EXPECT_FALSE(remote::parse_stop_reply("T05thread:zz;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05watch:;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05rwatch:;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05awatch:;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05watch:zzzz;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05rwatch:0x1000;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05awatch:10000000000000000;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05watch:1000;rwatch:2000;"));
  EXPECT_FALSE(remote::parse_stop_reply("T05watch:1000;watch:1000;"));
  EXPECT_FALSE(remote::parse_stop_reply("Ohello"));
  EXPECT_FALSE(remote::parse_stop_reply("E01"));
}

TEST(GdbRemote, WatchpointStopRepliesKeepExactAddress) {
  auto write = remote::parse_stop_reply("T05watch:1000;10:2000;");
  ASSERT_TRUE(write);
  EXPECT_EQ(write.value().address, 0x1000U);
  EXPECT_EQ(write.value().field("watch"), "1000");

  auto read = remote::parse_stop_reply("T05rwatch:2008;thread:3;");
  ASSERT_TRUE(read);
  EXPECT_EQ(read.value().address, 0x2008U);
  EXPECT_EQ(read.value().field("rwatch"), "2008");
  EXPECT_EQ(read.value().thread_id, 3U);

  auto access = remote::parse_stop_reply("T05awatch:fffffffffffffff8;");
  ASSERT_TRUE(access);
  EXPECT_EQ(access.value().address, 0xfffffffffffffff8ULL);
  EXPECT_EQ(access.value().field("awatch"), "fffffffffffffff8");

  // Watchpoint at address 0 must not be overwritten by the PC register (16 = 0x10).
  auto zero = remote::parse_stop_reply("T05watch:0;10:2000;");
  ASSERT_TRUE(zero);
  EXPECT_EQ(zero.value().address, 0U);
  EXPECT_EQ(zero.value().field("watch"), "0");
}

TEST(GdbRemote, ThreadListsAreParsed) {
  std::vector<std::uint64_t> ids;
  auto done = remote::parse_thread_list("m1,2,3", ids);
  ASSERT_TRUE(done);
  EXPECT_FALSE(done.value());
  EXPECT_EQ(ids, (std::vector<std::uint64_t>{1, 2, 3}));
  EXPECT_TRUE(remote::parse_thread_list("l", ids).value());
  EXPECT_EQ(ids.size(), 3U);
  EXPECT_FALSE(remote::parse_thread_list("mzz", ids));
  EXPECT_FALSE(remote::parse_thread_list("", ids));
  EXPECT_FALSE(remote::parse_thread_list("m", ids));
}

// --- target description and libraries ----------------------------------------------

TEST(GdbRemote, TargetXmlNamesRegisters) {
  auto description = remote::parse_target_xml(FakeTarget::target_xml() + FakeTarget::core_xml());
  ASSERT_TRUE(description);
  EXPECT_EQ(description.value().architecture, "i386:x86-64");
  ASSERT_EQ(description.value().registers.size(), 6U);
  EXPECT_EQ(description.value().registers[0].name, "rax");
  EXPECT_EQ(description.value().registers[0].number, 0U);
  EXPECT_EQ(description.value().registers[0].size_bytes(), 8U);
  EXPECT_EQ(description.value().registers[4].name, "eflags");
  EXPECT_EQ(description.value().registers[4].size_bytes(), 4U);
  EXPECT_EQ(description.value().registers[5].name, "xmm0");
  EXPECT_EQ(description.value().registers[5].size_bytes(), 16U);
}

TEST(GdbRemote, TargetXmlCollectsIncludesAndAssignsNumbers) {
  const std::string xml =
      "<target><architecture>aarch64</architecture><xi:include href=\"core.xml\"/>"
      "<reg name=\"x0\" bitsize=\"64\"/><reg name=\"sp\" bitsize=\"64\" regnum=\"31\"/>"
      "</target>";
  auto description = remote::parse_target_xml(xml);
  ASSERT_TRUE(description);
  ASSERT_EQ(description.value().registers.size(), 2U);
  EXPECT_EQ(description.value().registers[0].number, 0U);
  EXPECT_EQ(description.value().registers[1].number, 31U);
  ASSERT_EQ(description.value().includes.size(), 1U);
  EXPECT_EQ(description.value().includes[0], "core.xml");
}

TEST(GdbRemote, TargetXmlRejectsMalformedInput) {
  EXPECT_FALSE(remote::parse_target_xml("<target><reg name=\"rax\" bitsize=\"64\""));
  EXPECT_FALSE(remote::parse_target_xml("<target><reg name=\"rax\"/></target>"));
  EXPECT_FALSE(
      remote::parse_target_xml("<target><reg name=\"a\" bitsize=\"64\" regnum=\"1\"/>"
                               "<reg name=\"b\" bitsize=\"64\" regnum=\"1\"/></target>"));
}

TEST(GdbRemote, LibrariesXmlIsParsed) {
  auto libraries = remote::parse_libraries_xml(FakeTarget::libraries_xml());
  ASSERT_TRUE(libraries);
  ASSERT_EQ(libraries.value().size(), 1U);
  EXPECT_EQ(libraries.value()[0].name, "/lib/libc.so.6");
  EXPECT_EQ(libraries.value()[0].load_address, 0x7f0000000000U);
  EXPECT_FALSE(remote::parse_libraries_xml("<library-list><library name=\"a\""));
}

// --- total deadlines: a flooding peer cannot keep a wait alive -------------------

TEST(GdbRemote, ClientRequestAndWaitStopStillWorkOverScriptedTransport) {
  auto transport = std::make_unique<ScriptedTransport>();
  transport->script = {"+", remote::encode_packet("OK"), "+", remote::encode_packet("Ohello"),
                       remote::encode_packet("T05thread:1;")};
  remote::Client client(std::move(transport), client_options(1000));
  auto reply = client.request("g");
  ASSERT_TRUE(reply);
  EXPECT_EQ(reply.value(), "OK");
  auto stop = client.request_stop("c", 1000);
  ASSERT_TRUE(stop);
  EXPECT_EQ(stop.value(), "T05thread:1;");
}

TEST(GdbRemote, AnAckFloodTimesOutAtTheTotalDeadline) {
  auto transport = std::make_unique<ScriptedTransport>();
  ScriptedTransport* raw = transport.get();
  raw->repeat = "+";
  remote::Client client(std::move(transport), client_options(100));
  const auto started = std::chrono::steady_clock::now();
  auto reply = client.request("g");
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started)
                           .count();
  ASSERT_FALSE(reply);
  EXPECT_EQ(reply.diagnostic().code, "debug.rsp_timeout");
  EXPECT_GE(elapsed, 90);
  EXPECT_LT(elapsed, 2000);
  EXPECT_GT(raw->reads, 1U);
}

TEST(GdbRemote, ABadFrameFloodTimesOutAtTheAckDeadline) {
  auto transport = std::make_unique<ScriptedTransport>();
  transport->repeat = "$abc#00";
  remote::Client client(std::move(transport), client_options(100));
  const auto started = std::chrono::steady_clock::now();
  auto reply = client.request("g");
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started)
                           .count();
  ASSERT_FALSE(reply);
  EXPECT_EQ(reply.diagnostic().code, "debug.rsp_timeout");
  EXPECT_GE(elapsed, 90);
  EXPECT_LT(elapsed, 2000);
}

TEST(GdbRemote, APacketFloodBeforeTheAckIsBounded) {
  const std::string flood = remote::encode_packet("Ohello");
  auto transport = std::make_unique<ScriptedTransport>();
  transport->repeat = flood;
  remote::Client client(std::move(transport), client_options(100));
  const auto started = std::chrono::steady_clock::now();
  auto reply = client.request("g");
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started)
                           .count();
  ASSERT_FALSE(reply);
  EXPECT_EQ(reply.diagnostic().code, "debug.rsp_pending_limit");
  EXPECT_LT(elapsed, 2000);
}

TEST(GdbRemote, AnOutputFloodTimesOutAtTheStopDeadline) {
  const std::string flood = remote::encode_packet("Ohello");
  auto transport = std::make_unique<ScriptedTransport>();
  transport->repeat = flood;
  remote::Client client(std::move(transport), client_options(1000));
  const auto started = std::chrono::steady_clock::now();
  auto stop = client.wait_stop(100);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started)
                           .count();
  ASSERT_FALSE(stop);
  EXPECT_EQ(stop.diagnostic().code, "debug.rsp_timeout");
  EXPECT_GE(elapsed, 90);
  EXPECT_LT(elapsed, 2000);
}

TEST(GdbRemote, AZeroTimeoutPollConsumesOneBatchOnly) {
  auto transport = std::make_unique<ScriptedTransport>();
  ScriptedTransport* raw = transport.get();
  raw->repeat = "+";
  remote::Client client(std::move(transport), client_options(1000));
  const auto started = std::chrono::steady_clock::now();
  auto packet = client.poll_packet(0);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started)
                           .count();
  ASSERT_TRUE(packet);
  EXPECT_FALSE(packet.value().has_value());
  EXPECT_EQ(raw->reads, 1U);
  EXPECT_LT(elapsed, 2000);
}

// --- the adapter against the mock server -----------------------------------------

TEST_F(GdbRemoteTest, ConnectNegotiatesAndReadsTheInitialStop) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  const auto packets = server_.packets();
  ASSERT_FALSE(packets.empty());
  EXPECT_EQ(packets[0].rfind("qSupported", 0), 0);
  EXPECT_NE(std::find(packets.begin(), packets.end(), "QStartNoAckMode"), packets.end());
  EXPECT_NE(std::find(packets.begin(), packets.end(), "?"), packets.end());
  EXPECT_NE(std::find(packets.begin(), packets.end(), "qHostInfo"), packets.end());
}

TEST_F(GdbRemoteTest, NoAckModeStopsAcknowledgements) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  const auto control = server_.control_bytes();
  // Two acknowledgements (qSupported's reply and the no-ack OK) arrive before
  // the switch; nothing after it.
  EXPECT_EQ(std::count(control.begin(), control.end(), '+'), 2);
}

TEST_F(GdbRemoteTest, AckModeAcknowledgesServerPackets) {
  target_.offer_no_ack = false;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  const auto control = server_.control_bytes();
  EXPECT_GE(std::count(control.begin(), control.end(), '+'), 3);
}

TEST_F(GdbRemoteTest, ReadsRegistersFromTheTargetDescription) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto registers = adapter->read_registers();
  ASSERT_TRUE(registers);
  const auto& list = registers.value();
  ASSERT_EQ(list.size(), 5U);
  EXPECT_EQ(list[0].name, "rax");
  EXPECT_EQ(list[0].value, 0x42U);
  EXPECT_EQ(list[1].name, "rip");
  EXPECT_EQ(list[1].value, 0x1010U);
  EXPECT_EQ(list[2].name, "rsp");
  EXPECT_EQ(list[3].name, "rbp");
  EXPECT_EQ(list[4].name, "eflags");
  EXPECT_EQ(list[4].value, 0x202U);
  EXPECT_EQ(list[4].size, 4);
  // xmm0 is 16 bytes wide: it is consumed from g but cannot be a RegisterValue.
  EXPECT_EQ(
      std::count_if(list.begin(), list.end(),
                    [](const donkey::debug::RegisterValue& reg) { return reg.name == "xmm0"; }),
      0);
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "qXfer:features:read:target.xml:0,400"),
            packets.end());
  EXPECT_TRUE(std::any_of(packets.begin(), packets.end(), [](const std::string& packet) {
    return packet.rfind("qXfer:features:read:x86-64-core.xml:", 0) == 0;
  }));
}

TEST_F(GdbRemoteTest, WritesARegister) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->write_register("rip", 0x12345678));
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "P1=7856341200000000"), packets.end());
  auto registers = adapter->read_registers();
  ASSERT_TRUE(registers);
  EXPECT_EQ(registers.value()[1].value, 0x12345678U);
  EXPECT_FALSE(adapter->write_register("nosuchreg", 1));
  EXPECT_FALSE(adapter->write_register("xmm0", 1));  // wider than 64 bits
}

TEST_F(GdbRemoteTest, ReadsASingleRegisterWithP) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto rip = adapter->read_register("rip");
  ASSERT_TRUE(rip);
  EXPECT_EQ(rip.value().name, "rip");
  EXPECT_EQ(rip.value().value, 0x1010U);
  EXPECT_EQ(rip.value().size, 8);
  auto eflags = adapter->read_register("eflags");
  ASSERT_TRUE(eflags);
  EXPECT_EQ(eflags.value().value, 0x202U);
  EXPECT_EQ(eflags.value().size, 4);
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "p1"), packets.end());
  EXPECT_NE(std::find(packets.begin(), packets.end(), "p4"), packets.end());

  auto unknown = adapter->read_register("nosuchreg");
  ASSERT_FALSE(unknown);
  EXPECT_EQ(unknown.diagnostic().code, "debug.no_register");
  auto wide = adapter->read_register("xmm0");
  ASSERT_FALSE(wide);
  EXPECT_EQ(wide.diagnostic().code, "debug.register_too_wide");
  const auto after = server_.packets();
  EXPECT_EQ(std::count(after.begin(), after.end(), "p5"), 0);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
}

TEST_F(GdbRemoteTest, MalformedSingleRegisterRepliesAreRejected) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);

  target_.next_p_reply = "abcd";  // two bytes where rax needs eight
  auto short_reply = adapter->read_register("rax");
  ASSERT_FALSE(short_reply);
  EXPECT_EQ(short_reply.diagnostic().code, "debug.rsp_register_mismatch");

  target_.next_p_reply = std::string(18, '0');  // nine bytes where rax needs eight
  auto long_reply = adapter->read_register("rax");
  ASSERT_FALSE(long_reply);
  EXPECT_EQ(long_reply.diagnostic().code, "debug.rsp_register_mismatch");

  target_.next_p_reply = "";
  auto empty_reply = adapter->read_register("rax");
  ASSERT_FALSE(empty_reply);
  EXPECT_EQ(empty_reply.diagnostic().code, "debug.rsp_register_mismatch");

  target_.next_p_reply = "zzzzzzzzzzzzzzzz";
  auto bad_hex = adapter->read_register("rax");
  ASSERT_FALSE(bad_hex);
  EXPECT_EQ(bad_hex.diagnostic().code, "debug.rsp_bad_hex");

  target_.next_p_reply = std::string(16, 'x');  // marked unavailable
  auto unavailable = adapter->read_register("rax");
  ASSERT_FALSE(unavailable);
  EXPECT_EQ(unavailable.diagnostic().code, "debug.rsp_register_unavailable");

  target_.next_p_reply = "E01";
  auto refused = adapter->read_register("rax");
  ASSERT_FALSE(refused);
  EXPECT_EQ(refused.diagnostic().code, "debug.rsp_remote_error");

  auto recovered = adapter->read_register("rax");
  ASSERT_TRUE(recovered);
  EXPECT_EQ(recovered.value().value, 0x42U);
}

TEST_F(GdbRemoteTest, WritesAllRegistersWithG) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  const std::vector<donkey::debug::RegisterValue> values{{"rax", 0x1111, 8}, {"eflags", 0x303, 4}};
  ASSERT_TRUE(adapter->write_registers(values));
  const std::string expected =
      remote::hex_encode(0x1111ULL, 8) + remote::hex_encode(target_.rip, 8) +
      remote::hex_encode(target_.rsp, 8) + remote::hex_encode(target_.rbp, 8) +
      remote::hex_encode(0x303ULL, 4) + std::string(32, '1');
  EXPECT_EQ(target_.last_g_write_payload, expected);
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "G" + expected), packets.end());
  EXPECT_EQ(target_.rax, 0x1111U);
  EXPECT_EQ(target_.eflags, 0x303U);
  EXPECT_EQ(target_.rip, 0x1010U);
  EXPECT_EQ(target_.rsp, 0x2000U);
  auto registers = adapter->read_registers();
  ASSERT_TRUE(registers);
  EXPECT_EQ(registers.value()[0].value, 0x1111U);
  EXPECT_EQ(registers.value()[4].value, 0x303U);
}

TEST_F(GdbRemoteTest, GRefusesUnsafeAssignmentsWithoutSendingG) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  const auto g_count = [this] {
    const auto packets = server_.packets();
    return std::count_if(packets.begin(), packets.end(),
                         [](const std::string& packet) { return packet.rfind("G", 0) == 0; });
  };

  const std::vector<donkey::debug::RegisterValue> empty;
  auto refused_empty = adapter->write_registers(empty);
  ASSERT_FALSE(refused_empty);
  EXPECT_EQ(refused_empty.diagnostic().code, "debug.no_register_values");

  const std::vector<donkey::debug::RegisterValue> unknown{{"nosuchreg", 1, 8}};
  auto refused_unknown = adapter->write_registers(unknown);
  ASSERT_FALSE(refused_unknown);
  EXPECT_EQ(refused_unknown.diagnostic().code, "debug.no_register");

  const std::vector<donkey::debug::RegisterValue> duplicate{{"rax", 1, 8}, {"rax", 2, 8}};
  auto refused_duplicate = adapter->write_registers(duplicate);
  ASSERT_FALSE(refused_duplicate);
  EXPECT_EQ(refused_duplicate.diagnostic().code, "debug.duplicate_register");

  const std::vector<donkey::debug::RegisterValue> wide{{"xmm0", 1, 8}};
  auto refused_wide = adapter->write_registers(wide);
  ASSERT_FALSE(refused_wide);
  EXPECT_EQ(refused_wide.diagnostic().code, "debug.register_too_wide");

  const std::vector<donkey::debug::RegisterValue> overflow{{"eflags", 0x100000000ULL, 8}};
  auto refused_overflow = adapter->write_registers(overflow);
  ASSERT_FALSE(refused_overflow);
  EXPECT_EQ(refused_overflow.diagnostic().code, "debug.register_value_overflow");

  EXPECT_EQ(g_count(), 0);
  auto rax = adapter->read_register("rax");
  ASSERT_TRUE(rax);
  EXPECT_EQ(rax.value().value, 0x42U);
}

TEST_F(GdbRemoteTest, GRefusesWhenTheCurrentReplyDoesNotMatchTheDescription) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  const auto g_count = [this] {
    const auto packets = server_.packets();
    return std::count_if(packets.begin(), packets.end(),
                         [](const std::string& packet) { return packet.rfind("G", 0) == 0; });
  };
  const std::vector<donkey::debug::RegisterValue> values{{"rax", 0x99, 8}};

  target_.next_g_reply = remote::hex_encode(target_.rax, 8);  // one register only
  auto short_reply = adapter->write_registers(values);
  ASSERT_FALSE(short_reply);
  EXPECT_EQ(short_reply.diagnostic().code, "debug.rsp_register_mismatch");

  target_.next_g_reply = target_.register_payload() + "00";  // one byte too many
  auto long_reply = adapter->write_registers(values);
  ASSERT_FALSE(long_reply);
  EXPECT_EQ(long_reply.diagnostic().code, "debug.rsp_register_mismatch");

  target_.next_g_reply = "E01";
  auto refused = adapter->write_registers(values);
  ASSERT_FALSE(refused);
  EXPECT_EQ(refused.diagnostic().code, "debug.rsp_remote_error");
  EXPECT_EQ(g_count(), 0);

  // An unavailable register that G would have to preserve cannot be invented,
  // but supplying its replacement makes the same reply usable.
  const std::string unavailable_rip = remote::hex_encode(target_.rax, 8) + std::string(16, 'x') +
                                      target_.register_payload().substr(32);
  target_.next_g_reply = unavailable_rip;
  auto preserved = adapter->write_registers(values);
  ASSERT_FALSE(preserved);
  EXPECT_EQ(preserved.diagnostic().code, "debug.rsp_register_unavailable");
  EXPECT_EQ(g_count(), 0);

  target_.next_g_reply = unavailable_rip;
  const std::vector<donkey::debug::RegisterValue> writes_rip{{"rip", 0x2000, 8}};
  ASSERT_TRUE(adapter->write_registers(writes_rip));
  EXPECT_EQ(g_count(), 1);
  EXPECT_EQ(target_.rip, 0x2000U);
}

TEST_F(GdbRemoteTest, AGErrorReplyIsADiagnostic) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  target_.next_G_reply = "E01";
  const std::vector<donkey::debug::RegisterValue> values{{"rax", 0x777, 8}};
  auto refused = adapter->write_registers(values);
  ASSERT_FALSE(refused);
  EXPECT_EQ(refused.diagnostic().code, "debug.rsp_remote_error");
  EXPECT_EQ(target_.rax, 0x42U);
  ASSERT_TRUE(adapter->write_registers(values));
  EXPECT_EQ(target_.rax, 0x777U);
}

TEST_F(GdbRemoteTest, ReadsMemoryInChunksThatFitThePacket) {
  target_.packet_size = 0x40;  // 64 bytes: a 16-byte read per request
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 40);
  ASSERT_TRUE(bytes);
  ASSERT_EQ(bytes.value().size(), 40U);
  for (std::size_t i = 0; i < bytes.value().size(); ++i) {
    EXPECT_EQ(std::to_integer<int>(bytes.value()[i]), static_cast<int>(i & 0xff));
  }
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "m1000,10"), packets.end());
  EXPECT_NE(std::find(packets.begin(), packets.end(), "m1010,10"), packets.end());
  EXPECT_NE(std::find(packets.begin(), packets.end(), "m1020,8"), packets.end());
}

TEST_F(GdbRemoteTest, WritesMemory) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  const std::vector<std::byte> data{std::byte{0xaa}, std::byte{0xbb}, std::byte{0xcc},
                                    std::byte{0xdd}};
  auto written = adapter->write_memory(FakeTarget::kMemoryBase + 4, data);
  ASSERT_TRUE(written);
  EXPECT_EQ(written.value(), 4U);
  EXPECT_EQ(std::to_integer<int>(target_.memory[4]), 0xaa);
  EXPECT_EQ(std::to_integer<int>(target_.memory[7]), 0xdd);
  auto read_back = adapter->read_memory(FakeTarget::kMemoryBase + 4, 4);
  ASSERT_TRUE(read_back);
  EXPECT_EQ(std::to_integer<int>(read_back.value()[0]), 0xaa);
}

TEST_F(GdbRemoteTest, BreakpointsAreInsertedAndRemoved) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto first = adapter->set_breakpoint(0x1010);
  ASSERT_TRUE(first);
  EXPECT_EQ(first.value().id, 1U);
  auto again = adapter->set_breakpoint(0x1010);
  ASSERT_TRUE(again);
  EXPECT_EQ(again.value().id, 1U);
  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z0,1010,1"), 1);
  ASSERT_TRUE(adapter->remove_breakpoint(1));
  const auto after_remove = server_.packets();
  EXPECT_EQ(std::count(after_remove.begin(), after_remove.end(), "z0,1010,1"), 1);
  EXPECT_FALSE(adapter->remove_breakpoint(1));
}

TEST_F(GdbRemoteTest, ContinueRunsToTheNextStop) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  EXPECT_EQ(adapter->state(), SessionState::Running);
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
}

TEST_F(GdbRemoteTest, StepReportsASingleStep) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->step_into());
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "vCont;s:1"), packets.end());
  auto event = adapter->poll_events();
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::SingleStep);
}

TEST_F(GdbRemoteTest, LegacyContinueAndStepWhenVContIsMissing) {
  target_.support_vcont = false;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
  ASSERT_TRUE(adapter->step_into());
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "c"), packets.end());
  EXPECT_NE(std::find(packets.begin(), packets.end(), "s"), packets.end());
}

TEST_F(GdbRemoteTest, ConsoleOutputBeforeAStopIsSkipped) {
  target_.console_before_stop = true;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
}

TEST_F(GdbRemoteTest, AnOutputFloodCannotKeepReceiveStopAlive) {
  target_.flood_output_on_continue = true;
  auto adapter = connect_adapter(200);
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  const auto started = std::chrono::steady_clock::now();
  auto event = adapter->wait_for_event(300);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started)
                           .count();
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::None);
  EXPECT_LT(elapsed, 3000);
  EXPECT_EQ(adapter->state(), SessionState::Running);
  // terminate closes the socket its ack wait times out on; destroying the
  // adapter afterwards also unblocks the mock server's flood loop.
  EXPECT_TRUE(adapter->terminate());
}

TEST_F(GdbRemoteTest, TerminateKillsTheTarget) {
  target_.offer_no_ack = false;  // the kill packet's ack proves the server read it
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->terminate());
  EXPECT_EQ(adapter->state(), SessionState::Exited);
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), "k"), packets.end());
}

TEST_F(GdbRemoteTest, PauseInterruptsARunningTarget) {
  target_.hold_continue = true;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  ASSERT_TRUE(adapter->pause());
  auto event = adapter->poll_events();
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::UserPause);
  const auto packets = server_.packets();
  EXPECT_NE(std::find(packets.begin(), packets.end(), std::string("\x03", 1)), packets.end());
}

TEST_F(GdbRemoteTest, ExitReplyEndsTheSession) {
  target_.exit_on_continue = true;
  target_.exit_code = 7;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::Exited);
  EXPECT_EQ(event.value().exit_code, 7);
  EXPECT_EQ(adapter->state(), SessionState::Exited);
}

TEST_F(GdbRemoteTest, WatchpointStopIsReported) {
  target_.watch_on_continue = true;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event);
  EXPECT_EQ(event.value().reason, StopReason::Watchpoint);
  EXPECT_EQ(event.value().address, 0x1000U);
  EXPECT_NE(event.value().description.find("write watchpoint"), std::string::npos);
}

TEST_F(GdbRemoteTest, WatchpointStopKindsReportReadAndAccess) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  target_.watch_on_continue = true;

  target_.watch_stop_payload = "T05rwatch:1008;thread:1;";
  ASSERT_TRUE(adapter->resume());
  auto read_event = adapter->wait_for_event(1000);
  ASSERT_TRUE(read_event);
  EXPECT_EQ(read_event.value().reason, StopReason::Watchpoint);
  EXPECT_EQ(read_event.value().address, 0x1008U);
  EXPECT_NE(read_event.value().description.find("read watchpoint"), std::string::npos);

  target_.watch_stop_payload = "T05awatch:1010;thread:1;";
  ASSERT_TRUE(adapter->resume());
  auto access_event = adapter->wait_for_event(1000);
  ASSERT_TRUE(access_event);
  EXPECT_EQ(access_event.value().reason, StopReason::Watchpoint);
  EXPECT_EQ(access_event.value().address, 0x1010U);
  EXPECT_NE(access_event.value().description.find("access watchpoint"), std::string::npos);
}

TEST_F(GdbRemoteTest, WatchpointsInsertAndRemoveAllKinds) {
  using donkey::debug::WatchKind;
  GdbRemoteAdapter disconnected;
  EXPECT_FALSE(disconnected.capabilities().can_hardware_watchpoints);

  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  EXPECT_FALSE(adapter->capabilities().can_hardware_watchpoints);

  auto w = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_TRUE(w) << w.diagnostic().message;
  EXPECT_EQ(w.value().id, 1U);
  EXPECT_EQ(w.value().address, 0x1000U);
  EXPECT_EQ(w.value().length, 4U);
  EXPECT_EQ(w.value().kind, WatchKind::Write);
  EXPECT_TRUE(adapter->capabilities().can_hardware_watchpoints);

  auto r = adapter->set_watchpoint(0x1008, 2, WatchKind::Read);
  ASSERT_TRUE(r) << r.diagnostic().message;
  EXPECT_EQ(r.value().id, 2U);
  EXPECT_EQ(r.value().kind, WatchKind::Read);

  auto rw = adapter->set_watchpoint(0x1010, 8, WatchKind::ReadWrite);
  ASSERT_TRUE(rw) << rw.diagnostic().message;
  EXPECT_EQ(rw.value().id, 3U);
  EXPECT_EQ(rw.value().kind, WatchKind::ReadWrite);

  auto top = adapter->set_watchpoint(0xfffffffffffffff8ULL, 8, WatchKind::Write);
  ASSERT_TRUE(top) << top.diagnostic().message;

  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z2,1000,4"), 1);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z3,1008,2"), 1);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z4,1010,8"), 1);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z2,fffffffffffffff8,8"), 1);

  ASSERT_TRUE(adapter->remove_watchpoint(w.value().id));
  ASSERT_TRUE(adapter->remove_watchpoint(r.value().id));
  ASSERT_TRUE(adapter->remove_watchpoint(rw.value().id));
  ASSERT_TRUE(adapter->remove_watchpoint(top.value().id));

  const auto after = server_.packets();
  EXPECT_EQ(std::count(after.begin(), after.end(), "z2,1000,4"), 1);
  EXPECT_EQ(std::count(after.begin(), after.end(), "z3,1008,2"), 1);
  EXPECT_EQ(std::count(after.begin(), after.end(), "z4,1010,8"), 1);
  EXPECT_EQ(std::count(after.begin(), after.end(), "z2,fffffffffffffff8,8"), 1);
  EXPECT_TRUE(target_.watchpoints.empty());

  auto missing = adapter->remove_watchpoint(w.value().id);
  ASSERT_FALSE(missing);
  EXPECT_EQ(missing.diagnostic().code, "debug.no_watchpoint");
}

TEST_F(GdbRemoteTest, WatchpointsValidateOperandsDuplicatesAndState) {
  using donkey::debug::WatchKind;
  GdbRemoteAdapter disconnected;
  auto off = disconnected.set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_FALSE(off);
  EXPECT_EQ(off.diagnostic().code, "debug.rsp_not_connected");

  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);

  auto bad_kind = adapter->set_watchpoint(0x1000, 4, static_cast<WatchKind>(7));
  ASSERT_FALSE(bad_kind);
  EXPECT_EQ(bad_kind.diagnostic().code, "debug.watch_kind");

  for (std::uint8_t bad_len : {std::uint8_t{0}, std::uint8_t{3}, std::uint8_t{16}}) {
    auto bad = adapter->set_watchpoint(0x1000, bad_len, WatchKind::Write);
    ASSERT_FALSE(bad);
    EXPECT_EQ(bad.diagnostic().code, "debug.watch_length");
  }

  auto overflow = adapter->set_watchpoint(0xfffffffffffffff9ULL, 8, WatchKind::Write);
  ASSERT_FALSE(overflow);
  EXPECT_EQ(overflow.diagnostic().code, "debug.bad_address");

  auto first = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_TRUE(first);
  auto dup = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_FALSE(dup);
  EXPECT_EQ(dup.diagnostic().code, "debug.duplicate_watchpoint");
  auto same_addr_read = adapter->set_watchpoint(0x1000, 4, WatchKind::Read);
  ASSERT_TRUE(same_addr_read);

  auto missing = adapter->remove_watchpoint(999);
  ASSERT_FALSE(missing);
  EXPECT_EQ(missing.diagnostic().code, "debug.no_watchpoint");

  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z2,1000,4"), 1);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z3,1000,4"), 1);

  target_.hold_continue = true;
  ASSERT_TRUE(adapter->resume());
  auto running_set = adapter->set_watchpoint(0x1020, 4, WatchKind::Write);
  ASSERT_FALSE(running_set);
  EXPECT_EQ(running_set.diagnostic().code, "debug.not_stopped");
  auto running_rm = adapter->remove_watchpoint(first.value().id);
  ASSERT_FALSE(running_rm);
  EXPECT_EQ(running_rm.diagnostic().code, "debug.not_stopped");
  ASSERT_TRUE(adapter->terminate());
}

TEST_F(GdbRemoteTest, WatchpointsHandleUnsupportedErrorAndUnexpectedReplies) {
  using donkey::debug::WatchKind;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);

  target_.next_Z_reply = "";
  auto unsupported = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_FALSE(unsupported);
  EXPECT_EQ(unsupported.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_EQ(unsupported.diagnostic().code, "debug.watchpoints_unsupported");
  EXPECT_FALSE(adapter->capabilities().can_hardware_watchpoints);

  target_.next_Z_reply = "E01";
  auto remote_error = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_FALSE(remote_error);
  EXPECT_EQ(remote_error.diagnostic().status, donkey::Status::InternalError);
  EXPECT_EQ(remote_error.diagnostic().code, "debug.rsp_remote_error");

  target_.next_Z_reply = "BAD";
  auto unexpected = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_FALSE(unexpected);
  EXPECT_EQ(unexpected.diagnostic().code, "debug.rsp_unexpected_reply");
  EXPECT_TRUE(target_.watchpoints.empty());

  auto ok = adapter->set_watchpoint(0x1000, 4, WatchKind::Write);
  ASSERT_TRUE(ok);
  EXPECT_TRUE(adapter->capabilities().can_hardware_watchpoints);

  // Refusing Z3 with "" does not revoke Z2's observed support.
  target_.next_Z_reply = "";
  auto read_unsupported = adapter->set_watchpoint(0x1008, 4, WatchKind::Read);
  ASSERT_FALSE(read_unsupported);
  EXPECT_EQ(read_unsupported.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_TRUE(adapter->capabilities().can_hardware_watchpoints);

  target_.next_z_reply = "E02";
  auto rm_err = adapter->remove_watchpoint(ok.value().id);
  ASSERT_FALSE(rm_err);
  EXPECT_EQ(rm_err.diagnostic().code, "debug.rsp_remote_error");

  target_.next_z_reply = "";
  auto rm_empty = adapter->remove_watchpoint(ok.value().id);
  ASSERT_FALSE(rm_empty);
  EXPECT_EQ(rm_empty.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_EQ(rm_empty.diagnostic().code, "debug.watchpoints_unsupported");
  EXPECT_FALSE(adapter->capabilities().can_hardware_watchpoints);

  target_.next_z_reply = "NOPE";
  auto rm_bad = adapter->remove_watchpoint(ok.value().id);
  ASSERT_FALSE(rm_bad);
  EXPECT_EQ(rm_bad.diagnostic().code, "debug.rsp_unexpected_reply");

  // Entry stayed tracked across failed removals and clears once OK arrives.
  ASSERT_TRUE(adapter->remove_watchpoint(ok.value().id));
}

TEST_F(GdbRemoteTest, WatchpointsAreDisarmedOnDetach) {
  using donkey::debug::WatchKind;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->set_watchpoint(0x1000, 4, WatchKind::Write));
  ASSERT_TRUE(adapter->set_watchpoint(0x1010, 8, WatchKind::ReadWrite));
  ASSERT_TRUE(adapter->detach());
  EXPECT_FALSE(adapter->capabilities().can_hardware_watchpoints);
  EXPECT_TRUE(target_.watchpoints.empty());
  const auto packets = server_.packets();
  const auto z2 = std::find(packets.begin(), packets.end(), "z2,1000,4");
  const auto z4 = std::find(packets.begin(), packets.end(), "z4,1010,8");
  const auto d = std::find(packets.begin(), packets.end(), "D");
  ASSERT_NE(z2, packets.end());
  ASSERT_NE(z4, packets.end());
  ASSERT_NE(d, packets.end());
  EXPECT_LT(z2, d);
  EXPECT_LT(z4, d);
}

TEST_F(GdbRemoteTest, WatchpointsAreDisarmedOnTerminate) {
  using donkey::debug::WatchKind;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->set_watchpoint(0x1008, 2, WatchKind::Read));
  ASSERT_TRUE(adapter->terminate());
  EXPECT_FALSE(adapter->capabilities().can_hardware_watchpoints);
  EXPECT_TRUE(target_.watchpoints.empty());
  std::vector<std::string> packets;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
  do {
    packets = server_.packets();
    if (std::find(packets.begin(), packets.end(), "k") != packets.end()) {
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  } while (std::chrono::steady_clock::now() < deadline);
  const auto z3 = std::find(packets.begin(), packets.end(), "z3,1008,2");
  const auto k = std::find(packets.begin(), packets.end(), "k");
  ASSERT_NE(z3, packets.end());
  ASSERT_NE(k, packets.end());
  EXPECT_LT(z3, k);
}

TEST_F(GdbRemoteTest, ThreadsAreListedWithTheirNames) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto threads = adapter->threads();
  ASSERT_TRUE(threads);
  ASSERT_EQ(threads.value().size(), 2U);
  EXPECT_EQ(threads.value()[0].id, 1U);
  EXPECT_TRUE(threads.value()[0].is_current);
  EXPECT_EQ(threads.value()[1].id, 2U);
  EXPECT_FALSE(threads.value()[1].is_current);
  EXPECT_EQ(threads.value()[1].name, "worker");
}

TEST_F(GdbRemoteTest, ModulesComeFromTheLibraryList) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto modules = adapter->modules();
  ASSERT_TRUE(modules);
  ASSERT_EQ(modules.value().size(), 1U);
  EXPECT_EQ(modules.value()[0].name, "libc.so.6");
  EXPECT_EQ(modules.value()[0].path, "/lib/libc.so.6");
  EXPECT_EQ(modules.value()[0].base_address, 0x7f0000000000U);
}

TEST_F(GdbRemoteTest, AnErrorReplyIsADiagnostic) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(0xdead, 4);
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.diagnostic().code, "debug.rsp_remote_error");
}

TEST_F(GdbRemoteTest, AMalformedMemoryReplyIsRejected) {
  target_.next_memory_fault = FakeTarget::MemoryFault::Malformed;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 4);
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.diagnostic().code, "debug.rsp_bad_hex");
}

TEST_F(GdbRemoteTest, ATruncatedPacketIsRejected) {
  target_.next_memory_fault = FakeTarget::MemoryFault::Truncated;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 4);
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.diagnostic().code, "debug.rsp_truncated");
}

TEST_F(GdbRemoteTest, ABadChecksumIsNakedAndTheFrameRetried) {
  target_.offer_no_ack = false;  // NAKs only mean something in ack mode
  target_.next_memory_fault = FakeTarget::MemoryFault::BadChecksum;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 4);
  ASSERT_TRUE(bytes);
  EXPECT_EQ(bytes.value().size(), 4U);
  const auto control = server_.control_bytes();
  EXPECT_NE(std::find(control.begin(), control.end(), '-'), control.end());
}

TEST_F(GdbRemoteTest, AServerNakRetransmitsTheRequest) {
  target_.offer_no_ack = false;  // NAKs only mean something in ack mode
  target_.next_memory_fault = FakeTarget::MemoryFault::Nak;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 4);
  ASSERT_TRUE(bytes);
  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "m1000,4"), 2);
}

TEST_F(GdbRemoteTest, ATimeoutIsReported) {
  target_.next_memory_fault = FakeTarget::MemoryFault::Timeout;
  auto adapter = connect_adapter(100);
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 4);
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.diagnostic().code, "debug.rsp_timeout");
}

TEST_F(GdbRemoteTest, AnOversizedPacketIsRejected) {
  target_.next_memory_fault = FakeTarget::MemoryFault::Oversized;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bytes = adapter->read_memory(FakeTarget::kMemoryBase, 4);
  ASSERT_FALSE(bytes);
  EXPECT_EQ(bytes.diagnostic().code, "debug.rsp_bad_packet");
  EXPECT_NE(bytes.diagnostic().message.find("larger"), std::string::npos);
}

TEST_F(GdbRemoteTest, OperationsNeedAStoppedTarget) {
  target_.hold_continue = true;
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->resume());
  EXPECT_FALSE(adapter->read_registers());
  EXPECT_FALSE(adapter->read_memory(FakeTarget::kMemoryBase, 4));
}

TEST_F(GdbRemoteTest, AttachRejectsInvalidPorts) {
  GdbRemoteAdapter adapter;
  EXPECT_FALSE(adapter.attach(0));
  EXPECT_FALSE(adapter.attach(0x10000));
}

TEST_F(GdbRemoteTest, DetachClosesTheConnection) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->detach());
  EXPECT_EQ(adapter->state(), SessionState::Detached);
  EXPECT_FALSE(adapter->read_registers());
}

TEST_F(GdbRemoteTest, LaunchIsRefused) {
  GdbRemoteAdapter adapter;
  EXPECT_FALSE(adapter.launch(donkey::debug::LaunchConfig{}));
}

TEST_F(GdbRemoteTest, StepOutIsUnsupported) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  EXPECT_FALSE(adapter->step_out());
}

TEST_F(GdbRemoteTest, ConditionalBreakpointSkipsFalseHitsAndStopsWhenTrue) {
  std::atomic<int> continue_count{0};
  target_.interceptor = [&](const std::string& packet) -> std::optional<MockReply> {
    if (packet == "c" || packet == "vCont;c") {
      const int hit = continue_count.fetch_add(1) + 1;
      target_.rax = hit == 1 ? 1U : 2U;
      target_.rip = 0x1010U;
      MockReply r;
      r.payload = "T05thread:1;";
      return r;
    }
    return std::nullopt;
  };

  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bp = adapter->set_conditional_breakpoint(0x1010, "rax == 2");
  ASSERT_TRUE(bp) << bp.diagnostic().message;
  EXPECT_EQ(bp.value().condition, "rax == 2");
  EXPECT_EQ(bp.value().address, 0x1010U);

  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event) << event.diagnostic().message;
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
  EXPECT_EQ(event.value().address, 0x1010U);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  EXPECT_EQ(continue_count.load(), 2);

  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "z0,1010,1"), 1);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "vCont;s:1"), 1);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z0,1010,1"), 2);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "vCont;c"), 2);

  ASSERT_TRUE(adapter->remove_breakpoint(bp.value().id));
  target_.interceptor = nullptr;
}

// The stop reply's register field is in target byte order: the condition is
// looked up by the program counter the register read gives, not by that field.
TEST_F(GdbRemoteTest, ConditionalBreakpointIgnoresByteOrderOfTheExpeditedPc) {
  std::atomic<int> continue_count{0};
  target_.interceptor = [&](const std::string& packet) -> std::optional<MockReply> {
    if (packet == "c" || packet == "vCont;c") {
      target_.rax = continue_count.fetch_add(1) == 0 ? 1U : 2U;
      MockReply r;
      r.payload = "T05thread:1;10:1010000000000000;";
      return r;
    }
    return std::nullopt;
  };
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->set_conditional_breakpoint(0x1010, "rax == 2"));
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event) << event.diagnostic().message;
  EXPECT_EQ(event.value().address, 0x1010U);
  EXPECT_EQ(continue_count.load(), 2);
  target_.interceptor = nullptr;
}

TEST_F(GdbRemoteTest, ATimedOutSilentStepStillReArmsTheBreakpoint) {
  target_.interceptor = [&](const std::string& packet) -> std::optional<MockReply> {
    MockReply r;
    if (packet == "c" || packet == "vCont;c") {
      target_.rax = 1U;
      r.payload = "T05thread:1;";
      return r;
    }
    if (packet.rfind("vCont;s", 0) == 0) {
      r.send = false;
      return r;
    }
    if (packet == std::string("\x03", 1)) {
      r.payload = "T02thread:1;";
      return r;
    }
    return std::nullopt;
  };
  auto adapter = connect_adapter(2000);
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->set_conditional_breakpoint(0x1010, "rax == 2"));
  ASSERT_TRUE(adapter->resume());
  const auto start = std::chrono::steady_clock::now();
  auto waited = adapter->wait_for_event(150);
  const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::steady_clock::now() - start)
                              .count();
  ASSERT_TRUE(waited) << waited.diagnostic().message;
  EXPECT_EQ(waited.value().reason, StopReason::None);
  EXPECT_LT(elapsed_ms, 1000);
  EXPECT_EQ(adapter->state(), SessionState::Running);
  ASSERT_TRUE(adapter->pause());
  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z0,1010,1"), 2);
  target_.interceptor = nullptr;
}

TEST_F(GdbRemoteTest, StepOverSkipsAFalseConditionalBreakpointInTheCallee) {
  // call +0x2b at 0x1010: the callee is 0x1040, the return address 0x1015.
  const std::uint8_t call[] = {0xe8, 0x2b, 0x00, 0x00, 0x00};
  for (std::size_t i = 0; i < sizeof(call); ++i) {
    target_.memory[0x10 + i] = static_cast<std::byte>(call[i]);
  }
  std::atomic<int> continue_count{0};
  target_.interceptor = [&](const std::string& packet) -> std::optional<MockReply> {
    if (packet == "c" || packet == "vCont;c") {
      target_.rip = continue_count.fetch_add(1) == 0 ? 0x1040U : 0x1015U;
      target_.rax = 1U;
      MockReply r;
      r.payload = "T05thread:1;";
      return r;
    }
    return std::nullopt;
  };
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->set_conditional_breakpoint(0x1040, "rax == 2"));
  auto stepped = adapter->step_over();
  ASSERT_TRUE(stepped) << stepped.diagnostic().message;
  EXPECT_EQ(continue_count.load(), 2);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "Z0,1040,1"), 2);
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "z0,1015,1"), 1);
  target_.interceptor = nullptr;
}

TEST_F(GdbRemoteTest, MarkedBreakpointDuringHiddenStepIsReportedWithoutContinuing) {
  std::atomic<int> continue_count{0};
  target_.interceptor = [&](const std::string& packet) -> std::optional<MockReply> {
    MockReply r;
    if (packet == "c" || packet == "vCont;c") {
      continue_count.fetch_add(1);
      target_.rax = 1U;
      r.payload = "T05thread:1;";
      return r;
    }
    if (packet.rfind("vCont;s", 0) == 0 || packet == "s") {
      r.payload = "T05thread:1;swbreak:;";
      return r;
    }
    return std::nullopt;
  };
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  ASSERT_TRUE(adapter->set_conditional_breakpoint(0x1010, "rax == 2"));
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event) << event.diagnostic().message;
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
  EXPECT_EQ(continue_count.load(), 1);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  target_.interceptor = nullptr;
}

TEST_F(GdbRemoteTest, ConditionalBreakpointEvaluatesMemoryCondition) {
  std::atomic<int> continue_count{0};
  auto write_word = [&](std::uint64_t value) {
    for (std::size_t i = 0; i < 8; ++i) {
      target_.memory[0x20 + i] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
    }
  };
  target_.interceptor = [&](const std::string& packet) -> std::optional<MockReply> {
    if (packet == "c" || packet == "vCont;c") {
      const int hit = continue_count.fetch_add(1) + 1;
      write_word(hit == 1 ? 5U : 42U);
      target_.rip = 0x1010U;
      MockReply r;
      r.payload = "T05thread:1;";
      return r;
    }
    return std::nullopt;
  };

  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  auto bp = adapter->set_conditional_breakpoint(0x1010, "*0x1020 == 42");
  ASSERT_TRUE(bp) << bp.diagnostic().message;
  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event) << event.diagnostic().message;
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
  EXPECT_EQ(event.value().address, 0x1010U);
  EXPECT_EQ(continue_count.load(), 2);
  const auto packets = server_.packets();
  EXPECT_EQ(std::count(packets.begin(), packets.end(), "m1020,8"), 2);
  target_.interceptor = nullptr;
}

TEST_F(GdbRemoteTest,
       ConditionalBreakpointRefusesBadConditionUnknownRegisterAndExistingBreakpoint) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);

  auto bad_cond = adapter->set_conditional_breakpoint(0x1010, "not a condition");
  ASSERT_FALSE(bad_cond);
  EXPECT_EQ(bad_cond.diagnostic().status, donkey::Status::InvalidInput);

  auto unknown_reg = adapter->set_conditional_breakpoint(0x1010, "nosuchreg == 1");
  ASSERT_FALSE(unknown_reg);
  EXPECT_EQ(unknown_reg.diagnostic().code, "debug.condition_register");

  auto wide_reg = adapter->set_conditional_breakpoint(0x1010, "xmm0 == 1");
  ASSERT_FALSE(wide_reg);
  EXPECT_EQ(wide_reg.diagnostic().code, "debug.condition_register");

  auto existing = adapter->set_breakpoint(0x1010);
  ASSERT_TRUE(existing);
  auto duplicate = adapter->set_conditional_breakpoint(0x1010, "rax == 1");
  ASSERT_FALSE(duplicate);
  EXPECT_EQ(duplicate.diagnostic().code, "debug.breakpoint_exists");
}

TEST_F(GdbRemoteTest, ConditionalBreakpointStopsWithDiagnosticWhenEvaluationFails) {
  auto adapter = connect_adapter();
  ASSERT_NE(adapter, nullptr);
  // 0xdead is outside FakeTarget's memory map, so read_memory returns E01.
  auto bp = adapter->set_conditional_breakpoint(0x1010, "*0xdead == 1");
  ASSERT_TRUE(bp) << bp.diagnostic().message;

  ASSERT_TRUE(adapter->resume());
  auto event = adapter->wait_for_event(1000);
  ASSERT_TRUE(event) << event.diagnostic().message;
  EXPECT_EQ(event.value().reason, StopReason::Breakpoint);
  EXPECT_EQ(event.value().address, 0x1010U);
  EXPECT_EQ(adapter->state(), SessionState::Stopped);
  EXPECT_NE(event.value().description.find("its condition could not be evaluated"),
            std::string::npos);
}

// --- the real gdbserver, when the host has one -------------------------------------

TEST(GdbRemote, RealGdbserverSession) {
  const std::string gdbserver = find_in_path("gdbserver");
  if (gdbserver.empty()) {
    GTEST_SKIP() << "gdbserver is not installed on this host";
  }
  const std::string debuggee = DONKEY_TEST_DEBUGGEE_PATH;
  ASSERT_FALSE(debuggee.empty());
  const std::uint16_t port = find_free_port();
  auto child = ChildProcess::spawn("\"" + gdbserver + "\" :" + std::to_string(port) + " \"" +
                                   debuggee + "\" spin");
  ASSERT_NE(child, nullptr);

  GdbRemoteAdapter adapter(GdbRemoteEndpoint{"localhost", port, 500});
  bool connected = false;
  for (int attempt = 0; attempt < 20 && !connected && child->running(); ++attempt) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    auto result = adapter.connect(GdbRemoteEndpoint{"localhost", port, 500});
    connected = result && result.value();
  }
  if (!connected) {
    GTEST_SKIP() << "gdbserver did not accept a connection";
  }
  EXPECT_EQ(adapter.state(), SessionState::Stopped);
  auto registers = adapter.read_registers();
  EXPECT_TRUE(registers) << (registers ? "" : registers.diagnostic().message);
  if (registers) {
    EXPECT_FALSE(registers.value().empty());
    std::uint64_t pc = 0;
    for (const auto& reg : registers.value()) {
      if (reg.name == "rip" || reg.name == "pc") {
        pc = reg.value;
      }
    }
    if (pc != 0) {
      auto bytes = adapter.read_memory(pc, 4);
      EXPECT_TRUE(bytes) << (bytes ? "" : bytes.diagnostic().message);
    }
  }
  (void)adapter.terminate();
}

}  // namespace
