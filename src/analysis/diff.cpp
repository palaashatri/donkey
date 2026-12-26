#include "donkey/analysis/diff.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "donkey/analysis/signatures.h"

namespace donkey {
namespace {

constexpr std::uint64_t kMaxFunctionBytes = 16U * 1024U * 1024U;  // the G09 signature cap
constexpr std::size_t kMaxFunctions = 1000000;
constexpr std::size_t kMaxStageCPairsPerGroup = 16384;
/// Total Stage C candidate evaluations (the `is_candidate` calls) across every round. The
/// worklist below only rescans groups a pairing can affect, so a call chain costs about one
/// group scan per link; this budget is the backstop for pathological graphs (dense groups
/// dirtied repeatedly). When it is exhausted Stage C stops, the remaining Stage C candidates
/// stay unpaired (added/removed) and the result is marked partial: never a guess, never a hang.
constexpr std::size_t kMaxStageCEvaluations = 8000000;

bool is_x86(Architecture architecture) noexcept {
  return architecture == Architecture::X86 || architecture == Architecture::X86_64;
}

bool is_branch(InstructionClass classification) noexcept {
  return classification == InstructionClass::Call || classification == InstructionClass::Jump ||
         classification == InstructionClass::ConditionalJump;
}

bool mapped_address(const BinaryImage& image, std::uint64_t value) noexcept {
  return image.section_for_va(value) != nullptr;
}

/// The bytes of `[address, address + size)` in `file`, or nothing when the extent is not
/// file-backed contiguously (a truncated image, or bytes past the mapped section).
std::optional<std::span<const std::byte>> function_bytes(const BinaryImage& image,
                                                         std::span<const std::byte> file,
                                                         std::uint64_t address,
                                                         std::uint64_t size) noexcept {
  if (size == 0) {
    return std::nullopt;
  }
  const FileLocation* location = nullptr;
  FileLocation found;
  if (const std::optional<FileLocation> candidate = file_location_of(image, address)) {
    found = *candidate;
    location = &found;
  }
  if (location == nullptr) {
    if (size - 1 > std::numeric_limits<std::uint64_t>::max() - address) {
      return std::nullopt;
    }
    auto offset = image.va_to_file_offset(address);
    auto last = image.va_to_file_offset(address + size - 1);
    if (!offset || !last || offset.value() > file.size() || size > file.size() - offset.value() ||
        last.value() != offset.value() + size - 1) {
      return std::nullopt;
    }
    return file.subspan(static_cast<std::size_t>(offset.value()), static_cast<std::size_t>(size));
  }
  if (location->remaining < size || location->offset > file.size() ||
      size > file.size() - location->offset) {
    return std::nullopt;
  }
  return file.subspan(static_cast<std::size_t>(location->offset), static_cast<std::size_t>(size));
}

/// Whether the decoder gave structured detail for this instruction. A zero-operand instruction
/// (`ret`, `nop`) legitimately has no structured operands and empty operand text; an instruction
/// with operand text but no structured operands is the one that lacks detail.
bool has_structured_detail(const Instruction& instruction) noexcept {
  return !instruction.structured_operands.empty() || instruction.operands.empty();
}

bool inside_extent(const Instruction& instruction, std::uint64_t begin,
                   std::uint64_t end) noexcept {
  return instruction.length != 0 && instruction.address >= begin && instruction.address <= end &&
         static_cast<std::uint64_t>(instruction.length) <= end - instruction.address;
}

std::vector<SignatureWildcard> merge_wildcards(std::vector<SignatureWildcard> wildcards) {
  std::sort(wildcards.begin(), wildcards.end(),
            [](const SignatureWildcard& a, const SignatureWildcard& b) {
              return a.offset != b.offset ? a.offset < b.offset : a.length < b.length;
            });
  std::vector<SignatureWildcard> merged;
  for (const SignatureWildcard& span : wildcards) {
    if (span.length == 0) {
      continue;
    }
    if (!merged.empty()) {
      SignatureWildcard& last = merged.back();
      const std::uint64_t last_end = static_cast<std::uint64_t>(last.offset) + last.length;
      if (span.offset <= last_end) {
        const std::uint64_t span_end = static_cast<std::uint64_t>(span.offset) + span.length;
        if (span_end > last_end) {
          last.length = static_cast<std::uint32_t>(span_end - last.offset);
        }
        continue;
      }
    }
    merged.push_back(span);
  }
  return merged;
}

/// The trailing `width` encoded bytes of an instruction as a little-endian unsigned value, or
/// nothing when the instruction is too short.
std::optional<std::uint64_t> trailing_unsigned(const Instruction& instruction,
                                               std::uint32_t width) noexcept {
  if (width == 0 || width > instruction.length || width > instruction.bytes.size()) {
    return std::nullopt;
  }
  std::uint64_t value = 0;
  const std::size_t at = instruction.length - width;
  for (std::uint32_t i = 0; i < width; ++i) {
    value |= static_cast<std::uint64_t>(instruction.bytes[at + i]) << (8U * i);
  }
  return value;
}

/// The encoding width (1 or 4) of a direct branch/call relative immediate, proven by checking
/// that the trailing bytes, sign-extended from the end of the instruction, land exactly on the
/// decoded target. Capstone reports the operand size of a branch immediate as 8 on x86-64, so
/// the operand size cannot be trusted for this.
std::optional<std::uint32_t> branch_encoding_width(const Instruction& instruction) noexcept {
  if (!instruction.direct_target.has_value()) {
    return std::nullopt;
  }
  const std::uint64_t target = *instruction.direct_target;
  const std::uint64_t end = instruction.address + instruction.length;
  if (instruction.length == 2) {
    const auto raw = trailing_unsigned(instruction, 1);
    if (!raw) {
      return std::nullopt;
    }
    const auto offset =
        *raw < 128 ? static_cast<std::int64_t>(*raw) : static_cast<std::int64_t>(*raw) - 256;
    if (end + static_cast<std::uint64_t>(offset) == target) {
      return 1;
    }
    return std::nullopt;
  }
  if (instruction.length >= 5) {
    const auto raw = trailing_unsigned(instruction, 4);
    if (!raw) {
      return std::nullopt;
    }
    const auto offset = *raw < 0x80000000ULL ? static_cast<std::int64_t>(*raw)
                                             : static_cast<std::int64_t>(*raw) - 0x100000000LL;
    if (end + static_cast<std::uint64_t>(offset) == target) {
      return 4;
    }
  }
  return std::nullopt;
}

/// The encoding width of a trailing `mov`/`movabs` immediate (4 for a sign-extended imm32, 8 for
/// a movabs imm64), proven against the operand value the decoder reported.
std::optional<std::uint32_t> mov_encoding_width(const Instruction& instruction,
                                                const Operand& operand) noexcept {
  const auto encoded = trailing_unsigned(instruction, 8 <= instruction.length ? 8 : 0);
  if (operand.size == 8 && encoded && *encoded == static_cast<std::uint64_t>(operand.immediate)) {
    return 8;
  }
  if (operand.size == 4 || operand.size == 8) {
    const auto raw = trailing_unsigned(instruction, 4);
    if (raw) {
      const auto offset = *raw < 0x80000000ULL ? static_cast<std::int64_t>(*raw)
                                               : static_cast<std::int64_t>(*raw) - 0x100000000LL;
      if (offset == operand.immediate) {
        return 4;
      }
    }
  }
  return std::nullopt;
}

/// Wildcards for stage A, or nothing when the function holds an address-valued operand in a form
/// that is not provable (the whole function is then skipped in stage A, never partly masked).
/// Only x86 forms are masked: a direct branch/call trailing immediate of width 1 or 4, a
/// RIP-relative displacement (the trailing 4 bytes, with no immediate after it), and a trailing
/// `mov`/`movabs` immediate of width 4 or 8 whose value is a mapped address. Every other
/// architecture uses an empty mask (exact bytes): on AArch64 no address field is byte-aligned.
std::optional<std::vector<SignatureWildcard>> stage_a_wildcards(
    const BinaryImage& image, Architecture architecture, std::uint64_t begin, std::uint64_t end,
    const std::vector<const Instruction*>& instructions) {
  if (!is_x86(architecture)) {
    return std::vector<SignatureWildcard>{};
  }
  const std::uint64_t size = end - begin;
  std::vector<SignatureWildcard> wildcards;
  const auto mask_trailing = [&wildcards, begin, size](const Instruction& instruction,
                                                       std::uint32_t width) {
    const std::uint64_t at = instruction.address - begin;
    if (width == 0 || width > instruction.length || at > size ||
        static_cast<std::uint64_t>(instruction.length) - width > size - at) {
      return false;
    }
    wildcards.push_back(
        SignatureWildcard{static_cast<std::uint32_t>(at + instruction.length - width), width});
    return true;
  };
  for (const Instruction* instruction : instructions) {
    if (!inside_extent(*instruction, begin, end) || !has_structured_detail(*instruction)) {
      return std::nullopt;
    }
    const std::vector<Operand>& operands = instruction->structured_operands;
    bool target_masked = false;
    for (std::size_t i = 0; i < operands.size(); ++i) {
      const Operand& operand = operands[i];
      if (operand.kind == OperandKind::Memory) {
        const MemoryOperand& memory = operand.memory;
        if (!memory.segment.empty()) {
          continue;  // a TLS offset, never an address
        }
        if (memory.base == "rip") {
          const bool immediate_after = std::any_of(
              operands.begin() + static_cast<std::ptrdiff_t>(i + 1), operands.end(),
              [](const Operand& other) { return other.kind == OperandKind::Immediate; });
          if (immediate_after || !mask_trailing(*instruction, 4)) {
            return std::nullopt;
          }
          continue;
        }
        if (memory.base.empty() && memory.index.empty()) {
          return std::nullopt;  // an absolute memory operand
        }
        if (memory.base.empty() &&
            mapped_address(image, static_cast<std::uint64_t>(memory.displacement))) {
          return std::nullopt;  // an absolute component with no base register
        }
        continue;
      }
      if (operand.kind != OperandKind::Immediate) {
        continue;
      }
      const bool is_last = i + 1 == operands.size();
      const auto value = static_cast<std::uint64_t>(operand.immediate);
      if (is_branch(instruction->classification) && instruction->direct_target.has_value() &&
          i == 0 && value == *instruction->direct_target) {
        const std::optional<std::uint32_t> width = branch_encoding_width(*instruction);
        if (!width || !mask_trailing(*instruction, *width)) {
          return std::nullopt;
        }
        target_masked = true;
        continue;
      }
      if (!is_last) {
        if (mapped_address(image, value)) {
          return std::nullopt;
        }
        continue;
      }
      if (mapped_address(image, value) &&
          (instruction->mnemonic == "mov" || instruction->mnemonic == "movabs")) {
        if (const std::optional<std::uint32_t> width = mov_encoding_width(*instruction, operand)) {
          (void)mask_trailing(*instruction, *width);
        }
      }
    }
    if (is_branch(instruction->classification) && instruction->direct_target.has_value() &&
        !target_masked && !operands.empty()) {
      // The decoder reports a direct target only through operand 0 on x86 (see decode.cpp);
      // reaching here means operand 0 was not that immediate, so the form is not provable here.
      return std::nullopt;
    }
  }
  return merge_wildcards(std::move(wildcards));
}

/// The fingerprint token for an address-valued immediate, or nothing when the operand is not
/// one. A target outside the function extent is the token `addr` (relocation moves it, and two
/// builds of the same function differ there legitimately). A target inside the extent is
/// `addr@<offset from the function start>`: that offset is relocation-invariant, and functions
/// whose internal branch or call target differs (a different basic block, a different internal
/// callee) must not fingerprint alike.
std::optional<std::string> address_token(const BinaryImage& image, Architecture architecture,
                                         const Instruction& instruction, const Operand& operand,
                                         std::size_t index, std::size_t operand_count,
                                         std::uint64_t begin, std::uint64_t end) noexcept {
  const auto value = static_cast<std::uint64_t>(operand.immediate);
  const auto token_for = [begin, end](std::uint64_t target) {
    if (target >= begin && target < end) {
      return std::string("addr@") + std::to_string(target - begin);
    }
    return std::string("addr");
  };
  if (is_branch(instruction.classification) && instruction.direct_target.has_value() &&
      value == *instruction.direct_target) {
    return token_for(value);
  }
  const bool is_last = index + 1 == operand_count;
  if (is_last && mapped_address(image, value) &&
      (instruction.mnemonic == "mov" || instruction.mnemonic == "movabs")) {
    return token_for(value);
  }
  if (architecture == Architecture::AArch64 && mapped_address(image, value) &&
      (instruction.mnemonic == "adr" || instruction.mnemonic == "adrp" ||
       (instruction.mnemonic == "ldr" && is_last))) {
    return token_for(value);
  }
  return std::nullopt;
}

/// The canonical instruction fingerprint of stage B, or nothing when any instruction in the
/// extent lacks structured operands. Address-carrying positions become `addr` (external
/// target) or `addr@<offset>` (target inside the extent, offset from the function start);
/// every other immediate and displacement keeps its exact value.
std::optional<std::string> instruction_fingerprint(
    const BinaryImage& image, Architecture architecture, std::uint64_t begin, std::uint64_t end,
    const std::vector<const Instruction*>& instructions) {
  if (instructions.empty()) {
    return std::nullopt;
  }
  std::string out;
  for (const Instruction* instruction : instructions) {
    if (!inside_extent(*instruction, begin, end) || !has_structured_detail(*instruction)) {
      return std::nullopt;
    }
    out += instruction->mnemonic;
    out.push_back('\x1f');
    out += std::to_string(static_cast<unsigned>(instruction->classification));
    const std::vector<Operand>& operands = instruction->structured_operands;
    for (std::size_t i = 0; i < operands.size(); ++i) {
      const Operand& operand = operands[i];
      out.push_back('\x1e');
      out += std::to_string(static_cast<unsigned>(operand.kind));
      out.push_back(':');
      out += operand.reg;
      out.push_back(':');
      out += std::to_string(static_cast<unsigned>(operand.size));
      out.push_back(':');
      out += std::to_string(static_cast<unsigned>(operand.shift));
      out.push_back(':');
      out += std::to_string(static_cast<unsigned>(operand.shift_amount));
      out.push_back(':');
      out += operand.shift_register;
      out.push_back(':');
      out += std::to_string(static_cast<unsigned>(operand.extend));
      if (operand.kind == OperandKind::Memory) {
        const MemoryOperand& memory = operand.memory;
        out.push_back(':');
        out += memory.base;
        out.push_back(':');
        out += memory.index;
        out.push_back(':');
        out += std::to_string(memory.scale);
        out.push_back(':');
        out += std::to_string(static_cast<unsigned>(memory.size));
        out.push_back(':');
        out += memory.segment;
        out.push_back(':');
        out += memory.writeback ? "1" : "0";
        out.push_back(':');
        out += memory.post_index ? "1" : "0";
        out.push_back(':');
        if (memory.base == "rip" && memory.segment.empty()) {
          // RIP-relative: the target is the next instruction plus the displacement. Inside
          // the extent it normalizes to its offset; outside it is the plain `addr` token.
          const std::int64_t target_offset =
              static_cast<std::int64_t>(instruction->address - begin) + instruction->length +
              memory.displacement;
          if (target_offset >= 0 && static_cast<std::uint64_t>(target_offset) < end - begin) {
            out += "addr@";
            out += std::to_string(static_cast<std::uint64_t>(target_offset));
          } else {
            out += "addr";
          }
        } else if (memory.segment.empty() && memory.base.empty() &&
                   mapped_address(image, static_cast<std::uint64_t>(memory.displacement))) {
          out += "addr";
        } else {
          out += std::to_string(memory.displacement);
        }
      } else if (operand.kind == OperandKind::Immediate) {
        out.push_back(':');
        if (const std::optional<std::string> token = address_token(
                image, architecture, *instruction, operand, i, operands.size(), begin, end)) {
          out += *token;
        } else {
          out += std::to_string(operand.immediate);
        }
      }
    }
    out.push_back('\x1d');
  }
  return out;
}

struct Entry {
  const Function* function = nullptr;
  std::uint64_t address = 0;
  std::uint64_t end = 0;
  std::string name;
  std::uint64_t size = 0;
  bool estimated = true;
  bool stub = false;
  bool thunk = false;
  bool eligible = false;
  std::span<const std::byte> bytes;
  std::vector<const Instruction*> instructions;
  std::optional<Signature> signature;
  std::optional<std::string> fingerprint;
  std::string cfg_key;  ///< stage C features: block/edge/class counts and the mnemonic multiset
  /// Targets inside this function's own extent, as (instruction offset, target offset) pairs
  /// from the function start, in instruction order. Stage A requires these to agree: the
  /// masked bytes alone cannot tell a branch to one internal block from a branch to another.
  std::vector<std::pair<std::uint64_t, std::uint64_t>> internal_targets;
  std::set<std::uint64_t> callers;
  std::set<std::uint64_t> callees;
  bool paired = false;
  bool ambiguous_terminal = false;
};

std::string cfg_feature_key(const Function& function,
                            std::span<const CfgEdge* const> edges_in_function,
                            const std::vector<const Instruction*>& instructions) {
  std::map<unsigned, std::uint64_t> edges;
  for (const CfgEdge* edge : edges_in_function) {
    ++edges[static_cast<unsigned>(edge->kind)];
  }
  std::map<unsigned, std::uint64_t> classes;
  std::map<std::string, std::uint64_t> mnemonics;
  for (const Instruction* instruction : instructions) {
    ++classes[static_cast<unsigned>(instruction->classification)];
    ++mnemonics[instruction->mnemonic];
  }
  std::string key = "blocks=" + std::to_string(function.block_count);
  key += ";edges=";
  for (const auto& [kind, count] : edges) {
    key += std::to_string(kind);
    key.push_back(':');
    key += std::to_string(count);
    key.push_back(',');
  }
  key += ";classes=";
  for (const auto& [kind, count] : classes) {
    key += std::to_string(kind);
    key.push_back(':');
    key += std::to_string(count);
    key.push_back(',');
  }
  key += ";mnemonics=";
  for (const auto& [mnemonic, count] : mnemonics) {
    key += std::to_string(count);
    key.push_back(':');
    key += mnemonic;
    key.push_back(',');
  }
  return key;
}

/// The in-extent targets of a function: direct branch/call targets, RIP-relative targets and
/// mapped `mov` immediates (plus the AArch64 address forms) that land inside
/// `[begin, end)`, each normalized to its offset from `begin`. External targets are not
/// recorded: relocation legitimately moves them between builds, so Stage A masks them and
/// two functions differing only in an external callee still report identical by masked hash.
std::vector<std::pair<std::uint64_t, std::uint64_t>> collect_internal_targets(
    Architecture architecture, std::uint64_t begin, std::uint64_t end,
    const std::vector<const Instruction*>& instructions) {
  std::vector<std::pair<std::uint64_t, std::uint64_t>> targets;
  const std::uint64_t size = end - begin;
  for (const Instruction* instruction : instructions) {
    if (!inside_extent(*instruction, begin, end) || !has_structured_detail(*instruction)) {
      continue;
    }
    const std::uint64_t offset = instruction->address - begin;
    const std::vector<Operand>& operands = instruction->structured_operands;
    const auto record = [&targets](std::uint64_t function_offset, std::uint64_t target) {
      targets.emplace_back(function_offset, target);
    };
    if (is_branch(instruction->classification) && instruction->direct_target.has_value() &&
        *instruction->direct_target >= begin && *instruction->direct_target < end) {
      record(offset, *instruction->direct_target - begin);
    }
    for (std::size_t i = 0; i < operands.size(); ++i) {
      const Operand& operand = operands[i];
      if (operand.kind == OperandKind::Memory) {
        const MemoryOperand& memory = operand.memory;
        if (memory.base == "rip" && memory.segment.empty()) {
          const std::int64_t target_offset =
              static_cast<std::int64_t>(offset) + instruction->length + memory.displacement;
          if (target_offset >= 0 && static_cast<std::uint64_t>(target_offset) < size) {
            record(offset, static_cast<std::uint64_t>(target_offset));
          }
        }
        continue;
      }
      if (operand.kind != OperandKind::Immediate) {
        continue;
      }
      const auto value = static_cast<std::uint64_t>(operand.immediate);
      if (value < begin || value >= end) {
        continue;
      }
      const bool is_last = i + 1 == operands.size();
      if (is_branch(instruction->classification) && instruction->direct_target.has_value() &&
          value == *instruction->direct_target) {
        continue;  // already recorded above
      }
      if (is_last && (instruction->mnemonic == "mov" || instruction->mnemonic == "movabs")) {
        record(offset, value - begin);
      } else if (architecture == Architecture::AArch64 &&
                 (instruction->mnemonic == "adr" || instruction->mnemonic == "adrp" ||
                  (instruction->mnemonic == "ldr" && is_last))) {
        record(offset, value - begin);
      }
    }
  }
  return targets;
}

bool wildcards_equal(std::span<const SignatureWildcard> a,
                     std::span<const SignatureWildcard> b) noexcept {
  if (a.size() != b.size()) {
    return false;
  }
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i].offset != b[i].offset || a[i].length != b[i].length) {
      return false;
    }
  }
  return true;
}

