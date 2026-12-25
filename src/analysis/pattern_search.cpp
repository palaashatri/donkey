#include "donkey/analysis/pattern_search.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::size_t kByteCancelMask = 0xfffU;
constexpr std::size_t kInstrCancelMask = 0xffU;

std::optional<std::uint8_t> hex_digit(char c) noexcept {
  if (c >= '0' && c <= '9') {
    return static_cast<std::uint8_t>(c - '0');
  }
  if (c >= 'a' && c <= 'f') {
    return static_cast<std::uint8_t>(10 + (c - 'a'));
  }
  if (c >= 'A' && c <= 'F') {
    return static_cast<std::uint8_t>(10 + (c - 'A'));
  }
  return std::nullopt;
}

std::optional<std::uint8_t> hex_byte(char hi, char lo) noexcept {
  const auto h = hex_digit(hi);
  const auto l = hex_digit(lo);
  if (!h || !l) {
    return std::nullopt;
  }
  return static_cast<std::uint8_t>((*h << 4U) | *l);
}

char lower_hex(unsigned nibble) noexcept {
  static constexpr char kHex[] = "0123456789abcdef";
  return kHex[nibble & 0xFU];
}

void append_hex_byte(std::string& out, std::uint8_t value) {
  out += lower_hex(value >> 4U);
  out += lower_hex(value & 0xFU);
}

