#pragma once

// GDB Remote Serial Protocol (RSP): packet framing, incremental decoding and
// reply parsing. Everything here treats the server's bytes as untrusted input:
// every field is bounded and checked.
//
// This header is internal to src/debug, but the unit tests drive it directly
// and the fuzz target feeds it arbitrary bytes.

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"

namespace donkey::debug::remote {

/// Largest packet payload accepted or produced unless the server negotiates a
/// smaller PacketSize.
inline constexpr std::size_t kDefaultMaxPacket = 64 * 1024;
inline constexpr int kDefaultTimeoutMs = 5000;

// --- framing -----------------------------------------------------------------

/// The wire form of one packet: `$`, the payload with `#`, `$`, `}` and `*`
/// escaped, `#`, and two hexadecimal checksum digits. The checksum covers the
/// transmitted (escaped) payload.
[[nodiscard]] std::string encode_packet(std::string_view payload);

/// Expand the run-length encoding of a raw payload (`a* ` is four `a`s), bounded
/// by `limit` output bytes.
[[nodiscard]] Result<std::string> expand_run_length(std::string_view raw, std::size_t limit);

/// Undo the binary escaping of a payload (`}` followed by a byte XORed with
/// 0x20), bounded by `limit` output bytes.
[[nodiscard]] Result<std::string> unescape_payload(std::string_view raw, std::size_t limit);

/// Lower-case hexadecimal, two digits per byte.
[[nodiscard]] std::string hex_encode(std::span<const std::byte> bytes);
[[nodiscard]] std::string hex_encode(std::string_view bytes);
/// `value` as `bytes` bytes in the given byte order (0 bytes: no leading zeros,
/// at least one digit). `little_endian` selects the byte order for `bytes > 1`.
[[nodiscard]] std::string hex_encode(std::uint64_t value, std::size_t bytes = 0,
                                     bool little_endian = true);
/// Decode an even-length hexadecimal string; an odd length or a non-hex digit
/// is an error.
[[nodiscard]] Result<std::vector<std::byte>> hex_decode(std::string_view text);
/// Parse a hexadecimal number; empty or non-hex text, or overflow, is nullopt.
[[nodiscard]] std::optional<std::uint64_t> parse_hex_u64(std::string_view text);

enum class EventKind : std::uint8_t { None, Ack, Nak, Packet, Error };

struct DecodeEvent {
  EventKind kind = EventKind::None;
  std::string payload;  ///< Packet: the payload after run-length expansion and unescaping
  std::string error;    ///< Error: what was wrong with the frame
};

/// Incremental decoder for the byte stream a GDB server sends. It accepts one
/// byte at a time so that a partial packet can wait in a socket buffer across
/// polls; the caller never blocks inside it.
class PacketDecoder {
 public:
  explicit PacketDecoder(std::size_t max_payload = kDefaultMaxPacket);

  /// Consume one byte. At most one event is produced per byte.
  DecodeEvent feed(std::byte byte);
  /// Drop a partial packet (after an error or a reconnect).
  void reset();
  /// True while a `$` was seen and its packet is not complete.
  [[nodiscard]] bool in_packet() const noexcept { return state_ != State::Idle; }

 private:
  enum class State : std::uint8_t { Idle, Payload, ChecksumHigh, ChecksumLow };
  DecodeEvent finish_packet();

  State state_ = State::Idle;
  std::size_t max_payload_;
  std::string raw_;
  unsigned checksum_ = 0;
  unsigned received_checksum_ = 0;
  unsigned checksum_digit_ = 0;
};

// --- transport ---------------------------------------------------------------

/// A byte stream to a GDB server. Implementations own the socket or pipe.
class Transport {
 public:
  virtual ~Transport() = default;
  Transport(const Transport&) = delete;
  Transport& operator=(const Transport&) = delete;

  /// Read up to `buffer.size()` bytes. `timeout_ms` 0 returns at once with 0
  /// bytes when nothing is available; a positive value waits at most that
  /// long; a negative value blocks. A return of 0 means the peer closed.
  [[nodiscard]] virtual Result<std::size_t> read(std::span<std::byte> buffer, int timeout_ms) = 0;
  /// Write every byte or fail.
  [[nodiscard]] virtual Result<bool> write(std::span<const std::byte> data) = 0;
  virtual void close() noexcept = 0;

 protected:
  Transport() = default;
};

struct RspOptions {
  /// Total budget, in milliseconds, for one acknowledgement wait and for one
  /// reply read. Receiving bytes does not extend it: a peer that floods
  /// acknowledgements, output packets or bad frames is cut off when the total
  /// expires. A negative value blocks indefinitely (the caller asked for that).
  int timeout_ms = kDefaultTimeoutMs;
  std::size_t max_packet_size = kDefaultMaxPacket;
  /// How often a packet is retransmitted after the server answers `-`.
  int ack_retries = 3;
};

/// A total deadline spanning every transport read of one acknowledgement wait,
/// reply read or stop-reply wait. `timeout_ms` 0 still allows one non-blocking
/// transport read, so a zero-timeout poll can consume data that is already
/// waiting; after that read the deadline is expired.
struct ReadDeadline {
  bool bounded = false;
  std::chrono::steady_clock::time_point at{};
  bool transport_read_started = false;
};

[[nodiscard]] ReadDeadline make_read_deadline(int timeout_ms);
[[nodiscard]] bool read_deadline_expired(const ReadDeadline& deadline) noexcept;
/// Milliseconds left until the deadline (0 when none is left), or -1 when the
/// deadline is unbounded.
[[nodiscard]] int read_deadline_remaining_ms(const ReadDeadline& deadline) noexcept;

/// One RSP connection: sends packets, acknowledges the server's, retransmits
/// after a NAK, and hands complete payloads to the caller. It never adds or
/// strips packet content; parsing replies is the caller's job.
class Client {
 public:
  Client(std::unique_ptr<Transport> transport, RspOptions options = {});
  ~Client();
  Client(const Client&) = delete;
  Client& operator=(const Client&) = delete;

