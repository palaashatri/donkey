#include "gdb_remote_protocol.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>
#include <utility>

namespace donkey::debug::remote {

namespace {

int hex_digit(char c) noexcept {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

char hex_char(unsigned value) noexcept {
  return "0123456789abcdef"[value & 0x0fU];
}

Result<std::string> bad_payload(const std::string& message) {
  return make_error<std::string>(Status::InvalidInput, "debug.rsp_malformed", message);
}

/// The one timeout diagnostic. Transport timeouts use the same code and
/// message, so a total-deadline expiry is indistinguishable from a peer that
/// simply never answered (and `poll_packet` treats both as "nothing yet").
template <typename T>
Result<T> rsp_timeout_error() {
  return make_error<T>(Status::InternalError, "debug.rsp_timeout",
                       "the GDB server did not answer in time");
}

/// Packets the server may send before acknowledging ours that are kept for
/// the next read. Bounded so a flooding peer cannot grow this without limit
/// while an acknowledgement is outstanding.
constexpr std::size_t kMaxPendingPackets = 128;

/// Parse a hexadecimal string into `out`; false on an empty string, a non-hex
/// digit or overflow.
bool parse_hex(std::string_view text, std::uint64_t& out) noexcept {
  if (text.empty()) {
    return false;
  }
  std::uint64_t value = 0;
  for (char c : text) {
    const int digit = hex_digit(c);
    if (digit < 0) {
      return false;
    }
    if (value > (std::numeric_limits<std::uint64_t>::max() >> 4)) {
      return false;
    }
    value = (value << 4) | static_cast<std::uint64_t>(digit);
  }
  out = value;
  return true;
}

/// Parse a decimal string (XML attribute values such as `bitsize` and
/// `regnum` are decimal); false on an empty string, a non-digit or overflow.
bool parse_decimal(std::string_view text, std::uint64_t& out) noexcept {
  if (text.empty()) {
    return false;
  }
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    const auto digit = static_cast<std::uint64_t>(c - '0');
    if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / 10) {
      return false;
    }
    value = value * 10 + digit;
  }
  out = value;
  return true;
}

std::map<std::string, std::string> parse_attributes(std::string_view text) {
  std::map<std::string, std::string> attributes;
  std::size_t i = 0;
  const auto is_space = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
  while (i < text.size()) {
    while (i < text.size() && is_space(text[i])) {
      ++i;
    }
    const std::size_t name_start = i;
    while (i < text.size() && !is_space(text[i]) && text[i] != '=') {
      ++i;
    }
    if (name_start == i) {
      ++i;
      continue;
    }
    std::string name(text.substr(name_start, i - name_start));
    while (i < text.size() && is_space(text[i])) {
      ++i;
    }
    if (i >= text.size() || text[i] != '=') {
      attributes.emplace(std::move(name), std::string());
      continue;
    }
    ++i;
    while (i < text.size() && is_space(text[i])) {
      ++i;
    }
    std::string value;
    if (i < text.size() && (text[i] == '"' || text[i] == '\'')) {
      const char quote = text[i++];
      const std::size_t value_start = i;
      while (i < text.size() && text[i] != quote) {
        ++i;
      }
      value.assign(text.substr(value_start, i - value_start));
      if (i < text.size()) {
        ++i;
      }
    } else {
      const std::size_t value_start = i;
      while (i < text.size() && !is_space(text[i])) {
        ++i;
      }
      value.assign(text.substr(value_start, i - value_start));
    }
    attributes.emplace(std::move(name), std::move(value));
  }
  return attributes;
}

constexpr std::size_t kMaxRegisters = 4096;
constexpr std::size_t kMaxRegisterName = 64;
constexpr std::size_t kMaxRegisterBits = 8192;
constexpr std::size_t kMaxIncludes = 32;
constexpr std::size_t kMaxIncludeName = 256;
constexpr std::size_t kMaxLibraries = 4096;
constexpr std::size_t kMaxLibraryName = 512;
constexpr std::size_t kMaxThreads = 4096;

}  // namespace