/// Full masked-byte equality of two entries: same length, same wildcard spans, and every
/// non-wildcard byte equal. The Stage A index key (length, wildcards, first-32-bytes prefix,
/// CRC-32 of the masked tail) is only a hash of this: a CRC-32 collision in the tail would
/// otherwise pair different functions as identical. Both entries hold their bytes and masks,
/// so the verification is a single linear pass over the non-wildcard segments.
bool masked_bytes_equal(const Entry& old_entry, const Entry& new_entry) noexcept {
  if (old_entry.bytes.size() != new_entry.bytes.size() || !old_entry.signature ||
      !new_entry.signature ||
      !wildcards_equal(old_entry.signature->wildcards, new_entry.signature->wildcards)) {
    return false;
  }
  std::uint64_t segment_begin = 0;
  const auto equal_segment = [&old_entry, &new_entry](std::uint64_t from, std::uint64_t to) {
    if (from > to || to > old_entry.bytes.size()) {
      return false;
    }
    for (std::uint64_t i = from; i < to; ++i) {
      if (old_entry.bytes[static_cast<std::size_t>(i)] !=
          new_entry.bytes[static_cast<std::size_t>(i)]) {
        return false;
      }
    }
    return true;
  };
  for (const SignatureWildcard& span : old_entry.signature->wildcards) {
    if (span.offset < segment_begin ||
        static_cast<std::uint64_t>(span.offset) + span.length > old_entry.bytes.size() ||
        !equal_segment(segment_begin, span.offset)) {
      return false;
    }
    segment_begin = static_cast<std::uint64_t>(span.offset) + span.length;
  }
  return equal_segment(segment_begin, old_entry.bytes.size());
}