  /// Send one packet and return its reply payload.
  [[nodiscard]] Result<std::string> request(std::string_view payload);
  /// Send one packet without waiting for a reply (the acknowledgement is still
  /// consumed in ack mode).
  [[nodiscard]] Result<bool> send(std::string_view payload);
  /// Read one packet within a total `timeout_ms` deadline; nothing is an empty
  /// optional, not an error.
  [[nodiscard]] Result<std::optional<std::string>> poll_packet(int timeout_ms);
  /// Read packets until one is a stop reply, skipping console output (`O`) and
  /// notifications (`N`), within a total `timeout_ms` deadline shared by every
  /// packet read: output flooding cannot extend it.
  [[nodiscard]] Result<std::string> wait_stop(int timeout_ms);
  /// Send one packet and return the first reply that is a stop reply, skipping
  /// console output (`O`) and notifications (`N`).
  [[nodiscard]] Result<std::string> request_stop(std::string_view payload, int timeout_ms);
  /// Send an out-of-band interrupt (a raw 0x03) without any framing.
  [[nodiscard]] Result<bool> interrupt();

  void set_no_ack_mode(bool enabled) noexcept { no_ack_ = enabled; }
  [[nodiscard]] bool no_ack_mode() const noexcept { return no_ack_; }
  /// Lower the bound on a packet's wire payload; also bounds the decoder.
  void set_max_packet_size(std::size_t size);
  [[nodiscard]] std::size_t max_packet_size() const noexcept { return max_packet_size_; }
  void close() noexcept;

 private:
  [[nodiscard]] Result<bool> send_packet(std::string_view payload);
  [[nodiscard]] Result<std::string> read_packet(int timeout_ms);
  [[nodiscard]] Result<std::string> read_packet(ReadDeadline& deadline);
  [[nodiscard]] Result<DecodeEvent> next_event(ReadDeadline& deadline);
  [[nodiscard]] Result<bool> write_raw(std::string_view bytes);

  std::unique_ptr<Transport> transport_;
  RspOptions options_;
  PacketDecoder decoder_;
  std::vector<std::byte> inbound_;
  std::size_t inbound_offset_ = 0;
  std::size_t inbound_size_ = 0;
  std::vector<std::string> pending_;  ///< packets that arrived while waiting for an ack
  bool no_ack_ = false;
  std::size_t max_packet_size_ = kDefaultMaxPacket;
};

// --- qSupported --------------------------------------------------------------

/// The features a server named in its qSupported reply.
struct ServerFeatures {
  /// PacketSize in bytes, 0 when the server did not say.
  std::size_t packet_size = 0;
  bool no_ack_mode = false;
  bool vcont = false;
  bool xfer_features = false;
  bool xfer_libraries = false;
  /// Every advertised item: name -> its value, or "+"/"-".
  std::map<std::string, std::string> items;

  [[nodiscard]] bool has(std::string_view name) const;
  [[nodiscard]] std::string value(std::string_view name) const;
};

[[nodiscard]] ServerFeatures parse_qsupported(std::string_view reply);

// --- stop replies and threads ------------------------------------------------

struct StopReply {
  enum class Kind : std::uint8_t { Signal, Exited, ExitedWithSignal };
  Kind kind = Kind::Signal;
  int signal = 0;     ///< Signal kind: the target signal
  int exit_code = 0;  ///< Exited: the exit code
  std::uint64_t thread_id = 0;
  std::uint64_t address = 0;  ///< The reported address (watchpoint hit, or PC register)
  std::map<std::uint32_t, std::uint64_t> registers;
  /// `name:value` pairs other than registers: thread, core, watch, swbreak...
  std::vector<std::pair<std::string, std::string>> fields;

  [[nodiscard]] std::string field(std::string_view name) const;
};

/// Parse `S`, `T`, `W` or `X`. `E` and malformed replies are errors.
[[nodiscard]] Result<StopReply> parse_stop_reply(std::string_view payload);

/// Parse a `qfThreadInfo`/`qsThreadInfo` reply. `done` is set for `l`; the ids
/// of `m<id>,<id>...` are appended to `ids`.
[[nodiscard]] Result<bool> parse_thread_list(std::string_view reply,
                                             std::vector<std::uint64_t>& ids);

// --- target description -------------------------------------------------------

struct TargetRegister {
  std::uint32_t number = 0;
  std::string name;
  std::uint32_t bits = 0;

  [[nodiscard]] std::uint32_t size_bytes() const noexcept { return (bits + 7) / 8; }
};

struct TargetDescription {
  std::string architecture;
  std::vector<TargetRegister> registers;  ///< sorted by register number
  std::vector<std::string> includes;      ///< `xi:include` hrefs, in order of appearance
};

/// Parse the `qXfer:features:read` XML. Only what a debugger needs is read:
/// `<architecture>`, `<reg>` and `<xi:include>`. Bounded (registers, name
/// length, bit size); an unterminated tag is an error.
[[nodiscard]] Result<TargetDescription> parse_target_xml(std::string_view xml);

// --- libraries ----------------------------------------------------------------

struct RemoteLibrary {
  std::string name;
  std::uint64_t load_address = 0;
};

/// Parse the `qXfer:libraries:read` XML: `<library name="..." lm="0x..."/>`.
/// Bounded in entries and name length.
[[nodiscard]] Result<std::vector<RemoteLibrary>> parse_libraries_xml(std::string_view xml);

}  // namespace donkey::debug::remote
