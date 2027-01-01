#include "donkey/debug/trace.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <limits>
#include <utility>

#include "donkey/core/checked.h"

namespace donkey::debug {
namespace {

std::string format_hex(std::uint64_t value) {
  std::array<char, 19> buffer{};
  buffer[0] = '0';
  buffer[1] = 'x';
  auto [end, ec] = std::to_chars(buffer.data() + 2, buffer.data() + buffer.size(), value, 16);
  if (ec != std::errc()) {
    return "0x0";
  }
  return std::string(buffer.data(), static_cast<std::size_t>(end - buffer.data()));
}

std::string format_u64(std::uint64_t value) {
  std::array<char, 24> buffer{};
  auto [end, ec] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 10);
  if (ec != std::errc()) {
    return "0";
  }
  return std::string(buffer.data(), static_cast<std::size_t>(end - buffer.data()));
}

std::string format_hex_bytes(const std::vector<std::uint8_t>& bytes) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string out;
  out.reserve(bytes.size() * 2U);
  for (const std::uint8_t b : bytes) {
    out.push_back(kDigits[(b >> 4U) & 0x0fU]);
    out.push_back(kDigits[b & 0x0fU]);
  }
  return out;
}

bool parse_hex_u64_strict(std::string_view text, std::uint64_t& out) noexcept {
  if (text.size() < 3 || text[0] != '0' || text[1] != 'x') {
    return false;
  }
  const std::string_view digits = text.substr(2);
  if (digits.empty() || digits.size() > 16 || (digits.size() > 1 && digits[0] == '0')) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : digits) {
    std::uint64_t digit = 0;
    if (c >= '0' && c <= '9') {
      digit = static_cast<std::uint64_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      digit = static_cast<std::uint64_t>(c - 'a' + 10);
    } else {
      return false;
    }
    value = (value << 4U) | digit;
  }
  out = value;
  return true;
}

bool parse_decimal_u64_strict(std::string_view text, std::uint64_t& out) noexcept {
  if (text.empty() || (text.size() > 1 && text[0] == '0')) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    std::uint64_t shifted = 0;
    if (checked::mul_overflow(value, std::uint64_t{10}, shifted) ||
        checked::add_overflow(shifted, static_cast<std::uint64_t>(c - '0'), value)) {
      return false;
    }
  }
  out = value;
  return true;
}

bool parse_hex_bytes(std::string_view text, std::size_t max_bytes, std::vector<std::uint8_t>& out,
                     bool& exceeded_limit) noexcept {
  exceeded_limit = false;
  if (text.size() % 2 != 0) {
    return false;
  }
  const std::size_t byte_count = text.size() / 2U;
  if (byte_count > max_bytes) {
    exceeded_limit = true;
    return false;
  }
  out.clear();
  out.reserve(byte_count);
  for (std::size_t i = 0; i < text.size(); i += 2U) {
    unsigned byte = 0;
    for (std::size_t k = 0; k < 2U; ++k) {
      const char c = text[i + k];
      unsigned digit = 0;
      if (c >= '0' && c <= '9') {
        digit = static_cast<unsigned>(c - '0');
      } else if (c >= 'a' && c <= 'f') {
        digit = static_cast<unsigned>(c - 'a' + 10);
      } else if (c >= 'A' && c <= 'F') {
        digit = static_cast<unsigned>(c - 'A' + 10);
      } else {
        return false;
      }
      byte = (byte << 4U) | digit;
    }
    out.push_back(static_cast<std::uint8_t>(byte));
  }
  return true;
}

bool step_writes_address(const TraceStep& step, std::uint64_t address) noexcept {
  for (const TraceMemoryWrite& w : step.mem_writes) {
    if (!w.new_bytes.empty() && address >= w.address &&
        (address - w.address) < w.new_bytes.size()) {
      return true;
    }
  }
  return false;
}

bool step_writes_register(const TraceStep& step, std::string_view reg_name) noexcept {
  for (const TraceRegisterDelta& d : step.reg_deltas) {
    if (d.name == reg_name) {
      return true;
    }
  }
  return false;
}

bool reg_deltas_equal(const std::vector<TraceRegisterDelta>& a,
                      const std::vector<TraceRegisterDelta>& b) noexcept {
  if (a.size() != b.size()) {
    return false;
  }
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i].name != b[i].name || a[i].value != b[i].value) {
      return false;
    }
  }
  return true;
}

bool mem_writes_equal(const std::vector<TraceMemoryWrite>& a,
                      const std::vector<TraceMemoryWrite>& b) noexcept {
  if (a.size() != b.size()) {
    return false;
  }
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i].address != b[i].address || a[i].old_bytes != b[i].old_bytes ||
        a[i].new_bytes != b[i].new_bytes) {
      return false;
    }
  }
  return true;
}

std::vector<std::uint64_t> sorted_unique_pcs(const TraceLog& log) {
  std::vector<std::uint64_t> pcs;
  pcs.reserve(log.size());
  for (std::size_t i = 0; i < log.size(); ++i) {
    if (const TraceStep* step = log.at(i)) {
      pcs.push_back(step->pc);
    }
  }
  std::sort(pcs.begin(), pcs.end());
  pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
  return pcs;
}