std::string encode_packet(std::string_view payload) {
  std::string out;
  out.reserve(payload.size() + 4);
  out.push_back('$');
  unsigned sum = 0;
  for (char ch : payload) {
    auto byte = static_cast<unsigned char>(ch);
    if (ch == '#' || ch == '$' || ch == '}' || ch == '*') {
      out.push_back('}');
      sum += static_cast<unsigned char>('}');
      byte ^= 0x20U;
    }
    out.push_back(static_cast<char>(byte));
    sum += byte;
  }
  out.push_back('#');
  out.push_back(hex_char(sum >> 4));
  out.push_back(hex_char(sum));
  return out;
}

Result<std::string> expand_run_length(std::string_view raw, std::size_t limit) {
  std::string out;
  out.reserve(std::min(raw.size(), limit));
  for (std::size_t i = 0; i < raw.size(); ++i) {
    const char c = raw[i];
    if (c != '*') {
      if (out.size() >= limit) {
        return bad_payload("the run-length expanded packet is larger than the limit");
      }
      out.push_back(c);
      continue;
    }
    if (i + 1 >= raw.size()) {
      return bad_payload("the packet ends with a run-length marker");
    }
    const int count = static_cast<unsigned char>(raw[++i]) - 29;
    if (count < 0) {
      return bad_payload("a run-length count is not printable");
    }
    if (out.empty()) {
      return bad_payload("a run-length marker has no character to repeat");
    }
    if (out.size() + static_cast<std::size_t>(count) > limit) {
      return bad_payload("the run-length expanded packet is larger than the limit");
    }
    const char repeated = out.back();
    out.append(static_cast<std::size_t>(count), repeated);
  }
  return out;
}

Result<std::string> unescape_payload(std::string_view raw, std::size_t limit) {
  std::string out;
  out.reserve(std::min(raw.size(), limit));
  for (std::size_t i = 0; i < raw.size(); ++i) {
    char c = raw[i];
    if (c == '}') {
      if (i + 1 >= raw.size()) {
        return bad_payload("the packet ends with an escape character");
      }
      c = static_cast<char>(raw[++i] ^ 0x20);
    }
    if (out.size() >= limit) {
      return bad_payload("the unescaped packet is larger than the limit");
    }
    out.push_back(c);
  }
  return out;
}

std::string hex_encode(std::span<const std::byte> bytes) {
  std::string out;
  out.resize(bytes.size() * 2);
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    const unsigned value = std::to_integer<unsigned>(bytes[i]);
    out[2 * i] = hex_char(value >> 4);
    out[2 * i + 1] = hex_char(value);
  }
  return out;
}

std::string hex_encode(std::string_view bytes) {
  return hex_encode(
      std::span<const std::byte>(reinterpret_cast<const std::byte*>(bytes.data()), bytes.size()));
}

std::string hex_encode(std::uint64_t value, std::size_t bytes, bool little_endian) {
  if (bytes == 0) {
    std::string out;
    do {
      out.push_back(hex_char(static_cast<unsigned>(value)));
      value >>= 4;
    } while (value != 0);
    std::reverse(out.begin(), out.end());
    return out;
  }
  std::string out(bytes * 2, '0');
  for (std::size_t i = 0; i < bytes; ++i) {
    const std::size_t index = little_endian ? i : bytes - 1 - i;
    const unsigned byte = index < 8 ? static_cast<unsigned>((value >> (8 * index)) & 0xffU) : 0U;
    out[2 * i] = hex_char(byte >> 4);
    out[2 * i + 1] = hex_char(byte);
  }
  return out;
}

Result<std::vector<std::byte>> hex_decode(std::string_view text) {
  if (text.size() % 2 != 0) {
    return make_error<std::vector<std::byte>>(Status::InvalidInput, "debug.rsp_bad_hex",
                                              "a hexadecimal field has an odd length");
  }
  std::vector<std::byte> out;
  out.reserve(text.size() / 2);
  for (std::size_t i = 0; i < text.size(); i += 2) {
    const int high = hex_digit(text[i]);
    const int low = hex_digit(text[i + 1]);
    if (high < 0 || low < 0) {
      return make_error<std::vector<std::byte>>(Status::InvalidInput, "debug.rsp_bad_hex",
                                                "a hexadecimal field has a non-hex digit");
    }
    out.push_back(static_cast<std::byte>((high << 4) | low));
  }
  return out;
}