bool is_space(char c) noexcept {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool validate_pattern(const MaskedPattern& pattern, std::size_t max_pattern_bytes,
                      std::string& error_out) {
  if (pattern.empty()) {
    error_out = "pattern must not be empty";
    return false;
  }
  if (pattern.bytes.size() > max_pattern_bytes) {
    error_out = "pattern exceeds max_pattern_bytes";
    return false;
  }
  if (!pattern.has_fixed_bits()) {
    error_out = "pattern must contain at least one fixed bit";
    return false;
  }
  return true;
}

bool is_x86_legacy_prefix(std::uint8_t b) noexcept {
  switch (b) {
    case 0xF0:
    case 0xF2:
    case 0xF3:
    case 0x2E:
    case 0x36:
    case 0x3E:
    case 0x26:
    case 0x64:
    case 0x65:
    case 0x66:
    case 0x67:
      return true;
    default:
      return false;
  }
}

std::size_t x86_opcode_offset(const Instruction& instr, bool is_64bit) noexcept {
  std::size_t idx = 0;
  while (idx < instr.length && is_x86_legacy_prefix(instr.bytes[idx])) {
    ++idx;
  }
  if (is_64bit && idx < instr.length && instr.bytes[idx] >= 0x40U && instr.bytes[idx] <= 0x4FU) {
    ++idx;
  }
  return idx < instr.length ? idx : 0U;
}

bool matches_le_signed_or_unsigned(const Instruction& instr, std::size_t start, std::size_t width,
                                   std::int64_t expected) noexcept {
  std::uint64_t raw = 0;
  for (std::size_t i = 0; i < width; ++i) {
    raw |= static_cast<std::uint64_t>(instr.bytes[start + i]) << (8U * i);
  }
  const std::uint64_t expected_u = static_cast<std::uint64_t>(expected);
  if (width == 8U) {
    return raw == expected_u;
  }
  const std::uint64_t mask = (std::uint64_t{1} << (8U * width)) - 1U;
  if (raw != (expected_u & mask)) {
    return false;
  }
  if (expected_u == raw) {
    return true;
  }
  const unsigned shift = static_cast<unsigned>(64U - 8U * width);
  const std::int64_t sign_ext = static_cast<std::int64_t>(raw << shift) >> shift;
  return sign_ext == expected;
}

void mask_range(std::vector<MaskedByte>& out, std::size_t base, std::size_t start,
                std::size_t count) {
  for (std::size_t i = 0; i < count; ++i) {
    out[base + start + i] = MaskedByte{0, 0};
  }
}

void mask_x86_instruction(const Instruction& instr, bool is_64bit,
                          const InstructionMaskOptions& options, std::vector<MaskedByte>& out,
                          std::size_t base) {
  const std::size_t len = instr.length;
  const std::size_t op_off = x86_opcode_offset(instr, is_64bit);
  const std::uint8_t op0 = instr.bytes[op_off];
  bool branch_masked = false;

  if (options.mask_branch_targets && instr.direct_target.has_value()) {
    const std::size_t rem = len - op_off;
    if (rem == 2U && (op0 == 0xEBU || (op0 >= 0x70U && op0 <= 0x7FU) ||
                      (op0 >= 0xE0U && op0 <= 0xE3U))) {
      mask_range(out, base, op_off + 1U, 1U);
      branch_masked = true;
    } else if (rem >= 5U && (op0 == 0xE8U || op0 == 0xE9U)) {
      mask_range(out, base, len - 4U, 4U);
      branch_masked = true;
    } else if (rem >= 6U && op0 == 0x0FU && (instr.bytes[op_off + 1U] & 0xF0U) == 0x80U) {
      mask_range(out, base, len - 4U, 4U);
      branch_masked = true;
    }
  }
  if (branch_masked) {
    return;
  }

  std::size_t tail_end = len;
  if (options.mask_immediates) {
    for (auto it = instr.structured_operands.rbegin(); it != instr.structured_operands.rend();
         ++it) {
      if (it->kind != OperandKind::Immediate) {
        continue;
      }
      bool masked = false;
      for (const std::size_t width : {8U, 4U, 2U, 1U}) {
        if (tail_end <= op_off + width) {
          continue;
        }
        if (matches_le_signed_or_unsigned(instr, tail_end - width, width, it->immediate)) {
          mask_range(out, base, tail_end - width, width);
          tail_end -= width;
          masked = true;
          break;
        }
      }
      if (masked) {
        break;
      }
    }
  }

  if (options.mask_memory_displacements) {
    for (const Operand& op : instr.structured_operands) {
      if (op.kind != OperandKind::Memory) {
        continue;
      }
      if (is_64bit && op.memory.base == "rip") {
        if (tail_end >= op_off + 5U) {
          mask_range(out, base, tail_end - 4U, 4U);
        }
        break;
      }
      if (op.memory.displacement == 0) {
        continue;
      }
      const std::int64_t disp = op.memory.displacement;
      if (tail_end >= op_off + 5U && disp >= std::numeric_limits<std::int32_t>::min() &&
          disp <= std::numeric_limits<std::int32_t>::max() &&
          matches_le_signed_or_unsigned(instr, tail_end - 4U, 4U, disp)) {
        mask_range(out, base, tail_end - 4U, 4U);
        break;
      }
      if (tail_end >= op_off + 2U && disp >= std::numeric_limits<std::int8_t>::min() &&
          disp <= std::numeric_limits<std::int8_t>::max() &&
          matches_le_signed_or_unsigned(instr, tail_end - 1U, 1U, disp)) {
        mask_range(out, base, tail_end - 1U, 1U);
        break;
      }
    }
  }
}

void mask_aarch64_instruction(const Instruction& instr, const InstructionMaskOptions& options,
                              std::vector<MaskedByte>& out, std::size_t base) {
  if (instr.length != 4U) {
    return;
  }
  const std::uint32_t w = static_cast<std::uint32_t>(instr.bytes[0]) |
                          (static_cast<std::uint32_t>(instr.bytes[1]) << 8U) |
                          (static_cast<std::uint32_t>(instr.bytes[2]) << 16U) |
                          (static_cast<std::uint32_t>(instr.bytes[3]) << 24U);
  std::uint32_t bitmask = 0xFFFFFFFFU;

  if (options.mask_branch_targets) {
    if ((w & 0x7C000000U) == 0x14000000U) {
      bitmask &= ~0x03FFFFFFU;  // b / bl imm26
    } else if ((w & 0xFF000010U) == 0x54000000U) {
      bitmask &= ~0x00FFFFE0U;  // b.cond imm19
    } else if ((w & 0x7E000000U) == 0x34000000U) {
      bitmask &= ~0x00FFFFE0U;  // cbz / cbnz imm19
    } else if ((w & 0x7E000000U) == 0x36000000U) {
      bitmask &= ~0x0007FFE0U;  // tbz / tbnz imm14
    }
  }

  if (options.mask_memory_displacements) {
    if ((w & 0x1F000000U) == 0x10000000U) {
      bitmask &= ~0x60FFFFE0U;  // adr / adrp immlo:immhi
    } else if ((w & 0x3B000000U) == 0x18000000U) {
      bitmask &= ~0x00FFFFE0U;  // ldr literal imm19
    } else if ((w & 0x3B000000U) == 0x39000000U) {
      bitmask &= ~0x003FFC00U;  // ldr / str unsigned imm12
    }
  }

  if (options.mask_immediates) {
    if ((w & 0x1F800000U) == 0x11000000U) {
      bitmask &= ~0x003FFC00U;  // add / adds / sub / subs imm12
    } else if ((w & 0x1F800000U) == 0x12800000U) {
      bitmask &= ~0x001FFFE0U;  // movz / movn / movk imm16
    }
  }

  for (std::size_t i = 0; i < 4U; ++i) {
    const std::uint8_t m = static_cast<std::uint8_t>((bitmask >> (8U * i)) & 0xFFU);
    out[base + i] = MaskedByte{static_cast<std::uint8_t>(instr.bytes[i] & m), m};
  }
}

}  // namespace