bool is_valid_utf8(std::string_view text) noexcept {
  auto is_cont = [](unsigned char b) noexcept { return (b & 0xc0U) == 0x80U; };
  std::size_t i = 0;
  while (i < text.size()) {
    const auto b0 = static_cast<unsigned char>(text[i]);
    if (b0 <= 0x7fU) {
      ++i;
      continue;
    }
    if (b0 >= 0xc2U && b0 <= 0xdfU) {
      if (i + 1 >= text.size() || !is_cont(static_cast<unsigned char>(text[i + 1]))) {
        return false;
      }
      i += 2;
      continue;
    }
    if (b0 >= 0xe0U && b0 <= 0xefU) {
      if (i + 2 >= text.size()) {
        return false;
      }
      const auto b1 = static_cast<unsigned char>(text[i + 1]);
      const auto b2 = static_cast<unsigned char>(text[i + 2]);
      const bool b1_ok = (b0 == 0xe0U)   ? (b1 >= 0xa0U && b1 <= 0xbfU)
                         : (b0 == 0xedU) ? (b1 >= 0x80U && b1 <= 0x9fU)
                                         : is_cont(b1);
      if (!b1_ok || !is_cont(b2)) {
        return false;
      }
      i += 3;
      continue;
    }
    if (b0 >= 0xf0U && b0 <= 0xf4U) {
      if (i + 3 >= text.size()) {
        return false;
      }
      const auto b1 = static_cast<unsigned char>(text[i + 1]);
      const auto b2 = static_cast<unsigned char>(text[i + 2]);
      const auto b3 = static_cast<unsigned char>(text[i + 3]);
      const bool b1_ok = (b0 == 0xf0U)   ? (b1 >= 0x90U && b1 <= 0xbfU)
                         : (b0 == 0xf4U) ? (b1 >= 0x80U && b1 <= 0x8fU)
                                         : is_cont(b1);
      if (!b1_ok || !is_cont(b2) || !is_cont(b3)) {
        return false;
      }
      i += 4;
      continue;
    }
    return false;
  }
  return true;
}

std::string_view trim_ascii(std::string_view text) noexcept {
  while (!text.empty() && (text.front() == ' ' || text.front() == '\t' || text.front() == '\r')) {
    text.remove_prefix(1);
  }
  while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r')) {
    text.remove_suffix(1);
  }
  return text;
}

std::string ascii_lower(std::string_view text) {
  std::string out(text);
  for (char& c : out) {
    if (c >= 'A' && c <= 'Z') {
      c = static_cast<char>(c - 'A' + 'a');
    }
  }
  return out;
}

bool parse_hex_u64_flexible(std::string_view text, std::uint64_t& out) noexcept {
  if (text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
    text.remove_prefix(2);
  }
  if (text.empty() || text.size() > 16) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    std::uint64_t digit = 0;
    if (c >= '0' && c <= '9') {
      digit = static_cast<std::uint64_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      digit = static_cast<std::uint64_t>(c - 'a' + 10);
    } else if (c >= 'A' && c <= 'F') {
      digit = static_cast<std::uint64_t>(c - 'A' + 10);
    } else {
      return false;
    }
    value = (value << 4U) | digit;
  }
  out = value;
  return true;
}

constexpr std::size_t kMaxReplayReadBytes = 16U * 1024U * 1024U;

}  // namespace

TraceLog::TraceLog(TraceLimits limits) : limits_(limits) {}

Result<std::uint64_t> TraceLog::record_step(std::uint64_t pc, std::uint64_t thread_id,
                                            std::vector<TraceRegisterDelta> reg_deltas,
                                            std::vector<TraceMemoryWrite> mem_writes) {
  if (steps_.size() >= limits_.max_steps) {
    return Diagnostic::make(Status::ResourceLimit, "trace.step_limit",
                            "execution trace reached configured max_steps limit");
  }
  if (reg_deltas.size() > limits_.max_reg_deltas_per_step) {
    return Diagnostic::make(Status::ResourceLimit, "trace.reg_delta_limit",
                            "trace step exceeded configured max_reg_deltas_per_step limit");
  }
  for (const TraceRegisterDelta& d : reg_deltas) {
    if (d.name.empty() || d.name.find('\0') != std::string::npos) {
      return Diagnostic::make(Status::InvalidInput, "trace.invalid_reg_name",
                              "register delta name must be non-empty without NUL bytes");
    }
    if (!is_valid_utf8(d.name)) {
      return Diagnostic::make(Status::InvalidInput, "trace.invalid_reg_name",
                              "register delta name must be valid UTF-8");
    }
  }
  if (mem_writes.size() > limits_.max_mem_writes_per_step) {
    return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_limit",
                            "trace step exceeded configured max_mem_writes_per_step limit");
  }
  for (const TraceMemoryWrite& w : mem_writes) {
    if (w.old_bytes.size() != w.new_bytes.size()) {
      return Diagnostic::make(Status::InvalidInput, "trace.mem_write_size_mismatch",
                              "memory write old_bytes and new_bytes lengths must match");
    }
    if (w.new_bytes.size() > limits_.max_mem_write_bytes) {
      return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_bytes_limit",
                              "memory write exceeded configured max_mem_write_bytes limit");
    }
    if (!w.new_bytes.empty() && static_cast<std::uint64_t>(w.new_bytes.size() - 1) >
                                    std::numeric_limits<std::uint64_t>::max() - w.address) {
      return Diagnostic::make(Status::InvalidInput, "trace.mem_write_address_overflow",
                              "memory write address range wraps past UINT64_MAX");
    }
  }

  TraceStep step;
  step.index = static_cast<std::uint64_t>(steps_.size());
  step.pc = pc;
  step.thread_id = thread_id;
  step.reg_deltas = std::move(reg_deltas);
  step.mem_writes = std::move(mem_writes);
  const std::uint64_t id = step.index;
  steps_.push_back(std::move(step));
  cursor_ = steps_.size() - 1;
  return id;
}

const TraceStep* TraceLog::at(std::size_t index) const noexcept {
  if (index >= steps_.size()) {
    return nullptr;
  }
  return &steps_[index];
}