std::optional<std::uint64_t> parse_hex_u64(std::string_view text) {
  std::uint64_t value = 0;
  if (!parse_hex(text, value)) {
    return std::nullopt;
  }
  return value;
}

PacketDecoder::PacketDecoder(std::size_t max_payload) : max_payload_(max_payload) {}

void PacketDecoder::reset() {
  state_ = State::Idle;
  raw_.clear();
  checksum_ = 0;
  received_checksum_ = 0;
  checksum_digit_ = 0;
}

DecodeEvent PacketDecoder::finish_packet() {
  const unsigned expected = checksum_ & 0xffU;
  const unsigned received = received_checksum_ & 0xffU;
  std::string raw = std::move(raw_);
  reset();
  if (expected != received) {
    return DecodeEvent{EventKind::Error, {}, "the packet checksum does not match"};
  }
  auto expanded = expand_run_length(raw, max_payload_);
  if (!expanded) {
    return DecodeEvent{EventKind::Error, {}, expanded.diagnostic().message};
  }
  auto unescaped = unescape_payload(expanded.value(), max_payload_);
  if (!unescaped) {
    return DecodeEvent{EventKind::Error, {}, unescaped.diagnostic().message};
  }
  return DecodeEvent{EventKind::Packet, std::move(unescaped.value()), {}};
}

DecodeEvent PacketDecoder::feed(std::byte byte) {
  const char c = static_cast<char>(byte);
  switch (state_) {
    case State::Idle:
      if (c == '+') {
        return DecodeEvent{EventKind::Ack, {}, {}};
      }
      if (c == '-') {
        return DecodeEvent{EventKind::Nak, {}, {}};
      }
      if (c == '$') {
        state_ = State::Payload;
        raw_.clear();
        checksum_ = 0;
      }
      return {};
    case State::Payload:
      if (c == '#') {
        state_ = State::ChecksumHigh;
        checksum_digit_ = 0;
        received_checksum_ = 0;
        return {};
      }
      if (raw_.size() >= max_payload_) {
        reset();
        return DecodeEvent{
            EventKind::Error, {}, "the packet is larger than the negotiated packet size"};
      }
      raw_.push_back(c);
      checksum_ += static_cast<unsigned char>(c);
      return {};
    case State::ChecksumHigh: {
      const int digit = hex_digit(c);
      if (digit < 0) {
        reset();
        return DecodeEvent{EventKind::Error, {}, "the packet checksum is not hexadecimal"};
      }
      received_checksum_ = static_cast<unsigned>(digit) << 4;
      state_ = State::ChecksumLow;
      return {};
    }
    case State::ChecksumLow: {
      const int digit = hex_digit(c);
      if (digit < 0) {
        reset();
        return DecodeEvent{EventKind::Error, {}, "the packet checksum is not hexadecimal"};
      }
      received_checksum_ |= static_cast<unsigned>(digit);
      return finish_packet();
    }
  }
  return {};
}

// --- qSupported --------------------------------------------------------------

bool ServerFeatures::has(std::string_view name) const {
  return items.find(std::string(name)) != items.end();
}

std::string ServerFeatures::value(std::string_view name) const {
  const auto found = items.find(std::string(name));
  return found == items.end() ? std::string() : found->second;
}

ServerFeatures parse_qsupported(std::string_view reply) {
  ServerFeatures features;
  std::size_t start = 0;
  while (start < reply.size()) {
    std::size_t end = reply.find(';', start);
    if (end == std::string_view::npos) {
      end = reply.size();
    }
    const std::string_view item = reply.substr(start, end - start);
    start = end + 1;
    if (item.empty()) {
      continue;
    }
    const char last = item.back();
    if (last == '+' || last == '-') {
      features.items.emplace(std::string(item.substr(0, item.size() - 1)), std::string(1, last));
    } else {
      const std::size_t equals = item.find('=');
      if (equals == std::string_view::npos) {
        features.items.emplace(std::string(item), std::string());
      } else {
        features.items.emplace(std::string(item.substr(0, equals)),
                               std::string(item.substr(equals + 1)));
      }
    }
  }
  std::uint64_t packet_size = 0;
  const std::string packet_text = features.value("PacketSize");
  if (!packet_text.empty() && parse_hex(packet_text, packet_size) && packet_size > 0) {
    features.packet_size =
        static_cast<std::size_t>(std::min<std::uint64_t>(packet_size, std::size_t{1} << 20));
  }
  features.no_ack_mode = features.value("QStartNoAckMode") == "+";
  features.vcont = features.value("vContSupported") == "+";
  features.xfer_features = features.value("qXfer:features:read") == "+";
  features.xfer_libraries = features.value("qXfer:libraries:read") == "+";
  return features;
}