bool MaskedPattern::has_fixed_bits() const noexcept {
  for (const MaskedByte& byte : bytes) {
    if (byte.mask != 0U) {
      return true;
    }
  }
  return false;
}

Result<MaskedPattern> parse_masked_pattern(std::string_view text, std::size_t max_pattern_bytes) {
  MaskedPattern pattern;
  std::size_t pos = 0;
  while (pos < text.size()) {
    while (pos < text.size() && is_space(text[pos])) {
      ++pos;
    }
    if (pos >= text.size()) {
      break;
    }
    const std::size_t start = pos;
    while (pos < text.size() && !is_space(text[pos])) {
      ++pos;
    }
    const std::string_view token = text.substr(start, pos - start);
    if (pattern.bytes.size() >= max_pattern_bytes) {
      return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                       "pattern exceeds max_pattern_bytes",
                                       static_cast<std::uint64_t>(start));
    }
    if (token.size() == 2U) {
      if (token == "??") {
        pattern.bytes.push_back(MaskedByte{0, 0});
      } else if (token[0] == '?') {
        const auto lo = hex_digit(token[1]);
        if (!lo) {
          return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                           "invalid nibble wildcard token",
                                           static_cast<std::uint64_t>(start));
        }
        pattern.bytes.push_back(MaskedByte{*lo, 0x0FU});
      } else if (token[1] == '?') {
        const auto hi = hex_digit(token[0]);
        if (!hi) {
          return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                           "invalid nibble wildcard token",
                                           static_cast<std::uint64_t>(start));
        }
        pattern.bytes.push_back(MaskedByte{static_cast<std::uint8_t>(*hi << 4U), 0xF0U});
      } else {
        const auto val = hex_byte(token[0], token[1]);
        if (!val) {
          return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                           "invalid hex byte token",
                                           static_cast<std::uint64_t>(start));
        }
        pattern.bytes.push_back(MaskedByte{*val, 0xFFU});
      }
    } else if (token.size() == 5U && token[2] == '/') {
      const auto val = hex_byte(token[0], token[1]);
      const auto mask = hex_byte(token[3], token[4]);
      if (!val || !mask) {
        return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                         "invalid bitmask token (expected vv/mm)",
                                         static_cast<std::uint64_t>(start));
      }
      pattern.bytes.push_back(MaskedByte{static_cast<std::uint8_t>(*val & *mask), *mask});
    } else {
      return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                       "malformed pattern token",
                                       static_cast<std::uint64_t>(start));
    }
  }

  std::string error;
  if (!validate_pattern(pattern, max_pattern_bytes, error)) {
    return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern", std::move(error));
  }
  return pattern;
}

std::string format_masked_pattern(const MaskedPattern& pattern) {
  std::string out;
  for (std::size_t i = 0; i < pattern.bytes.size(); ++i) {
    if (i != 0U) {
      out += ' ';
    }
    const std::uint8_t m = pattern.bytes[i].mask;
    const std::uint8_t v = static_cast<std::uint8_t>(pattern.bytes[i].value & m);
    if (m == 0xFFU) {
      append_hex_byte(out, v);
    } else if (m == 0x00U) {
      out += "??";
    } else if (m == 0x0FU) {
      out += '?';
      out += lower_hex(v);
    } else if (m == 0xF0U) {
      out += lower_hex(v >> 4U);
      out += '?';
    } else {
      append_hex_byte(out, v);
      out += '/';
      append_hex_byte(out, m);
    }
  }
  return out;
}

Result<MaskedPattern> build_masked_instruction_pattern(Architecture architecture,
                                                       std::span<const Instruction> instructions,
                                                       const InstructionMaskOptions& options) {
  if (instructions.empty()) {
    return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                     "instruction sequence must not be empty");
  }
  MaskedPattern pattern;
  for (const Instruction& instr : instructions) {
    if (instr.length == 0U || instr.length > instr.bytes.size()) {
      return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                       "instruction length is invalid", instr.address);
    }
    const std::size_t base = pattern.bytes.size();
    for (std::size_t i = 0; i < instr.length; ++i) {
      pattern.bytes.push_back(MaskedByte{instr.bytes[i], 0xFFU});
    }
    if (architecture == Architecture::X86_64 || architecture == Architecture::X86) {
      mask_x86_instruction(instr, architecture == Architecture::X86_64, options, pattern.bytes,
                           base);
    } else if (architecture == Architecture::AArch64) {
      mask_aarch64_instruction(instr, options, pattern.bytes, base);
    }
  }
  if (!pattern.has_fixed_bits()) {
    return make_error<MaskedPattern>(Status::InvalidInput, "search.pattern",
                                     "masked pattern has no fixed bits left");
  }
  return pattern;
}