const TraceStep* TraceLog::current() const noexcept {
  return at(cursor_);
}

bool TraceLog::seek(std::size_t index) noexcept {
  if (steps_.empty()) {
    return false;
  }
  cursor_ = index < steps_.size() ? index : steps_.size() - 1;
  return true;
}

bool TraceLog::step_forward() noexcept {
  if (steps_.empty() || cursor_ + 1 >= steps_.size()) {
    return false;
  }
  ++cursor_;
  return true;
}

bool TraceLog::step_backward() noexcept {
  if (steps_.empty() || cursor_ == 0) {
    return false;
  }
  --cursor_;
  return true;
}

std::map<std::string, std::uint64_t> TraceLog::registers_at(std::size_t index) const {
  std::map<std::string, std::uint64_t> regs;
  if (steps_.empty()) {
    return regs;
  }
  const std::size_t last = index < steps_.size() ? index : steps_.size() - 1;
  // Registers belong to a thread: only the current step's thread is replayed.
  const std::uint64_t thread = steps_[last].thread_id;
  for (std::size_t i = 0; i <= last; ++i) {
    if (steps_[i].thread_id != thread) {
      continue;
    }
    for (const TraceRegisterDelta& d : steps_[i].reg_deltas) {
      regs[d.name] = d.value;
    }
  }
  return regs;
}

std::map<std::uint64_t, std::uint8_t> TraceLog::memory_at(
    std::size_t index, const std::map<std::uint64_t, std::uint8_t>& initial) const {
  std::map<std::uint64_t, std::uint8_t> mem = initial;
  if (steps_.empty()) {
    return mem;
  }
  const std::size_t last = index < steps_.size() ? index : steps_.size() - 1;
  for (std::size_t i = 0; i <= last; ++i) {
    for (const TraceMemoryWrite& w : steps_[i].mem_writes) {
      for (std::size_t b = 0; b < w.new_bytes.size(); ++b) {
        mem[w.address + b] = w.new_bytes[b];
      }
    }
  }
  return mem;
}

std::optional<std::size_t> TraceLog::find_next_pc(std::uint64_t pc,
                                                  std::size_t from_index) const noexcept {
  for (std::size_t i = from_index; i < steps_.size(); ++i) {
    if (steps_[i].pc == pc) {
      return i;
    }
  }
  return std::nullopt;
}

std::optional<std::size_t> TraceLog::find_prev_pc(std::uint64_t pc,
                                                  std::size_t from_index) const noexcept {
  if (steps_.empty()) {
    return std::nullopt;
  }
  const std::size_t start = from_index < steps_.size() ? from_index : steps_.size() - 1;
  for (std::size_t i = start + 1; i > 0; --i) {
    if (steps_[i - 1].pc == pc) {
      return i - 1;
    }
  }
  return std::nullopt;
}

void TraceLog::clear() noexcept {
  steps_.clear();
  cursor_ = 0;
}

std::optional<std::size_t> TraceLog::find_next_memory_write(std::uint64_t address,
                                                            std::size_t from_index) const noexcept {
  for (std::size_t i = from_index; i < steps_.size(); ++i) {
    if (step_writes_address(steps_[i], address)) {
      return i;
    }
  }
  return std::nullopt;
}

std::optional<std::size_t> TraceLog::find_prev_memory_write(std::uint64_t address,
                                                            std::size_t from_index) const noexcept {
  if (steps_.empty()) {
    return std::nullopt;
  }
  const std::size_t start = from_index < steps_.size() ? from_index : steps_.size() - 1;
  for (std::size_t i = start + 1; i > 0; --i) {
    if (step_writes_address(steps_[i - 1], address)) {
      return i - 1;
    }
  }
  return std::nullopt;
}

std::optional<std::size_t> TraceLog::find_next_register_write(
    std::string_view reg_name, std::size_t from_index) const noexcept {
  for (std::size_t i = from_index; i < steps_.size(); ++i) {
    if (step_writes_register(steps_[i], reg_name)) {
      return i;
    }
  }
  return std::nullopt;
}

std::optional<std::size_t> TraceLog::find_prev_register_write(
    std::string_view reg_name, std::size_t from_index) const noexcept {
  if (steps_.empty()) {
    return std::nullopt;
  }
  const std::size_t start = from_index < steps_.size() ? from_index : steps_.size() - 1;
  for (std::size_t i = start + 1; i > 0; --i) {
    if (step_writes_register(steps_[i - 1], reg_name)) {
      return i - 1;
    }
  }
  return std::nullopt;
}