// --- stop replies and threads ------------------------------------------------

std::string StopReply::field(std::string_view name) const {
  for (const auto& [key, value] : fields) {
    if (key == name) {
      return value;
    }
  }
  return {};
}

Result<StopReply> parse_stop_reply(std::string_view payload) {
  if (payload.empty()) {
    return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                 "an empty stop reply");
  }
  StopReply reply;
  const auto parse_signal = [](std::string_view text) -> Result<int> {
    std::uint64_t value = 0;
    if (text.size() < 2 || !parse_hex(text.substr(0, 2), value)) {
      return make_error<int>(Status::InvalidInput, "debug.rsp_malformed",
                             "a stop reply has no signal number");
    }
    return static_cast<int>(value);
  };
  switch (payload[0]) {
    case 'S':
    case 'T': {
      auto signal = parse_signal(payload.substr(1));
      if (!signal) {
        return Result<StopReply>(signal.diagnostic());
      }
      reply.kind = StopReply::Kind::Signal;
      reply.signal = signal.value();
      bool has_watch = false;
      std::size_t pos = 3;
      while (pos < payload.size()) {
        if (payload[pos] == ';') {
          ++pos;
          continue;
        }
        std::size_t end = payload.find(';', pos);
        if (end == std::string_view::npos) {
          end = payload.size();
        }
        const std::string_view item = payload.substr(pos, end - pos);
        pos = end + 1;
        const std::size_t colon = item.find(':');
        if (colon == std::string_view::npos) {
          return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                       "a stop reply field has no value");
        }
        const std::string_view name = item.substr(0, colon);
        const std::string_view value = item.substr(colon + 1);
        std::uint64_t number = 0;
        const bool register_number =
            !name.empty() &&
            std::all_of(name.begin(), name.end(), [](char c) { return hex_digit(c) >= 0; });
        if (register_number) {
          if (!parse_hex(name, number) || number > 0xffffff) {
            return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                         "a stop reply register number is invalid");
          }
          std::uint64_t register_value = 0;
          if (!value.empty() && !parse_hex(value, register_value)) {
            return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                         "a stop reply register value is invalid");
          }
          reply.registers[static_cast<std::uint32_t>(number)] = register_value;
        } else if (name == "thread") {
          if (!parse_hex(value, reply.thread_id)) {
            return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                         "a stop reply thread id is invalid");
          }
        } else if (name == "watch" || name == "rwatch" || name == "awatch") {
          std::uint64_t address = 0;
          if (!parse_hex(value, address)) {
            return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                         "a stop reply watchpoint address is invalid");
          }
          if (has_watch) {
            return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                         "a stop reply names more than one watchpoint");
          }
          has_watch = true;
          reply.address = address;
          reply.fields.emplace_back(std::string(name), std::string(value));
        } else {
          reply.fields.emplace_back(std::string(name), std::string(value));
        }
      }
      const auto pc = reply.registers.find(16);
      if (!has_watch && reply.address == 0 && pc != reply.registers.end()) {
        reply.address = pc->second;
      }
      return reply;
    }
    case 'W': {
      std::uint64_t code = 0;
      if (!parse_hex(payload.substr(1), code)) {
        return make_error<StopReply>(Status::InvalidInput, "debug.rsp_malformed",
                                     "an exit reply has no exit code");
      }
      reply.kind = StopReply::Kind::Exited;
      reply.exit_code = static_cast<int>(code);
      return reply;
    }
    case 'X': {
      auto signal = parse_signal(payload.substr(1));
      if (!signal) {
        return Result<StopReply>(signal.diagnostic());
      }
      reply.kind = StopReply::Kind::ExitedWithSignal;
      reply.signal = signal.value();
      return reply;
    }
    case 'E': {
      const std::string code = payload.size() > 1 ? std::string(payload.substr(1)) : "00";
      return make_error<StopReply>(Status::InternalError, "debug.rsp_remote_error",
                                   "the GDB server refused the request (error " + code + ")");
    }
    default:
      return make_error<StopReply>(
          Status::InvalidInput, "debug.rsp_malformed",
          std::string("not a stop reply: ") + std::string(payload.substr(0, 1)));
  }
}