Result<PatternSearchHits> search_masked_pattern(const BinaryImage& image,
                                                std::span<const std::byte> file,
                                                const MaskedPattern& pattern,
                                                const PatternSearchOptions& options) {
  if (options.cancellation_token.is_cancelled()) {
    return make_error<PatternSearchHits>(Status::Cancelled, "search.cancelled",
                                         "masked pattern search cancelled");
  }
  std::string error;
  if (!validate_pattern(pattern, options.max_pattern_bytes, error)) {
    return make_error<PatternSearchHits>(Status::InvalidInput, "search.pattern", std::move(error));
  }

  PatternSearchHits hits;
  const std::size_t pat_len = pattern.bytes.size();
  std::vector<const Section*> sections;
  for (const Section& section : image.sections) {
    if (!section.has_file_data) {
      continue;
    }
    if (options.executable_only && !section.executable) {
      continue;
    }
    sections.push_back(&section);
  }
  std::sort(sections.begin(), sections.end(),
            [](const Section* a, const Section* b) { return a->address < b->address; });

  for (const Section* section : sections) {
    if (!checked::in_range(section->file_offset, section->file_size, file.size())) {
      continue;
    }
    if (section->file_size < pat_len) {
      continue;
    }
    const std::size_t last = static_cast<std::size_t>(section->file_size - pat_len);
    const std::byte* data = file.data() + section->file_offset;
    for (std::size_t offset = 0; offset <= last; ++offset) {
      if ((offset & kByteCancelMask) == 0U && options.cancellation_token.is_cancelled()) {
        return make_error<PatternSearchHits>(Status::Cancelled, "search.cancelled",
                                             "masked pattern search cancelled");
      }
      bool match = true;
      for (std::size_t j = 0; j < pat_len; ++j) {
        const std::uint8_t byte = static_cast<std::uint8_t>(data[offset + j]);
        const MaskedByte& pat = pattern.bytes[j];
        if ((byte & pat.mask) != (pat.value & pat.mask)) {
          match = false;
          break;
        }
      }
      if (!match) {
        continue;
      }
      std::uint64_t hit_va = 0;
      if (checked::add_overflow(section->address, offset, hit_va)) {
        continue;
      }
      if (hits.addresses.size() >= options.max_hits) {
        hits.truncated = true;
        std::sort(hits.addresses.begin(), hits.addresses.end());
        hits.addresses.erase(std::unique(hits.addresses.begin(), hits.addresses.end()),
                             hits.addresses.end());
        return hits;
      }
      hits.addresses.push_back(hit_va);
    }
  }

  std::sort(hits.addresses.begin(), hits.addresses.end());
  hits.addresses.erase(std::unique(hits.addresses.begin(), hits.addresses.end()),
                       hits.addresses.end());
  return hits;
}

Result<PatternSearchHits> search_instruction_sequence(std::span<const Instruction> instructions,
                                                      const MaskedPattern& pattern,
                                                      const PatternSearchOptions& options) {
  if (options.cancellation_token.is_cancelled()) {
    return make_error<PatternSearchHits>(Status::Cancelled, "search.cancelled",
                                         "instruction sequence search cancelled");
  }
  std::string error;
  if (!validate_pattern(pattern, options.max_pattern_bytes, error)) {
    return make_error<PatternSearchHits>(Status::InvalidInput, "search.pattern", std::move(error));
  }

  PatternSearchHits hits;
  const std::size_t pat_len = pattern.bytes.size();
  for (std::size_t i = 0; i < instructions.size(); ++i) {
    if ((i & kInstrCancelMask) == 0U && options.cancellation_token.is_cancelled()) {
      return make_error<PatternSearchHits>(Status::Cancelled, "search.cancelled",
                                           "instruction sequence search cancelled");
    }
    std::size_t matched = 0;
    std::uint64_t expected_next = instructions[i].address;
    bool ok = true;
    for (std::size_t j = i; j < instructions.size() && matched < pat_len; ++j) {
      const Instruction& instr = instructions[j];
      if (instr.address != expected_next || instr.length == 0U ||
          instr.length > instr.bytes.size()) {
        ok = false;
        break;
      }
      for (std::size_t k = 0; k < instr.length && matched < pat_len; ++k) {
        const MaskedByte& pat = pattern.bytes[matched];
        if ((instr.bytes[k] & pat.mask) != (pat.value & pat.mask)) {
          ok = false;
          break;
        }
        ++matched;
      }
      if (!ok) {
        break;
      }
      if (checked::add_overflow(instr.address, instr.length, expected_next)) {
        ok = (matched == pat_len);
        break;
      }
    }
    if (ok && matched == pat_len) {
      if (hits.addresses.size() >= options.max_hits) {
        hits.truncated = true;
        return hits;
      }
      hits.addresses.push_back(instructions[i].address);
    }
  }
  return hits;
}

}  // namespace donkey