TraceDiff diff_traces(const TraceLog& a, const TraceLog& b) {
  TraceDiff diff;
  const std::vector<std::uint64_t> pcs_a = sorted_unique_pcs(a);
  const std::vector<std::uint64_t> pcs_b = sorted_unique_pcs(b);
  std::set_difference(pcs_a.begin(), pcs_a.end(), pcs_b.begin(), pcs_b.end(),
                      std::back_inserter(diff.pcs_only_in_a));
  std::set_difference(pcs_b.begin(), pcs_b.end(), pcs_a.begin(), pcs_a.end(),
                      std::back_inserter(diff.pcs_only_in_b));
  std::set_intersection(pcs_a.begin(), pcs_a.end(), pcs_b.begin(), pcs_b.end(),
                        std::back_inserter(diff.pcs_in_both));

  const std::size_t shared = std::min(a.size(), b.size());
  for (std::size_t i = 0; i < shared; ++i) {
    const TraceStep* sa = a.at(i);
    const TraceStep* sb = b.at(i);
    if (sa == nullptr || sb == nullptr) {
      break;
    }
    if (sa->pc != sb->pc) {
      diff.identical = false;
      diff.divergence_kind = TraceDivergenceKind::PcMismatch;
    } else if (sa->thread_id != sb->thread_id) {
      diff.identical = false;
      diff.divergence_kind = TraceDivergenceKind::ThreadMismatch;
    } else if (!reg_deltas_equal(sa->reg_deltas, sb->reg_deltas)) {
      diff.identical = false;
      diff.divergence_kind = TraceDivergenceKind::RegisterMismatch;
    } else if (!mem_writes_equal(sa->mem_writes, sb->mem_writes)) {
      diff.identical = false;
      diff.divergence_kind = TraceDivergenceKind::MemoryWriteMismatch;
    }
    if (!diff.identical) {
      diff.common_prefix_steps = i;
      diff.first_divergence_step = i;
      diff.pc_a = sa->pc;
      diff.pc_b = sb->pc;
      return diff;
    }
  }

  diff.common_prefix_steps = shared;
  if (a.size() != b.size()) {
    diff.identical = false;
    diff.divergence_kind = TraceDivergenceKind::LengthMismatch;
    diff.first_divergence_step = shared;
    if (const TraceStep* next_a = a.at(shared)) {
      diff.pc_a = next_a->pc;
    }
    if (const TraceStep* next_b = b.at(shared)) {
      diff.pc_b = next_b->pc;
    }
  }
  return diff;
}

std::string serialize_trace_json(const TraceLog& log) {
  std::string out = "{\n  \"format\": ";
  out += json_quote_utf8(kTraceJsonFormat);
  out += ",\n  \"steps\": [";
  for (std::size_t i = 0; i < log.size(); ++i) {
    const TraceStep* step = log.at(i);
    if (step == nullptr) {
      continue;
    }
    out += i == 0 ? "\n" : ",\n";
    out += "    {\"index\": " + format_u64(step->index) +
           ", \"pc\": " + json_quote_utf8(format_hex(step->pc)) +
           ", \"thread_id\": " + format_u64(step->thread_id) + ", \"reg_deltas\": [";
    for (std::size_t r = 0; r < step->reg_deltas.size(); ++r) {
      const TraceRegisterDelta& d = step->reg_deltas[r];
      if (r != 0) {
        out += ", ";
      }
      out += "{\"name\": " + json_quote_utf8(d.name) +
             ", \"value\": " + json_quote_utf8(format_hex(d.value)) + "}";
    }
    out += "], \"mem_writes\": [";
    for (std::size_t m = 0; m < step->mem_writes.size(); ++m) {
      const TraceMemoryWrite& w = step->mem_writes[m];
      if (m != 0) {
        out += ", ";
      }
      out += "{\"address\": " + json_quote_utf8(format_hex(w.address)) +
             ", \"old\": " + json_quote_utf8(format_hex_bytes(w.old_bytes)) +
             ", \"new\": " + json_quote_utf8(format_hex_bytes(w.new_bytes)) + "}";
    }
    out += "]}";
  }
  out += log.empty() ? "]\n}\n" : "\n  ]\n}\n";
  return out;
}