Result<bool> parse_thread_list(std::string_view reply, std::vector<std::uint64_t>& ids) {
  if (reply.empty()) {
    return make_error<bool>(Status::InvalidInput, "debug.rsp_malformed", "an empty thread list");
  }
  if (reply[0] == 'l') {
    return true;
  }
  if (reply[0] != 'm') {
    return make_error<bool>(Status::InvalidInput, "debug.rsp_malformed",
                            "a thread list must start with m or l");
  }
  if (reply.size() == 1) {
    // `m` promises at least one id; accepting an empty list would let a peer
    // keep a caller polling for the continuation forever.
    return make_error<bool>(Status::InvalidInput, "debug.rsp_malformed",
                            "a thread list with m has no thread id");
  }
  std::size_t start = 1;
  while (start < reply.size()) {
    std::size_t end = reply.find(',', start);
    if (end == std::string_view::npos) {
      end = reply.size();
    }
    std::uint64_t id = 0;
    if (!parse_hex(reply.substr(start, end - start), id)) {
      return make_error<bool>(Status::InvalidInput, "debug.rsp_malformed",
                              "a thread id is not hexadecimal");
    }
    if (ids.size() >= kMaxThreads) {
      return make_error<bool>(Status::ResourceLimit, "debug.rsp_thread_limit",
                              "the target reports too many threads");
    }
    ids.push_back(id);
    start = end + 1;
  }
  return false;
}

// --- target description -------------------------------------------------------

Result<TargetDescription> parse_target_xml(std::string_view xml) {
  TargetDescription description;
  std::size_t pos = 0;
  std::uint32_t next_number = 0;
  while (true) {
    const std::size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) {
      break;
    }
    if (xml.substr(lt, 4) == "<!--") {
      const std::size_t end = xml.find("-->", lt + 4);
      if (end == std::string_view::npos) {
        return make_error<TargetDescription>(Status::InvalidInput, "debug.rsp_bad_xml",
                                             "an XML comment is not terminated");
      }
      pos = end + 3;
      continue;
    }
    const std::size_t gt = xml.find('>', lt);
    if (gt == std::string_view::npos) {
      return make_error<TargetDescription>(Status::InvalidInput, "debug.rsp_bad_xml",
                                           "an XML tag is not terminated");
    }
    const std::string_view tag = xml.substr(lt + 1, gt - lt - 1);
    pos = gt + 1;
    if (tag.empty() || tag[0] == '/' || tag[0] == '?' || tag[0] == '!') {
      continue;
    }
    const std::size_t space = tag.find_first_of(" \t\r\n");
    const std::string_view name = tag.substr(0, space);
    const std::string_view attributes_text =
        space == std::string_view::npos ? std::string_view() : tag.substr(space + 1);
    if (name == "architecture") {
      const std::size_t close = xml.find("</architecture>", pos);
      if (close == std::string_view::npos) {
        return make_error<TargetDescription>(Status::InvalidInput, "debug.rsp_bad_xml",
                                             "the architecture element is not terminated");
      }
      description.architecture = std::string(xml.substr(pos, close - pos));
      pos = close + std::string_view("</architecture>").size();
      continue;
    }
    if (name == "reg") {
      const auto attributes = parse_attributes(attributes_text);
      TargetRegister reg;
      const auto regnum = attributes.find("regnum");
      if (regnum != attributes.end()) {
        std::uint64_t number = 0;
        if (!parse_decimal(regnum->second, number) || number > 0xffffff) {
          return make_error<TargetDescription>(Status::InvalidInput, "debug.rsp_bad_xml",
                                               "a register number is invalid");
        }
        reg.number = static_cast<std::uint32_t>(number);
      } else {
        reg.number = next_number;
      }
      const auto name_it = attributes.find("name");
      if (name_it != attributes.end()) {
        if (name_it->second.size() > kMaxRegisterName) {
          return make_error<TargetDescription>(Status::ResourceLimit, "debug.rsp_bad_xml",
                                               "a register name is too long");
        }
        reg.name = name_it->second;
      }
      const auto bitsize = attributes.find("bitsize");
      std::uint64_t bits = 0;
      if (bitsize == attributes.end() || !parse_decimal(bitsize->second, bits) || bits == 0 ||
          bits > kMaxRegisterBits) {
        return make_error<TargetDescription>(Status::InvalidInput, "debug.rsp_bad_xml",
                                             "a register has no valid bit size");
      }
      reg.bits = static_cast<std::uint32_t>(bits);
      if (description.registers.size() >= kMaxRegisters) {
        return make_error<TargetDescription>(Status::ResourceLimit, "debug.rsp_bad_xml",
                                             "the target description has too many registers");
      }
      description.registers.push_back(std::move(reg));
      next_number = std::max(next_number, description.registers.back().number + 1);
      continue;
    }
    if (name == "xi:include") {
      const auto attributes = parse_attributes(attributes_text);
      const auto href = attributes.find("href");
      if (href == attributes.end() || href->second.empty()) {
        continue;
      }
      if (href->second.size() > kMaxIncludeName) {
        return make_error<TargetDescription>(Status::ResourceLimit, "debug.rsp_bad_xml",
                                             "an included file name is too long");
      }
      if (description.includes.size() >= kMaxIncludes) {
        return make_error<TargetDescription>(Status::ResourceLimit, "debug.rsp_bad_xml",
                                             "the target description includes too many files");
      }
      description.includes.push_back(href->second);
    }
  }
  std::sort(description.registers.begin(), description.registers.end(),
            [](const TargetRegister& a, const TargetRegister& b) { return a.number < b.number; });
  for (std::size_t i = 1; i < description.registers.size(); ++i) {
    if (description.registers[i].number == description.registers[i - 1].number) {
      return make_error<TargetDescription>(Status::InvalidInput, "debug.rsp_bad_xml",
                                           "two registers have the same number");
    }
  }
  return description;
}

