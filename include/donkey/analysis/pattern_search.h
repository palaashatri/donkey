#pragma once

// Masked instruction-pattern search (#266): supports byte, nibble, and explicit
// bitmask wildcards (e.g. `48 8d 05 ?? ?? ?? ??`, `?5`, `14/fc`), derives
// masked patterns directly from decoded x86/x86-64 and AArch64 instructions,
// and searches either mapped section bytes or decoded instruction boundaries.
// Nothing is executed and no image bytes are modified.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/cancellation.h"
#include "donkey/core/result.h"
#include "donkey/decode/decode.h"

namespace donkey {

struct MaskedByte {
  std::uint8_t value = 0;
  std::uint8_t mask = 0xFF;
};

struct MaskedPattern {
  std::vector<MaskedByte> bytes;

  [[nodiscard]] bool empty() const noexcept { return bytes.empty(); }
  [[nodiscard]] bool has_fixed_bits() const noexcept;
};

struct InstructionMaskOptions {
  bool mask_branch_targets = true;
  bool mask_memory_displacements = true;
  bool mask_immediates = true;
};

struct PatternSearchOptions {
  std::size_t max_hits = 10'000;
  std::size_t max_pattern_bytes = 256;
  bool executable_only = true;
  CancellationToken cancellation_token = CancellationToken::none();
};

struct PatternSearchHits {
  /// Virtual addresses of matches in ascending order (deduplicated for section scans).
  std::vector<std::uint64_t> addresses;
  bool truncated = false;
};

/// Parses whitespace-separated tokens: `xx` (exact byte), `??` (wildcard),
/// `?x` / `x?` (nibble wildcards), and `vv/mm` (explicit bitmask). Refuses
/// empty patterns, patterns with no fixed bits, malformed tokens, or lengths
/// past `max_pattern_bytes` with `Status::InvalidInput` (`search.pattern`).
[[nodiscard]] Result<MaskedPattern> parse_masked_pattern(std::string_view text,
                                                         std::size_t max_pattern_bytes = 256);

/// Formats a MaskedPattern using canonical lowercase hex (`xx`, `??`, `?x`,
/// `x?`, or `vv/mm`), separated by single spaces.
[[nodiscard]] std::string format_masked_pattern(const MaskedPattern& pattern);

/// Builds a masked byte pattern from decoded instructions by preserving opcodes
/// and register encodings while masking selected branch targets, memory
/// displacements, and immediates (x86/x86-64 and AArch64; other architectures
/// keep all bytes exact).
[[nodiscard]] Result<MaskedPattern> build_masked_instruction_pattern(
    Architecture architecture, std::span<const Instruction> instructions,
    const InstructionMaskOptions& options = {});

/// Scans file-backed sections of `image` (executable sections only when
/// `options.executable_only` is true) for matches of `pattern`.
[[nodiscard]] Result<PatternSearchHits> search_masked_pattern(
    const BinaryImage& image, std::span<const std::byte> file, const MaskedPattern& pattern,
    const PatternSearchOptions& options = {});

/// Matches `pattern` starting strictly at decoded instruction boundaries across
/// contiguous instructions in `instructions`.
[[nodiscard]] Result<PatternSearchHits> search_instruction_sequence(
    std::span<const Instruction> instructions, const MaskedPattern& pattern,
    const PatternSearchOptions& options = {});

}  // namespace donkey