Result<TraceLog> parse_trace_json(std::string_view json, TraceLimits limits,
                                  const JsonLimits& json_limits) {
  auto parsed = parse_json(json, json_limits);
  if (!parsed) {
    return parsed.diagnostic();
  }
  const JsonValue& root = parsed.value();
  if (!root.is_object()) {
    return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                            "trace JSON root must be an object");
  }
  const JsonValue* format = root.find("format");
  if (format == nullptr) {
    return Diagnostic::make(Status::Unsupported, "trace.unsupported_format",
                            "trace JSON is missing required format field");
  }
  if (!format->is_string()) {
    return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                            "trace JSON format field must be a string");
  }
  if (format->text != kTraceJsonFormat) {
    return Diagnostic::make(Status::Unsupported, "trace.unsupported_format",
                            "unsupported trace JSON format '" + format->text + "'");
  }
  const JsonValue* steps = root.find("steps");
  if (steps == nullptr || !steps->is_array()) {
    return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                            "trace JSON steps field must be an array");
  }
  if (steps->items.size() > limits.max_steps) {
    return Diagnostic::make(Status::ResourceLimit, "trace.step_limit",
                            "trace JSON steps exceed configured max_steps limit");
  }

  TraceLog log(limits);
  for (std::size_t i = 0; i < steps->items.size(); ++i) {
    const JsonValue& step = steps->items[i];
    if (!step.is_object()) {
      return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                              "each trace step must be a JSON object");
    }
    const JsonValue* index_val = step.find("index");
    std::uint64_t index = 0;
    if (index_val == nullptr || !index_val->is_number() ||
        !parse_decimal_u64_strict(index_val->text, index) ||
        index != static_cast<std::uint64_t>(i)) {
      return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                              "trace step index must be sequential decimal starting at 0");
    }
    const JsonValue* pc_val = step.find("pc");
    std::uint64_t pc = 0;
    if (pc_val == nullptr || !pc_val->is_string() || !parse_hex_u64_strict(pc_val->text, pc)) {
      return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                              "trace step pc must be a lowercase 0x hex string");
    }
    const JsonValue* tid_val = step.find("thread_id");
    std::uint64_t thread_id = 0;
    if (tid_val == nullptr || !tid_val->is_number() ||
        !parse_decimal_u64_strict(tid_val->text, thread_id)) {
      return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                              "trace step thread_id must be a decimal unsigned integer");
    }

    const JsonValue* regs_val = step.find("reg_deltas");
    if (regs_val == nullptr || !regs_val->is_array()) {
      return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                              "trace step reg_deltas must be an array");
    }
    if (regs_val->items.size() > limits.max_reg_deltas_per_step) {
      return Diagnostic::make(Status::ResourceLimit, "trace.reg_delta_limit",
                              "trace step exceeded configured max_reg_deltas_per_step limit");
    }
    std::vector<TraceRegisterDelta> reg_deltas;
    reg_deltas.reserve(regs_val->items.size());
    for (const JsonValue& reg_obj : regs_val->items) {
      if (!reg_obj.is_object()) {
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "each reg_deltas entry must be an object");
      }
      const JsonValue* name_val = reg_obj.find("name");
      if (name_val == nullptr || !name_val->is_string() || name_val->text.empty() ||
          name_val->text.find('\0') != std::string::npos) {
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "reg_deltas name must be a non-empty string without NUL bytes");
      }
      const JsonValue* val_val = reg_obj.find("value");
      std::uint64_t value = 0;
      if (val_val == nullptr || !val_val->is_string() ||
          !parse_hex_u64_strict(val_val->text, value)) {
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "reg_deltas value must be a lowercase 0x hex string");
      }
      reg_deltas.push_back(TraceRegisterDelta{name_val->text, value});
    }

    const JsonValue* writes_val = step.find("mem_writes");
    if (writes_val == nullptr || !writes_val->is_array()) {
      return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                              "trace step mem_writes must be an array");
    }
    if (writes_val->items.size() > limits.max_mem_writes_per_step) {
      return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_limit",
                              "trace step exceeded configured max_mem_writes_per_step limit");
    }
    std::vector<TraceMemoryWrite> mem_writes;
    mem_writes.reserve(writes_val->items.size());
    for (const JsonValue& write_obj : writes_val->items) {
      if (!write_obj.is_object()) {
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "each mem_writes entry must be an object");
      }
      const JsonValue* addr_val = write_obj.find("address");
      std::uint64_t address = 0;
      if (addr_val == nullptr || !addr_val->is_string() ||
          !parse_hex_u64_strict(addr_val->text, address)) {
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "mem_writes address must be a lowercase 0x hex string");
      }
      const JsonValue* old_val = write_obj.find("old");
      const JsonValue* new_val = write_obj.find("new");
      if (old_val == nullptr || !old_val->is_string() || new_val == nullptr ||
          !new_val->is_string()) {
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "mem_writes old and new fields must be hex strings");
      }
      std::vector<std::uint8_t> old_bytes;
      std::vector<std::uint8_t> new_bytes;
      bool old_over = false;
      bool new_over = false;
      if (!parse_hex_bytes(old_val->text, limits.max_mem_write_bytes, old_bytes, old_over)) {
        if (old_over) {
          return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_bytes_limit",
                                  "memory write exceeded configured max_mem_write_bytes limit");
        }
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "mem_writes old field is not an even-length hex string");
      }
      if (!parse_hex_bytes(new_val->text, limits.max_mem_write_bytes, new_bytes, new_over)) {
        if (new_over) {
          return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_bytes_limit",
                                  "memory write exceeded configured max_mem_write_bytes limit");
        }
        return Diagnostic::make(Status::InvalidInput, "trace.malformed",
                                "mem_writes new field is not an even-length hex string");
      }
      mem_writes.push_back(TraceMemoryWrite{address, std::move(old_bytes), std::move(new_bytes)});
    }

    auto recorded = log.record_step(pc, thread_id, std::move(reg_deltas), std::move(mem_writes));
    if (!recorded) {
      return recorded.diagnostic();
    }
  }

  if (!log.empty()) {
    log.seek(0);
  }
  return log;
}