// --- libraries ----------------------------------------------------------------

Result<std::vector<RemoteLibrary>> parse_libraries_xml(std::string_view xml) {
  std::vector<RemoteLibrary> libraries;
  std::size_t pos = 0;
  while (true) {
    const std::size_t lt = xml.find("<library", pos);
    if (lt == std::string_view::npos) {
      break;
    }
    const std::size_t gt = xml.find('>', lt);
    if (gt == std::string_view::npos) {
      return make_error<std::vector<RemoteLibrary>>(Status::InvalidInput, "debug.rsp_bad_xml",
                                                    "a library element is not terminated");
    }
    const std::string_view tag = xml.substr(lt + std::string_view("<library").size(),
                                            gt - lt - std::string_view("<library").size());
    pos = gt + 1;
    const auto attributes = parse_attributes(tag);
    const auto name = attributes.find("name");
    if (name == attributes.end() || name->second.empty()) {
      continue;
    }
    if (name->second.size() > kMaxLibraryName) {
      return make_error<std::vector<RemoteLibrary>>(Status::ResourceLimit, "debug.rsp_bad_xml",
                                                    "a library name is too long");
    }
    if (libraries.size() >= kMaxLibraries) {
      return make_error<std::vector<RemoteLibrary>>(Status::ResourceLimit, "debug.rsp_bad_xml",
                                                    "the library list is too long");
    }
    RemoteLibrary library;
    library.name = name->second;
    const auto lm = attributes.find("lm");
    if (lm != attributes.end()) {
      std::string_view text = lm->second;
      if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.remove_prefix(2);
      }
      std::uint64_t address = 0;
      if (parse_hex(text, address)) {
        library.load_address = address;
      }
    }
    libraries.push_back(std::move(library));
  }
  return libraries;
}

// --- client -------------------------------------------------------------------

ReadDeadline make_read_deadline(int timeout_ms) {
  ReadDeadline deadline;
  if (timeout_ms < 0) {
    return deadline;  // unbounded: the caller asked to block
  }
  deadline.bounded = true;
  deadline.at = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
  return deadline;
}