std::string signature_key(const Signature& signature) {
  std::string key = std::to_string(signature.length);
  key.push_back(';');
  for (const SignatureWildcard& span : signature.wildcards) {
    key += std::to_string(span.offset);
    key.push_back(':');
    key += std::to_string(span.length);
    key.push_back(',');
  }
  key.push_back(';');
  key.append(reinterpret_cast<const char*>(signature.prefix.data()), signature.prefix.size());
  key.push_back(';');
  key += std::to_string(signature.crc32);
  return key;
}

}  // namespace

const char* diff_status_name(DiffStatus status) noexcept {
  switch (status) {
    case DiffStatus::Identical:
      return "identical";
    case DiffStatus::Matched:
      return "matched";
    case DiffStatus::Changed:
      return "changed";
  }
  return "matched";
}

std::size_t DiffResult::count(DiffStatus status) const noexcept {
  std::size_t total = 0;
  for (const DiffPair& pair : matches) {
    total += pair.status == status ? 1U : 0U;
  }
  return total;
}

Result<DiffResult> diff_images(const BinaryImage& old_image, std::span<const std::byte> old_file,
                               const AnalysisResult& old_analysis, const BinaryImage& new_image,
                               std::span<const std::byte> new_file,
                               const AnalysisResult& new_analysis) {
  if (std::string(architecture_name(old_image.architecture)) !=
          architecture_name(new_image.architecture) ||
      old_image.bits != new_image.bits || old_image.endian != new_image.endian) {
    return make_error<DiffResult>(Status::Unsupported, "diff.architecture",
                                  std::string("cannot diff ") +
                                      architecture_name(old_image.architecture) + "/" +
                                      std::to_string(old_image.bits) + "-bit against " +
                                      architecture_name(new_image.architecture) + "/" +
                                      std::to_string(new_image.bits) + "-bit");
  }
  if (old_analysis.functions.size() > kMaxFunctions ||
      new_analysis.functions.size() > kMaxFunctions) {
    return make_error<DiffResult>(Status::ResourceLimit, "diff.too_many_functions",
                                  "an image has more than 1000000 functions");
  }

  DiffResult result;
  result.old_functions = old_analysis.functions.size();
  result.new_functions = new_analysis.functions.size();
  result.partial =
      old_image.partial || new_image.partial || old_analysis.partial || new_analysis.partial;

  const auto build_entries = [&result](const BinaryImage& image, std::span<const std::byte> file,
                                       const AnalysisResult& analysis) {
    // Sorted views, queried per function by binary search: a scan of every instruction and edge
    // for every function would be quadratic on a large image.
    std::vector<const Instruction*> sorted_instructions;
    sorted_instructions.reserve(analysis.instructions.size());
    for (const Instruction& instruction : analysis.instructions) {
      sorted_instructions.push_back(&instruction);
    }
    std::sort(sorted_instructions.begin(), sorted_instructions.end(),
              [](const Instruction* a, const Instruction* b) { return a->address < b->address; });
    std::vector<const CfgEdge*> sorted_edges;
    sorted_edges.reserve(analysis.cfg.edges.size());
    for (const CfgEdge& edge : analysis.cfg.edges) {
      sorted_edges.push_back(&edge);
    }
    std::sort(sorted_edges.begin(), sorted_edges.end(),
              [](const CfgEdge* a, const CfgEdge* b) { return a->from < b->from; });
    std::map<std::uint64_t, std::set<std::uint64_t>> callers_by_callee;
    std::map<std::uint64_t, std::set<std::uint64_t>> callees_by_caller;
    for (const CallGraphEdge& edge : analysis.call_graph.edges) {
      callers_by_callee[edge.callee].insert(edge.caller);
      callees_by_caller[edge.caller].insert(edge.callee);
    }
    const auto address_range = [](const auto& sorted, std::uint64_t begin, std::uint64_t end,
                                  auto address_of) {
      const auto first = std::lower_bound(sorted.begin(), sorted.end(), begin,
                                          [&address_of](const auto& item, std::uint64_t value) {
                                            return address_of(item) < value;
                                          });
      const auto last = std::lower_bound(sorted.begin(), sorted.end(), end,
                                         [&address_of](const auto& item, std::uint64_t value) {
                                           return address_of(item) < value;
                                         });
      return std::span<const std::remove_reference_t<decltype(sorted[0])>>(
          sorted.data() + static_cast<std::size_t>(first - sorted.begin()),
          static_cast<std::size_t>(last - first));
    };
    std::vector<Entry> entries;
    entries.reserve(analysis.functions.size());
    for (const Function& function : analysis.functions) {
      Entry entry;
      entry.function = &function;
      entry.address = function.address;
      entry.name = function.name;
      entry.estimated = function.estimated;
      entry.stub = !function.import_name.empty();
      entry.thunk = function.thunk;
      if (function.has_extent && function.end_address > function.address) {
        entry.end = function.end_address;
        entry.size = function.end_address - function.address;
      }
      if (entry.stub) {
        ++result.excluded_stubs;
        entries.push_back(std::move(entry));
        continue;
      }
      const std::optional<std::span<const std::byte>> bytes =
          function_bytes(image, file, function.address, entry.size);
      if (!function.has_extent || entry.size == 0 || entry.size > kMaxFunctionBytes || !bytes ||
          bytes->empty()) {
        ++result.excluded_no_extent;
        entries.push_back(std::move(entry));
        continue;
      }
      entry.end = function.end_address;
      entry.bytes = *bytes;
      entry.eligible = true;
      const std::span<const Instruction* const> in_extent =
          address_range(sorted_instructions, entry.address, entry.end,
                        [](const Instruction* instruction) { return instruction->address; });
      entry.instructions.assign(in_extent.begin(), in_extent.end());
      if (const auto found = callers_by_callee.find(function.address);
          found != callers_by_callee.end()) {
        entry.callers = found->second;
      }
      if (const auto found = callees_by_caller.find(function.address);
          found != callees_by_caller.end()) {
        entry.callees = found->second;
      }
      entry.cfg_key = cfg_feature_key(function,
                                      address_range(sorted_edges, entry.address, entry.end,
                                                    [](const CfgEdge* edge) { return edge->from; }),
                                      entry.instructions);
      if (!entry.thunk) {
        if (std::optional<std::vector<SignatureWildcard>> wildcards = stage_a_wildcards(
                image, image.architecture, entry.address, entry.end, entry.instructions)) {
          if (auto signature = make_signature(entry.bytes, "diff", *wildcards)) {
            entry.signature = std::move(signature.value());
          }
        }
        entry.fingerprint = instruction_fingerprint(image, image.architecture, entry.address,
                                                    entry.end, entry.instructions);
        entry.internal_targets = collect_internal_targets(image.architecture, entry.address,
                                                          entry.end, entry.instructions);
      }
      entries.push_back(std::move(entry));
    }
    return entries;
  };

  std::vector<Entry> old_entries = build_entries(old_image, old_file, old_analysis);
  std::vector<Entry> new_entries = build_entries(new_image, new_file, new_analysis);

  const auto index_by_address = [](const std::vector<Entry>& entries) {
    std::map<std::uint64_t, int> by_address;
    for (std::size_t i = 0; i < entries.size(); ++i) {
      by_address.try_emplace(entries[i].address, static_cast<int>(i));
    }
    return by_address;
  };
  const std::map<std::uint64_t, int> old_by_address = index_by_address(old_entries);

  std::vector<int> old_to_new(old_entries.size(), -1);
  std::vector<int> new_to_old(new_entries.size(), -1);

  const auto record_pair = [&](std::size_t old_index, std::size_t new_index, DiffStatus status,
                               const char* evidence, bool masked_equal) {
    Entry& old_entry = old_entries[old_index];
    Entry& new_entry = new_entries[new_index];
    old_entry.paired = true;
    new_entry.paired = true;
    old_to_new[old_index] = static_cast<int>(new_index);
    new_to_old[new_index] = static_cast<int>(old_index);
    DiffPair pair;
    pair.old_address = old_entry.address;
    pair.new_address = new_entry.address;
    pair.status = status;
    pair.evidence = evidence;
    pair.old_name = old_entry.name;
    pair.new_name = new_entry.name;
    pair.old_size = old_entry.size;
    pair.new_size = new_entry.size;
    pair.masked_equal = masked_equal;
    pair.extent_estimated = old_entry.estimated || new_entry.estimated;
    result.matches.push_back(std::move(pair));
  };

  const auto add_ambiguous = [&result](const char* stage, std::vector<std::uint64_t> olds,
                                       std::vector<std::uint64_t> news) {
    std::sort(olds.begin(), olds.end());
    std::sort(news.begin(), news.end());
    olds.erase(std::unique(olds.begin(), olds.end()), olds.end());
    news.erase(std::unique(news.begin(), news.end()), news.end());
    result.ambiguous.push_back(DiffAmbiguous{stage, std::move(olds), std::move(news)});
  };

  // Stage A: masked byte hash. A group that is not exactly one-to-one (with candidates on both
  // sides) is ambiguous here and terminal.
  {
    std::map<std::string, std::pair<std::vector<std::size_t>, std::vector<std::size_t>>> groups;
    for (std::size_t i = 0; i < old_entries.size(); ++i) {
      if (old_entries[i].eligible && !old_entries[i].thunk && old_entries[i].signature) {
        groups[signature_key(*old_entries[i].signature)].first.push_back(i);
      }
    }
    for (std::size_t i = 0; i < new_entries.size(); ++i) {
      if (new_entries[i].eligible && !new_entries[i].thunk && new_entries[i].signature) {
        groups[signature_key(*new_entries[i].signature)].second.push_back(i);
      }
    }
    for (const auto& [key, group] : groups) {
      (void)key;
      const std::vector<std::size_t>& olds = group.first;
      const std::vector<std::size_t>& news = group.second;
      if (olds.size() == 1 && news.size() == 1) {
        // The key is a hash (prefix + CRC-32 of the masked tail): verify the full masked
        // bytes and the in-extent targets before pairing. A key collision with different
        // bytes is not identical; the pair falls through to Stages B and C unpaired here.
        const Entry& old_entry = old_entries[olds[0]];
        const Entry& new_entry = new_entries[news[0]];
        if (masked_bytes_equal(old_entry, new_entry) &&
            old_entry.internal_targets == new_entry.internal_targets) {
          record_pair(olds[0], news[0], DiffStatus::Identical, "masked_hash", true);
        }
      } else if (!olds.empty() && !news.empty()) {
        std::vector<std::uint64_t> old_addresses;
        std::vector<std::uint64_t> new_addresses;
        for (const std::size_t index : olds) {
          old_entries[index].ambiguous_terminal = true;
          old_addresses.push_back(old_entries[index].address);
        }
        for (const std::size_t index : news) {
          new_entries[index].ambiguous_terminal = true;
          new_addresses.push_back(new_entries[index].address);
        }
        add_ambiguous("masked_hash", std::move(old_addresses), std::move(new_addresses));
      }
    }
  }

  // Stage B: canonical instruction fingerprint, grouped and compared exactly. A collision in
  // any hash used to index these groups cannot pair functions: the comparison is the token
  // stream itself (the map key), not a digest of it.
  {
    std::map<std::string, std::pair<std::vector<std::size_t>, std::vector<std::size_t>>> groups;
    for (std::size_t i = 0; i < old_entries.size(); ++i) {
      const Entry& entry = old_entries[i];
      if (entry.eligible && !entry.thunk && !entry.paired && !entry.ambiguous_terminal &&
          entry.fingerprint) {
        groups[*entry.fingerprint].first.push_back(i);
      }
    }
    for (std::size_t i = 0; i < new_entries.size(); ++i) {
      const Entry& entry = new_entries[i];
      if (entry.eligible && !entry.thunk && !entry.paired && !entry.ambiguous_terminal &&
          entry.fingerprint) {
        groups[*entry.fingerprint].second.push_back(i);
      }
    }
    for (auto& [key, group] : groups) {
      (void)key;
      const std::vector<std::size_t>& olds = group.first;
      const std::vector<std::size_t>& news = group.second;
      if (olds.size() == 1 && news.size() == 1) {
        record_pair(olds[0], news[0], DiffStatus::Matched, "instruction_fingerprint", false);
      } else if (!olds.empty() && !news.empty()) {
        std::vector<std::uint64_t> old_addresses;
        std::vector<std::uint64_t> new_addresses;
        for (const std::size_t index : olds) {
          old_entries[index].ambiguous_terminal = true;
          old_addresses.push_back(old_entries[index].address);
        }
        for (const std::size_t index : news) {
          new_entries[index].ambiguous_terminal = true;
          new_addresses.push_back(new_entries[index].address);
        }
        add_ambiguous("instruction_fingerprint", std::move(old_addresses),
                      std::move(new_addresses));
      }
    }
  }

  // Unique equal symbol names (each occurring once in its own image), for stage C corroboration.
  const auto name_counts = [](const std::vector<Entry>& entries) {
    std::map<std::string, std::size_t> counts;
    for (const Entry& entry : entries) {
      if (entry.function != nullptr && entry.function->from_symbol && !entry.name.empty()) {
        ++counts[entry.name];
      }
    }
    return counts;
  };
  const std::map<std::string, std::size_t> old_name_counts = name_counts(old_entries);
  const std::map<std::string, std::size_t> new_name_counts = name_counts(new_entries);
  const auto unique_equal_name = [&](const Entry& old_entry, const Entry& new_entry) {
    if (old_entry.function == nullptr || new_entry.function == nullptr ||
        !old_entry.function->from_symbol || !new_entry.function->from_symbol ||
        old_entry.name.empty() || old_entry.name != new_entry.name) {
      return false;
    }
    const auto old_count = old_name_counts.find(old_entry.name);
    const auto new_count = new_name_counts.find(new_entry.name);
    return old_count != old_name_counts.end() && old_count->second == 1 &&
           new_count != new_name_counts.end() && new_count->second == 1;
  };

  const auto is_candidate = [&](std::size_t old_index, std::size_t new_index) {
    const Entry& old_entry = old_entries[old_index];
    const Entry& new_entry = new_entries[new_index];
    std::set<std::uint64_t> translated_callers;
    std::set<std::uint64_t> translated_callees;
    bool old_neighbours_paired = true;
    for (const std::uint64_t caller : old_entry.callers) {
      const auto found = old_by_address.find(caller);
      if (found == old_by_address.end() ||
          old_to_new[static_cast<std::size_t>(found->second)] < 0) {
        old_neighbours_paired = false;
        continue;
      }
      translated_callers.insert(
          new_entries[static_cast<std::size_t>(old_to_new[static_cast<std::size_t>(found->second)])]
              .address);
    }
    for (const std::uint64_t callee : old_entry.callees) {
      const auto found = old_by_address.find(callee);
      if (found == old_by_address.end() ||
          old_to_new[static_cast<std::size_t>(found->second)] < 0) {
        old_neighbours_paired = false;
        continue;
      }
      translated_callees.insert(
          new_entries[static_cast<std::size_t>(old_to_new[static_cast<std::size_t>(found->second)])]
              .address);
    }
    if (translated_callers != new_entry.callers || translated_callees != new_entry.callees) {
      return false;
    }
    if ((!translated_callers.empty() || !translated_callees.empty()) && old_neighbours_paired) {
      return true;
    }
    return unique_equal_name(old_entry, new_entry);
  };

  // Stage C: call-graph and CFG structure, iterated to a fixpoint. Only mutual, unique
  // candidates pair; pairing is the `changed` outcome.
  //
  // The groups are built once. A pairing can only change candidate outcomes in its own group
  // (its members leave the pool) and in the groups of entries that neighbour either member
  // (their translated caller/callee sets gain the pairing); every other group's candidate
  // graph is unchanged since its last scan. So each round scans only the dirty groups a
  // pairing touched, instead of rebuilding and rescanning every group every round: a call
  // chain that pairs one link per round costs one small group scan per link, not a full
  // O(n log n) rebuild per link. Pairs found in a round are still recorded as a batch, as
  // before. The total candidate evaluations are additionally capped
  // (kMaxStageCEvaluations); exhausting the budget stops Stage C, leaves the rest unpaired
  // and marks the result partial.
  using StageCGroup = std::pair<std::vector<std::size_t>, std::vector<std::size_t>>;
  std::map<std::string, StageCGroup> stage_c_group_map;
  for (std::size_t i = 0; i < old_entries.size(); ++i) {
    const Entry& entry = old_entries[i];
    if (entry.eligible && !entry.thunk && !entry.paired && !entry.ambiguous_terminal) {
      stage_c_group_map[entry.cfg_key].first.push_back(i);
    }
  }
  for (std::size_t i = 0; i < new_entries.size(); ++i) {
    const Entry& entry = new_entries[i];
    if (entry.eligible && !entry.thunk && !entry.paired && !entry.ambiguous_terminal) {
      stage_c_group_map[entry.cfg_key].second.push_back(i);
    }
  }
  std::vector<StageCGroup> stage_c_groups;
  stage_c_groups.reserve(stage_c_group_map.size());
  std::vector<int> old_stage_c_group(old_entries.size(), -1);
  std::vector<int> new_stage_c_group(new_entries.size(), -1);
  for (auto& [key, group] : stage_c_group_map) {
    (void)key;
    const int index = static_cast<int>(stage_c_groups.size());
    for (const std::size_t member : group.first) {
      old_stage_c_group[member] = index;
    }
    for (const std::size_t member : group.second) {
      new_stage_c_group[member] = index;
    }
    stage_c_groups.push_back(std::move(group));
  }
  // Entries neighbouring a given address (as caller or callee), per side.
  const auto reverse_neighbours = [](const std::vector<Entry>& entries) {
    std::map<std::uint64_t, std::vector<std::size_t>> neighbours;
    for (std::size_t i = 0; i < entries.size(); ++i) {
      for (const std::uint64_t caller : entries[i].callers) {
        neighbours[caller].push_back(i);
      }
      for (const std::uint64_t callee : entries[i].callees) {
        neighbours[callee].push_back(i);
      }
    }
    return neighbours;
  };
  const std::map<std::uint64_t, std::vector<std::size_t>> old_neighbours =
      reverse_neighbours(old_entries);
  const std::map<std::uint64_t, std::vector<std::size_t>> new_neighbours =
      reverse_neighbours(new_entries);

  std::size_t stage_c_evaluations = 0;
  bool stage_c_truncated = false;
  {
    std::set<int> dirty;
    for (std::size_t i = 0; i < stage_c_groups.size(); ++i) {
      if (!stage_c_groups[i].first.empty() && !stage_c_groups[i].second.empty()) {
        dirty.insert(static_cast<int>(i));
      }
    }
    while (!dirty.empty() && !stage_c_truncated) {
      const std::set<int> current = dirty;
      dirty.clear();
      std::vector<std::pair<std::size_t, std::size_t>> pairs;
      for (const int group_index : current) {
        const StageCGroup& group = stage_c_groups[static_cast<std::size_t>(group_index)];
        std::vector<std::size_t> olds;
        std::vector<std::size_t> news;
        for (const std::size_t index : group.first) {
          if (!old_entries[index].paired && !old_entries[index].ambiguous_terminal) {
            olds.push_back(index);
          }
        }
        for (const std::size_t index : group.second) {
          if (!new_entries[index].paired && !new_entries[index].ambiguous_terminal) {
            news.push_back(index);
          }
        }
        if (olds.empty() || news.empty() || olds.size() * news.size() > kMaxStageCPairsPerGroup) {
          continue;
        }
        std::map<std::size_t, std::vector<std::size_t>> candidates_for_old;
        std::map<std::size_t, std::vector<std::size_t>> candidates_for_new;
        for (const std::size_t old_index : olds) {
          for (const std::size_t new_index : news) {
            if (++stage_c_evaluations > kMaxStageCEvaluations) {
              stage_c_truncated = true;
              break;
            }
            if (is_candidate(old_index, new_index)) {
              candidates_for_old[old_index].push_back(new_index);
              candidates_for_new[new_index].push_back(old_index);
            }
          }
          if (stage_c_truncated) {
            break;
          }
        }
        if (stage_c_truncated) {
          break;
        }
        for (const auto& [old_index, candidates] : candidates_for_old) {
          if (candidates.size() != 1) {
            continue;
          }
          const std::size_t new_index = candidates[0];
          const auto reverse = candidates_for_new.find(new_index);
          if (reverse != candidates_for_new.end() && reverse->second.size() == 1 &&
              reverse->second[0] == old_index) {
            pairs.emplace_back(old_index, new_index);
          }
        }
      }
      if (stage_c_truncated || pairs.empty()) {
        break;
      }
      for (const auto& [old_index, new_index] : pairs) {
        if (old_entries[old_index].paired || new_entries[new_index].paired) {
          continue;
        }
        record_pair(old_index, new_index, DiffStatus::Changed, "call_graph_cfg", false);
        const auto dirty_group = [&dirty](int group) {
          if (group >= 0) {
            dirty.insert(group);
          }
        };
        dirty_group(old_stage_c_group[old_index]);
        dirty_group(new_stage_c_group[new_index]);
        if (const auto found = old_neighbours.find(old_entries[old_index].address);
            found != old_neighbours.end()) {
          for (const std::size_t neighbour : found->second) {
            dirty_group(old_stage_c_group[neighbour]);
          }
        }
        if (const auto found = new_neighbours.find(new_entries[new_index].address);
            found != new_neighbours.end()) {
          for (const std::size_t neighbour : found->second) {
            dirty_group(new_stage_c_group[neighbour]);
          }
        }
      }
    }
  }
  if (stage_c_truncated) {
    result.partial = true;
  }

  // Stage C leftovers: feature-matching candidates that never became mutual and unique are
  // ambiguous; a unique equal name with no structural match is recorded ambiguous too, never
  // paired on the name alone. Skipped when the evaluation budget ran out: the result is
  // already partial and the remaining candidates stay unpaired below.
  if (!stage_c_truncated) {
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    for (const StageCGroup& group : stage_c_groups) {
      std::vector<std::size_t> olds;
      std::vector<std::size_t> news;
      for (const std::size_t index : group.first) {
        if (!old_entries[index].paired && !old_entries[index].ambiguous_terminal) {
          olds.push_back(index);
        }
      }
      for (const std::size_t index : group.second) {
        if (!new_entries[index].paired && !new_entries[index].ambiguous_terminal) {
          news.push_back(index);
        }
      }
      if (olds.empty() || news.empty() || olds.size() * news.size() > kMaxStageCPairsPerGroup) {
        continue;
      }
      for (const std::size_t old_index : olds) {
        for (const std::size_t new_index : news) {
          if (is_candidate(old_index, new_index)) {
            edges.emplace_back(old_index, new_index);
          }
        }
      }
    }
    // One ambiguous entry per connected component of the candidate graph.
    std::map<std::size_t, std::size_t> parent;
    const std::function<std::size_t(std::size_t)> find_root = [&parent](std::size_t index) {
      // Path-halving union-find over entry indices (old and new share one numbering below).
      std::size_t root = index;
      while (parent[root] != root) {
        root = parent[root];
      }
      while (parent[index] != index) {
        const std::size_t next = parent[index];
        parent[index] = root;
        index = next;
      }
      return root;
    };
    const auto node = [&new_entries](bool is_new, std::size_t index) {
      return is_new ? index + new_entries.size() + 1 : index + 1;
    };
    for (const auto& [old_index, new_index] : edges) {
      const std::size_t a = node(false, old_index);
      const std::size_t b = node(true, new_index);
      parent.try_emplace(a, a);
      parent.try_emplace(b, b);
      const std::size_t root_a = find_root(a);
      const std::size_t root_b = find_root(b);
      if (root_a != root_b) {
        parent[root_a] = root_b;
      }
    }
    std::map<std::size_t, std::pair<std::vector<std::uint64_t>, std::vector<std::uint64_t>>>
        components;
    std::set<std::size_t> seen_old;
    std::set<std::size_t> seen_new;
    for (const auto& [old_index, new_index] : edges) {
      const std::size_t root = find_root(node(false, old_index));
      auto& component = components[root];
      if (seen_old.insert(old_index).second) {
        component.first.push_back(old_entries[old_index].address);
        old_entries[old_index].ambiguous_terminal = true;
      }
      if (seen_new.insert(new_index).second) {
        component.second.push_back(new_entries[new_index].address);
        new_entries[new_index].ambiguous_terminal = true;
      }
    }
    for (auto& [root, component] : components) {
      (void)root;
      add_ambiguous("call_graph_cfg", std::move(component.first), std::move(component.second));
    }
    // Name-only agreement (no structural match).
    std::vector<std::size_t> name_only_old;
    for (std::size_t i = 0; i < old_entries.size(); ++i) {
      if (old_entries[i].eligible && !old_entries[i].thunk && !old_entries[i].paired &&
          !old_entries[i].ambiguous_terminal) {
        name_only_old.push_back(i);
      }
    }
    std::sort(name_only_old.begin(), name_only_old.end(),
              [&old_entries](std::size_t a, std::size_t b) {
                return old_entries[a].address != old_entries[b].address
                           ? old_entries[a].address < old_entries[b].address
                           : a < b;
              });
    std::map<std::string, std::size_t> unique_new_by_name;
    for (std::size_t j = 0; j < new_entries.size(); ++j) {
      const Entry& new_entry = new_entries[j];
      if (new_entry.function != nullptr && new_entry.function->from_symbol &&
          !new_entry.name.empty()) {
        const auto count = new_name_counts.find(new_entry.name);
        if (count != new_name_counts.end() && count->second == 1) {
          unique_new_by_name.try_emplace(new_entry.name, j);
        }
      }
    }
    for (const std::size_t old_index : name_only_old) {
      const Entry& old_entry = old_entries[old_index];
      if (old_entry.name.empty()) {
        continue;
      }
      const auto found = unique_new_by_name.find(old_entry.name);
      if (found == unique_new_by_name.end()) {
        continue;
      }
      const std::size_t new_index = found->second;
      const Entry& new_entry = new_entries[new_index];
      if (new_entry.eligible && !new_entry.thunk && !new_entry.paired &&
          !new_entry.ambiguous_terminal && unique_equal_name(old_entry, new_entry)) {
        old_entries[old_index].ambiguous_terminal = true;
        new_entries[new_index].ambiguous_terminal = true;
        add_ambiguous("call_graph_cfg", {old_entry.address}, {new_entry.address});
      }
    }
  }

  // Thunks follow their targets. A thunk whose target was not paired stays added/removed.
  {
    std::map<std::uint64_t, std::vector<std::size_t>> old_thunks_by_target;
    std::map<std::uint64_t, std::vector<std::size_t>> new_thunks_by_target;
    for (std::size_t i = 0; i < old_entries.size(); ++i) {
      if (old_entries[i].eligible && old_entries[i].thunk && !old_entries[i].paired &&
          old_entries[i].function != nullptr) {
        old_thunks_by_target[old_entries[i].function->thunk_target].push_back(i);
      }
    }
    for (std::size_t i = 0; i < new_entries.size(); ++i) {
      if (new_entries[i].eligible && new_entries[i].thunk && !new_entries[i].paired &&
          new_entries[i].function != nullptr) {
        new_thunks_by_target[new_entries[i].function->thunk_target].push_back(i);
      }
    }
    for (const auto& [target, olds] : old_thunks_by_target) {
      const auto target_found = old_by_address.find(target);
      if (target_found == old_by_address.end()) {
        continue;
      }
      const int paired_new = old_to_new[static_cast<std::size_t>(target_found->second)];
      if (paired_new < 0) {
        continue;
      }
      const auto news_found =
          new_thunks_by_target.find(new_entries[static_cast<std::size_t>(paired_new)].address);
      if (news_found == new_thunks_by_target.end()) {
        continue;
      }
      const std::vector<std::size_t>& news = news_found->second;
      if (olds.size() == 1 && news.size() == 1) {
        record_pair(olds[0], news[0], DiffStatus::Matched, "thunk_target", false);
      } else if (!olds.empty() && !news.empty()) {
        std::vector<std::uint64_t> old_addresses;
        std::vector<std::uint64_t> new_addresses;
        for (const std::size_t index : olds) {
          old_entries[index].ambiguous_terminal = true;
          old_addresses.push_back(old_entries[index].address);
        }
        for (const std::size_t index : news) {
          new_entries[index].ambiguous_terminal = true;
          new_addresses.push_back(new_entries[index].address);
        }
        add_ambiguous("thunk_target", std::move(old_addresses), std::move(new_addresses));
      }
    }
  }

  for (std::size_t i = 0; i < new_entries.size(); ++i) {
    const Entry& entry = new_entries[i];
    if (entry.eligible && !entry.paired && !entry.ambiguous_terminal) {
      result.added.push_back(DiffFunctionRef{entry.address, entry.name, entry.size});
    }
  }
  for (std::size_t i = 0; i < old_entries.size(); ++i) {
    const Entry& entry = old_entries[i];
    if (entry.eligible && !entry.paired && !entry.ambiguous_terminal) {
      result.removed.push_back(DiffFunctionRef{entry.address, entry.name, entry.size});
    }
  }

  std::sort(result.matches.begin(), result.matches.end(), [](const DiffPair& a, const DiffPair& b) {
    return a.old_address != b.old_address ? a.old_address < b.old_address
                                          : a.new_address < b.new_address;
  });
  std::sort(result.ambiguous.begin(), result.ambiguous.end(),
            [](const DiffAmbiguous& a, const DiffAmbiguous& b) {
              if (a.stage != b.stage) {
                return a.stage < b.stage;
              }
              if (a.old_candidates != b.old_candidates) {
                return a.old_candidates < b.old_candidates;
              }
              return a.new_candidates < b.new_candidates;
            });
  const auto by_address = [](const DiffFunctionRef& a, const DiffFunctionRef& b) {
    return a.address != b.address ? a.address < b.address : a.name < b.name;
  };
  std::sort(result.added.begin(), result.added.end(), by_address);
  std::sort(result.removed.begin(), result.removed.end(), by_address);
  return result;
}

}  // namespace donkey