Result<TraceLog> parse_tenet_trace(std::string_view text, TraceLimits limits,
                                   const std::map<std::uint64_t, std::uint8_t>& initial_memory) {
  if (text.size() > limits.max_tenet_bytes) {
    return Diagnostic::make(Status::ResourceLimit, "trace.too_large",
                            "Tenet trace exceeds configured max_tenet_bytes limit");
  }

  TraceLog log(limits);
  std::map<std::uint64_t, std::uint8_t> shadow = initial_memory;
  std::optional<std::uint64_t> last_pc;
  std::size_t pos = 0;
  std::size_t line_no = 0;

  while (pos < text.size()) {
    const std::size_t newline = text.find('\n', pos);
    const std::size_t end = (newline == std::string_view::npos) ? text.size() : newline;
    const std::string_view raw_line = text.substr(pos, end - pos);
    pos = (newline == std::string_view::npos) ? text.size() : newline + 1;
    ++line_no;

    if (raw_line.size() > limits.max_tenet_line_bytes) {
      return Diagnostic::make(
          Status::ResourceLimit, "trace.line_too_long",
          "Tenet trace line " + format_u64(line_no) + " exceeds max_tenet_line_bytes");
    }
    const std::string_view line = trim_ascii(raw_line);
    if (line.empty() || line.front() == '#') {
      continue;
    }

    std::vector<TraceRegisterDelta> reg_deltas;
    std::vector<TraceMemoryWrite> mem_writes;
    std::optional<std::uint64_t> step_pc;

    std::size_t tok_pos = 0;
    while (tok_pos <= line.size()) {
      const std::size_t comma = line.find(',', tok_pos);
      const std::size_t tok_end = (comma == std::string_view::npos) ? line.size() : comma;
      const std::string_view token = trim_ascii(line.substr(tok_pos, tok_end - tok_pos));
      if (token.empty()) {
        return Diagnostic::make(Status::InvalidInput, "trace.invalid_tenet",
                                "Tenet trace line " + format_u64(line_no) + " has an empty entry");
      }
      const std::size_t eq = token.find('=');
      if (eq == std::string_view::npos || eq == 0 || eq + 1 >= token.size()) {
        return Diagnostic::make(
            Status::InvalidInput, "trace.invalid_tenet",
            "Tenet trace line " + format_u64(line_no) + " entry must be key=value");
      }
      const std::string_view key_raw = trim_ascii(token.substr(0, eq));
      const std::string_view val_raw = trim_ascii(token.substr(eq + 1));
      const std::string key_low = ascii_lower(key_raw);

      if (key_low == "mr" || key_low == "mw") {
        const std::size_t colon = val_raw.find(':');
        if (colon == std::string_view::npos || colon == 0 || colon + 1 >= val_raw.size()) {
          return Diagnostic::make(
              Status::InvalidInput, "trace.invalid_tenet",
              "Tenet trace line " + format_u64(line_no) + " memory entry must be addr:hex");
        }
        std::uint64_t address = 0;
        if (!parse_hex_u64_flexible(trim_ascii(val_raw.substr(0, colon)), address)) {
          return Diagnostic::make(
              Status::InvalidInput, "trace.invalid_tenet",
              "Tenet trace line " + format_u64(line_no) + " has invalid memory address");
        }
        std::vector<std::uint8_t> bytes;
        bool exceeded = false;
        if (!parse_hex_bytes(trim_ascii(val_raw.substr(colon + 1)), limits.max_mem_write_bytes,
                             bytes, exceeded)) {
          if (exceeded) {
            return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_bytes_limit",
                                    "memory entry exceeded configured max_mem_write_bytes limit");
          }
          return Diagnostic::make(
              Status::InvalidInput, "trace.invalid_tenet",
              "Tenet trace line " + format_u64(line_no) + " has invalid memory hex bytes");
        }
        if (bytes.empty()) {
          return Diagnostic::make(
              Status::InvalidInput, "trace.invalid_tenet",
              "Tenet trace line " + format_u64(line_no) + " memory entry has no bytes");
        }
        if (static_cast<std::uint64_t>(bytes.size() - 1) >
            std::numeric_limits<std::uint64_t>::max() - address) {
          return Diagnostic::make(Status::InvalidInput, "trace.mem_write_address_overflow",
                                  "memory entry address range wraps past UINT64_MAX");
        }
        if (key_low == "mw") {
          if (mem_writes.size() >= limits.max_mem_writes_per_step) {
            return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_limit",
                                    "trace step exceeded configured max_mem_writes_per_step limit");
          }
          std::vector<std::uint8_t> old_bytes;
          old_bytes.reserve(bytes.size());
          for (std::size_t b = 0; b < bytes.size(); ++b) {
            const std::uint64_t byte_addr = address + b;
            const auto it = shadow.find(byte_addr);
            old_bytes.push_back(it == shadow.end() ? std::uint8_t{0} : it->second);
            shadow[byte_addr] = bytes[b];
          }
          mem_writes.push_back(TraceMemoryWrite{address, std::move(old_bytes), std::move(bytes)});
        }
      } else {
        bool bad_reg_char = false;
        for (const char c : key_raw) {
          const auto uc = static_cast<unsigned char>(c);
          if (uc <= 0x20U || uc == 0x7fU) {
            bad_reg_char = true;
            break;
          }
        }
        if (key_raw.empty() || bad_reg_char || !is_valid_utf8(key_raw)) {
          return Diagnostic::make(
              Status::InvalidInput, "trace.invalid_reg_name",
              "Tenet trace line " + format_u64(line_no) + " has invalid register name");
        }
        std::uint64_t value = 0;
        if (!parse_hex_u64_flexible(val_raw, value)) {
          return Diagnostic::make(Status::InvalidInput, "trace.invalid_tenet",
                                  "Tenet trace line " + format_u64(line_no) +
                                      " has invalid register value for '" + std::string(key_raw) +
                                      "'");
        }
        if (reg_deltas.size() >= limits.max_reg_deltas_per_step) {
          return Diagnostic::make(Status::ResourceLimit, "trace.reg_delta_limit",
                                  "trace step exceeded configured max_reg_deltas_per_step limit");
        }
        if (key_low == "rip" || key_low == "eip" || key_low == "pc") {
          step_pc = value;
        }
        reg_deltas.push_back(TraceRegisterDelta{key_low, value});
      }

      if (comma == std::string_view::npos) {
        break;
      }
      tok_pos = comma + 1;
    }

    if (step_pc.has_value()) {
      last_pc = *step_pc;
    } else if (!last_pc.has_value()) {
      return Diagnostic::make(
          Status::InvalidInput, "trace.invalid_tenet",
          "Tenet trace line " + format_u64(line_no) + " supplies no initial rip/eip/pc");
    }

    auto recorded = log.record_step(*last_pc, 0, std::move(reg_deltas), std::move(mem_writes));
    if (!recorded) {
      return recorded.diagnostic();
    }
  }

  if (!log.empty()) {
    log.seek(0);
  }
  return log;
}

TraceReplayAdapter::TraceReplayAdapter(TraceLog log,
                                       std::map<std::uint64_t, std::uint8_t> initial_memory,
                                       AddressTranslator translator)
    : log_(std::move(log)), initial_memory_(std::move(initial_memory)), translator_(translator) {
  if (!log_.empty()) {
    log_.seek(0);
    state_ = SessionState::Stopped;
    update_stop(StopReason::Entrypoint, "trace loaded at step 0");
  } else {
    state_ = SessionState::Exited;
    last_stop_.reason = StopReason::Exited;
    last_stop_.description = "empty trace";
  }
}