bool read_deadline_expired(const ReadDeadline& deadline) noexcept {
  return deadline.bounded && std::chrono::steady_clock::now() >= deadline.at;
}

int read_deadline_remaining_ms(const ReadDeadline& deadline) noexcept {
  if (!deadline.bounded) {
    return -1;
  }
  const auto remaining = deadline.at - std::chrono::steady_clock::now();
  if (remaining <= std::chrono::steady_clock::duration::zero()) {
    return 0;
  }
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(remaining).count();
  if (ms <= 0) {
    return 1;  // a sub-millisecond remainder still waits briefly, not a busy poll
  }
  return ms > std::numeric_limits<int>::max() ? std::numeric_limits<int>::max()
                                              : static_cast<int>(ms);
}

Client::Client(std::unique_ptr<Transport> transport, RspOptions options)
    : transport_(std::move(transport)),
      options_(options),
      decoder_(options.max_packet_size),
      inbound_(512),
      max_packet_size_(options.max_packet_size) {}

Client::~Client() = default;

void Client::close() noexcept {
  if (transport_) {
    transport_->close();
  }
}

void Client::set_max_packet_size(std::size_t size) {
  max_packet_size_ = size;
  decoder_ = PacketDecoder(size);
}

Result<bool> Client::write_raw(std::string_view bytes) {
  if (!transport_) {
    return make_error<bool>(Status::InvalidInput, "debug.rsp_disconnected",
                            "no GDB server is connected");
  }
  return transport_->write(
      std::span<const std::byte>(reinterpret_cast<const std::byte*>(bytes.data()), bytes.size()));
}

Result<DecodeEvent> Client::next_event(ReadDeadline& deadline) {
  while (true) {
    // Bytes already read from the transport are always drained first: that
    // work is bounded by one inbound buffer and needs no fresh wait.
    while (inbound_offset_ < inbound_size_) {
      const std::byte byte = inbound_[inbound_offset_++];
      DecodeEvent event = decoder_.feed(byte);
      if (event.kind != EventKind::None) {
        return event;
      }
    }
    if (!transport_) {
      return make_error<DecodeEvent>(Status::InvalidInput, "debug.rsp_disconnected",
                                     "no GDB server is connected");
    }
    // One total deadline for the whole wait: each transport read gets only
    // the time still left, and once it has expired no further read is
    // started, however much a flooding peer keeps sending. A zero timeout
    // permits its single non-blocking read before expiring.
    int read_timeout_ms = -1;
    if (deadline.bounded) {
      if (read_deadline_expired(deadline)) {
        if (deadline.transport_read_started) {
          return rsp_timeout_error<DecodeEvent>();
        }
        read_timeout_ms = 0;
      } else {
        read_timeout_ms = read_deadline_remaining_ms(deadline);
      }
    }
    deadline.transport_read_started = true;
    auto read = transport_->read(inbound_, read_timeout_ms);
    if (!read) {
      return Result<DecodeEvent>(read.diagnostic());
    }
    if (read.value() == 0) {
      if (decoder_.in_packet()) {
        return make_error<DecodeEvent>(Status::InvalidInput, "debug.rsp_truncated",
                                       "the GDB server closed the connection in the middle of a "
                                       "packet");
      }
      return make_error<DecodeEvent>(Status::InvalidInput, "debug.rsp_disconnected",
                                     "the GDB server closed the connection");
    }
    inbound_size_ = read.value();
    inbound_offset_ = 0;
  }
}