void TraceReplayAdapter::update_stop(StopReason reason, std::string description) {
  last_stop_ = StopInfo{};
  last_stop_.reason = reason;
  last_stop_.description = std::move(description);
  if (const TraceStep* step = log_.current()) {
    last_stop_.thread_id = step->thread_id;
    last_stop_.address = step->pc;
  }
}

DebugCapabilities TraceReplayAdapter::capabilities() const noexcept {
  DebugCapabilities caps;
  caps.can_launch = false;
  caps.can_attach = false;
  caps.can_step = true;
  caps.can_read_memory = true;
  caps.can_write_memory = false;
  caps.can_software_breakpoints = true;
  caps.can_hardware_breakpoints = false;
  caps.can_hardware_watchpoints = false;
  return caps;
}

Result<bool> TraceReplayAdapter::launch(const LaunchConfig&) {
  return make_error<bool>(Status::Unsupported, "trace.replay_read_only",
                          "trace replay adapter cannot launch processes");
}

Result<bool> TraceReplayAdapter::attach(std::uint32_t) {
  return make_error<bool>(Status::Unsupported, "trace.replay_read_only",
                          "trace replay adapter cannot attach to processes");
}

Result<bool> TraceReplayAdapter::detach() {
  state_ = SessionState::Detached;
  return true;
}

Result<bool> TraceReplayAdapter::terminate() {
  state_ = SessionState::Exited;
  last_stop_.reason = StopReason::Exited;
  last_stop_.description = "trace replay terminated";
  return true;
}

Result<bool> TraceReplayAdapter::resume() {
  if (state_ != SessionState::Stopped || log_.empty()) {
    return make_error<bool>(Status::InvalidInput, "trace.empty_trace",
                            "no stopped trace step is available to resume");
  }
  const std::size_t from = log_.cursor() + 1;
  std::optional<std::size_t> earliest;
  Breakpoint* hit_bp = nullptr;
  for (Breakpoint& bp : breakpoints_) {
    if (!bp.enabled) {
      continue;
    }
    const auto found = log_.find_next_pc(bp.address, from);
    if (found.has_value() && (!earliest.has_value() || *found < *earliest)) {
      earliest = found;
      hit_bp = &bp;
    }
  }
  if (earliest.has_value() && hit_bp != nullptr) {
    log_.seek(*earliest);
    ++hit_bp->hit_count;
    update_stop(StopReason::Breakpoint, "trace breakpoint hit");
    return true;
  }
  log_.seek(log_.size() - 1);
  update_stop(StopReason::Exited, "reached end of trace");
  return true;
}

Result<bool> TraceReplayAdapter::pause() {
  if (state_ == SessionState::Stopped) {
    return true;
  }
  return make_error<bool>(Status::InvalidInput, "trace.not_stopped",
                          "trace replay is not currently stopped");
}

Result<bool> TraceReplayAdapter::step_into() {
  if (state_ != SessionState::Stopped || log_.empty()) {
    return make_error<bool>(Status::InvalidInput, "trace.empty_trace",
                            "no stopped trace step is available to step");
  }
  if (!log_.step_forward()) {
    return make_error<bool>(Status::InvalidInput, "trace.end_of_trace",
                            "already at the last recorded step");
  }
  update_stop(StopReason::SingleStep, "trace step forward");
  return true;
}

Result<bool> TraceReplayAdapter::step_over() {
  return step_into();
}

Result<bool> TraceReplayAdapter::step_out() {
  return make_error<bool>(Status::Unsupported, "trace.step_out_unsupported",
                          "trace replay does not record call-frame return targets");
}

Result<bool> TraceReplayAdapter::step_backward() {
  if (state_ != SessionState::Stopped || log_.empty()) {
    return make_error<bool>(Status::InvalidInput, "trace.empty_trace",
                            "no stopped trace step is available to step backward");
  }
  if (!log_.step_backward()) {
    return make_error<bool>(Status::InvalidInput, "trace.start_of_trace",
                            "already at the first recorded step");
  }
  update_stop(log_.cursor() == 0 ? StopReason::Entrypoint : StopReason::SingleStep,
              "trace step backward");
  return true;
}

Result<bool> TraceReplayAdapter::reverse_continue() {
  if (state_ != SessionState::Stopped || log_.empty()) {
    return make_error<bool>(Status::InvalidInput, "trace.empty_trace",
                            "no stopped trace step is available to reverse-continue");
  }
  if (log_.cursor() == 0) {
    update_stop(StopReason::Entrypoint, "reached start of trace");
    return false;
  }
  const std::size_t before = log_.cursor() - 1;
  std::optional<std::size_t> latest;
  Breakpoint* hit_bp = nullptr;
  for (Breakpoint& bp : breakpoints_) {
    if (!bp.enabled) {
      continue;
    }
    const auto found = log_.find_prev_pc(bp.address, before);
    if (found.has_value() && (!latest.has_value() || *found > *latest)) {
      latest = found;
      hit_bp = &bp;
    }
  }
  if (latest.has_value() && hit_bp != nullptr) {
    log_.seek(*latest);
    ++hit_bp->hit_count;
    update_stop(StopReason::Breakpoint, "trace reverse breakpoint hit");
    return true;
  }
  log_.seek(0);
  update_stop(StopReason::Entrypoint, "reached start of trace");
  return false;
}

Result<bool> TraceReplayAdapter::jump_to(std::size_t index) {
  if (state_ != SessionState::Stopped || !log_.seek(index)) {
    return make_error<bool>(Status::InvalidInput, "trace.empty_trace",
                            "no recorded trace steps to jump within");
  }
  update_stop(log_.cursor() == 0 ? StopReason::Entrypoint : StopReason::SingleStep,
              "trace jumped to step " + format_u64(log_.cursor()));
  return true;
}

Result<Breakpoint> TraceReplayAdapter::set_breakpoint(std::uint64_t address) {
  for (const Breakpoint& bp : breakpoints_) {
    if (bp.address == address) {
      return bp;
    }
  }
  Breakpoint bp;
  bp.id = next_bp_id_++;
  bp.address = address;
  bp.enabled = true;
  breakpoints_.push_back(bp);
  return bp;
}

Result<bool> TraceReplayAdapter::remove_breakpoint(std::uint64_t id_or_address) {
  auto by_id =
      std::find_if(breakpoints_.begin(), breakpoints_.end(),
                   [id_or_address](const Breakpoint& bp) { return bp.id == id_or_address; });
  if (by_id != breakpoints_.end()) {
    breakpoints_.erase(by_id);
    return true;
  }
  auto by_addr =
      std::find_if(breakpoints_.begin(), breakpoints_.end(),
                   [id_or_address](const Breakpoint& bp) { return bp.address == id_or_address; });
  if (by_addr != breakpoints_.end()) {
    breakpoints_.erase(by_addr);
    return true;
  }
  return make_error<bool>(Status::InvalidInput, "debug.breakpoint_not_found",
                          "no trace breakpoint matches the given id or address");
}

Result<std::vector<std::byte>> TraceReplayAdapter::read_memory(std::uint64_t address,
                                                               std::size_t size) {
  if (size == 0) {
    return std::vector<std::byte>{};
  }
  if (size > kMaxReplayReadBytes) {
    return make_error<std::vector<std::byte>>(Status::ResourceLimit, "trace.read_too_large",
                                              "trace memory read exceeds 16 MiB cap");
  }
  if (static_cast<std::uint64_t>(size - 1) > std::numeric_limits<std::uint64_t>::max() - address) {
    return make_error<std::vector<std::byte>>(Status::InvalidInput, "trace.read_address_overflow",
                                              "trace memory read wraps past UINT64_MAX");
  }
  const auto mem = log_.empty() ? initial_memory_ : log_.memory_at(log_.cursor(), initial_memory_);
  std::vector<std::byte> out;
  out.reserve(size);
  for (std::size_t i = 0; i < size; ++i) {
    const auto it = mem.find(address + i);
    if (it == mem.end()) {
      return make_error<std::vector<std::byte>>(
          Status::InvalidInput, "trace.memory_unrecorded",
          "address " + format_hex(address + i) + " is not recorded at the current trace step");
    }
    out.push_back(static_cast<std::byte>(it->second));
  }
  return out;
}

Result<std::size_t> TraceReplayAdapter::write_memory(std::uint64_t, std::span<const std::byte>) {
  return make_error<std::size_t>(Status::Unsupported, "trace.replay_read_only",
                                 "trace replay adapter is read-only");
}

std::uint8_t trace_register_width(std::string_view name) noexcept {
  if (name == "eax" || name == "ebx" || name == "ecx" || name == "edx" || name == "esi" ||
      name == "edi" || name == "ebp" || name == "esp" || name == "eip" || name == "eflags" ||
      name == "wsp") {
    return 4;
  }
  if (name.size() >= 2 && name[0] == 'w' &&
      std::all_of(name.begin() + 1, name.end(), [](char c) { return c >= '0' && c <= '9'; })) {
    return 4;
  }
  if (name.size() >= 3 && name[0] == 'r' && name.back() == 'd' &&
      std::all_of(name.begin() + 1, name.end() - 1, [](char c) { return c >= '0' && c <= '9'; })) {
    return 4;
  }
  return 8;
}

Result<std::vector<RegisterValue>> TraceReplayAdapter::read_registers() {
  std::vector<RegisterValue> out;
  if (log_.empty()) {
    return out;
  }
  const auto regs = log_.registers_at(log_.cursor());
  out.reserve(regs.size());
  for (const auto& [name, value] : regs) {
    out.push_back(RegisterValue{name, value, trace_register_width(name)});
  }
  return out;
}

Result<bool> TraceReplayAdapter::write_register(const std::string&, std::uint64_t) {
  return make_error<bool>(Status::Unsupported, "trace.replay_read_only",
                          "trace replay adapter is read-only");
}

Result<std::vector<StackFrame>> TraceReplayAdapter::call_stack() {
  std::vector<StackFrame> frames;
  if (const TraceStep* step = log_.current()) {
    StackFrame frame;
    frame.index = 0;
    frame.instruction_pointer = step->pc;
    frame.static_address = translator_.runtime_to_static(step->pc);
    frames.push_back(std::move(frame));
  }
  return frames;
}

Result<std::vector<DebugThread>> TraceReplayAdapter::threads() {
  std::vector<DebugThread> out;
  if (const TraceStep* step = log_.current()) {
    DebugThread thread;
    thread.id = step->thread_id;
    thread.name = "trace-" + format_u64(step->thread_id);
    thread.is_current = true;
    thread.stop_reason = last_stop_.reason;
    out.push_back(std::move(thread));
  }
  return out;
}

Result<std::vector<DebugModule>> TraceReplayAdapter::modules() {
  return std::vector<DebugModule>{};
}

Result<StopInfo> TraceReplayAdapter::poll_events() {
  return last_stop_;
}

SessionState TraceReplayAdapter::state() const noexcept {
  return state_;
}

const AddressTranslator& TraceReplayAdapter::address_translator() const noexcept {
  return translator_;
}

}  // namespace donkey::debug