Result<bool> Client::send_packet(std::string_view payload) {
  if (payload.size() > max_packet_size_) {
    return make_error<bool>(Status::ResourceLimit, "debug.rsp_packet_too_large",
                            "the packet is larger than the negotiated packet size");
  }
  const std::string encoded = encode_packet(payload);
  // The acknowledgement wait is total: retransmissions and packets that
  // arrive ahead of the ack share this one deadline instead of each event
  // restarting the per-read timeout.
  auto deadline = make_read_deadline(options_.timeout_ms);
  for (int attempt = 0; attempt <= options_.ack_retries; ++attempt) {
    auto written = write_raw(encoded);
    if (!written) {
      return written;
    }
    if (no_ack_) {
      return true;
    }
    while (true) {
      auto event = next_event(deadline);
      if (!event) {
        return Result<bool>(event.diagnostic());
      }
      switch (event.value().kind) {
        case EventKind::Ack:
          return true;
        case EventKind::Nak:
          break;
        case EventKind::Packet:
          // The server spoke before acknowledging us; keep its packet for the
          // next read instead of losing it (but acknowledge it now).
          if (pending_.size() >= kMaxPendingPackets) {
            return make_error<bool>(Status::ResourceLimit, "debug.rsp_pending_limit",
                                    "the GDB server sent too many packets before acknowledging "
                                    "the request");
          }
          if (!no_ack_) {
            auto acknowledged = write_raw("+");
            if (!acknowledged) {
              return acknowledged;
            }
          }
          pending_.push_back(std::move(event.value().payload));
          continue;
        case EventKind::Error:
          continue;
        case EventKind::None:
          continue;
      }
      break;  // Nak: retransmit
    }
  }
  return make_error<bool>(Status::InternalError, "debug.rsp_no_ack",
                          "the GDB server did not acknowledge the packet");
}

Result<std::string> Client::read_packet(int timeout_ms) {
  auto deadline = make_read_deadline(timeout_ms);
  return read_packet(deadline);
}

Result<std::string> Client::read_packet(ReadDeadline& deadline) {
  if (!pending_.empty()) {
    std::string packet = std::move(pending_.front());
    pending_.erase(pending_.begin());
    return packet;
  }
  int bad_frames = 0;
  while (true) {
    auto event = next_event(deadline);
    if (!event) {
      return Result<std::string>(event.diagnostic());
    }
    switch (event.value().kind) {
      case EventKind::Ack:
      case EventKind::Nak:
        continue;
      case EventKind::Packet: {
        if (!no_ack_) {
          auto acknowledged = write_raw("+");
          if (!acknowledged) {
            return Result<std::string>(acknowledged.diagnostic());
          }
        }
        return std::move(event.value().payload);
      }
      case EventKind::Error: {
        if (!no_ack_ && bad_frames < options_.ack_retries) {
          ++bad_frames;
          auto naked = write_raw("-");
          if (!naked) {
            return Result<std::string>(naked.diagnostic());
          }
          continue;
        }
        return make_error<std::string>(Status::InternalError, "debug.rsp_bad_packet",
                                       event.value().error);
      }
      case EventKind::None:
        continue;
    }
  }
}

Result<std::string> Client::request(std::string_view payload) {
  auto sent = send_packet(payload);
  if (!sent) {
    return Result<std::string>(sent.diagnostic());
  }
  return read_packet(options_.timeout_ms);
}

Result<bool> Client::send(std::string_view payload) {
  return send_packet(payload);
}

Result<std::optional<std::string>> Client::poll_packet(int timeout_ms) {
  auto packet = read_packet(timeout_ms);
  if (!packet) {
    if (packet.diagnostic().code == "debug.rsp_timeout") {
      return std::optional<std::string>();
    }
    return Result<std::optional<std::string>>(packet.diagnostic());
  }
  return std::optional<std::string>(std::move(packet.value()));
}

Result<std::string> Client::wait_stop(int timeout_ms) {
  // Skipped output and notifications share this one deadline: they were
  // legitimately skippable one at a time, but a peer flooding them must not
  // be able to keep the wait alive indefinitely.
  auto deadline = make_read_deadline(timeout_ms);
  bool first = true;
  while (true) {
    if (!first && read_deadline_expired(deadline)) {
      return rsp_timeout_error<std::string>();
    }
    first = false;
    auto packet = read_packet(deadline);
    if (!packet) {
      return packet;
    }
    const std::string& payload = packet.value();
    if (!payload.empty() && (payload[0] == 'O' || payload[0] == 'N')) {
      if (read_deadline_expired(deadline)) {
        return rsp_timeout_error<std::string>();
      }
      continue;
    }
    return packet;
  }
}

Result<std::string> Client::request_stop(std::string_view payload, int timeout_ms) {
  auto sent = send_packet(payload);
  if (!sent) {
    return Result<std::string>(sent.diagnostic());
  }
  return wait_stop(timeout_ms);
}

Result<bool> Client::interrupt() {
  return write_raw(std::string_view("\x03", 1));
}

}  // namespace donkey::debug::remote
