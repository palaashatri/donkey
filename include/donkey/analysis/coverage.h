#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// One module entry from a DynamoRIO `drcov` log.
struct DrcovModule {
  std::uint32_t id = 0;
  /// Module-table v3-v5 containing module ID when present.
  std::optional<std::uint32_t> containing_id;
  std::uint64_t base = 0;
  std::uint64_t end = 0;
  std::uint64_t entry = 0;
  /// Module-table v4/v5 "offset" column when present: the segment's offset in the backing file,
  /// stored as DynamoRIO wrote it (not an image-relative address).
  std::optional<std::uint64_t> segment_offset;
  std::uint32_t checksum = 0;
  std::uint32_t timestamp = 0;
  std::string path;

  /// Basename of `path` (handles both `/` and `\` separators).
  [[nodiscard]] std::string file_name() const;
};

/// One executed basic block recorded in a `drcov` log (`start_offset` is relative to module
/// `base`).
struct DrcovBlock {
  std::uint32_t start_offset = 0;
  std::uint16_t size = 0;
  std::uint16_t module_id = 0;
};

/// Parsed DynamoRIO `drcov` trace (version 2, binary or text BB table).
struct DrcovTrace {
  std::uint32_t version = 0;
  std::string flavor;
  bool text_table = false;
  std::vector<DrcovModule> modules;
  std::vector<DrcovBlock> blocks;
};

/// Bounds enforced by `parse_drcov` on untrusted trace logs.
struct DrcovLimits {
  std::size_t max_bytes = 64U * 1024U * 1024U;
  std::size_t max_modules = 16'384;
  std::size_t max_blocks = std::size_t{1} << 21;
};

/// Parses a DynamoRIO `drcov` log (version 2, module table versions 2-5, binary or text BB table).
/// Version 5 requires an explicit `Columns:` header. Rejects malformed headers, truncated records,
/// duplicate module IDs, invalid module references, and overflowing ranges with deterministic
/// `drcov.*` diagnostics.
[[nodiscard]] Result<DrcovTrace> parse_drcov(std::string_view bytes,
                                             const DrcovLimits& limits = {});

/// Options for matching a `drcov` module against an analysed `BinaryImage`.
struct CoverageMatchOptions {
  /// Module basename or path to match against (defaults to basename of `image.path`).
  std::string image_name;
  /// Optional PE/image checksum; when supplied and non-zero, matching prefers name+checksum and
  /// refuses a checksum mismatch unless none matches.
  std::optional<std::uint32_t> image_checksum;
};

/// Coverage statistics for one analysed function.
struct FunctionCoverage {
  std::uint64_t address = 0;
  std::string name;
  std::size_t total_blocks = 0;
  std::size_t hit_blocks = 0;
  std::size_t total_instructions = 0;
  std::size_t hit_instructions = 0;
  double block_coverage_pct = 0.0;
  double instruction_coverage_pct = 0.0;
};

/// Result of matching a `drcov` trace to one analysed image with automatic ASLR rebasing.
struct ImageCoverage {
  bool matched = false;
  std::string matched_by;  ///< "name_and_checksum", "name", or "none"
  std::optional<DrcovModule> matched_module;
  std::uint64_t rebased_from = 0;
  std::uint64_t rebased_to = 0;
  std::vector<DrcovModule> unmatched_modules;
  std::vector<std::uint64_t> hit_block_addresses;        ///< sorted, unique static block starts
  std::vector<std::uint64_t> hit_instruction_addresses;  ///< sorted, unique static insn starts
  std::vector<FunctionCoverage> functions;               ///< sorted by address
  std::size_t total_blocks = 0;
  std::size_t hit_blocks = 0;
  std::size_t total_instructions = 0;
  std::size_t hit_instructions = 0;
};

/// Matches a `drcov` trace against `image`, rebases executed blocks from runtime `module.base` to
/// `image.image_base`, and computes per-block, per-instruction, and per-function coverage.
[[nodiscard]] ImageCoverage map_drcov_to_analysis(const DrcovTrace& trace, const BinaryImage& image,
                                                  const AnalysisResult& analysis,
                                                  const CoverageMatchOptions& options = {});

/// Per-function difference between two coverage runs mapped to the same image.
struct FunctionCoverageDelta {
  std::uint64_t address = 0;
  std::string name;
  std::size_t hit_blocks_a = 0;
  std::size_t hit_blocks_b = 0;
  std::size_t hit_instructions_a = 0;
  std::size_t hit_instructions_b = 0;
};

/// Difference between two coverage runs mapped to the same image (`a` vs `b`).
struct CoverageDiff {
  std::vector<std::uint64_t> blocks_only_in_a;
  std::vector<std::uint64_t> blocks_only_in_b;
  std::vector<std::uint64_t> blocks_in_both;
  std::vector<std::uint64_t> instructions_only_in_a;
  std::vector<std::uint64_t> instructions_only_in_b;
  std::vector<std::uint64_t> instructions_in_both;
  std::vector<FunctionCoverageDelta> changed_functions;
};

/// Computes the set difference of executed blocks, instructions, and per-function hit counts
/// between two `ImageCoverage` runs.
[[nodiscard]] CoverageDiff diff_coverage(const ImageCoverage& a, const ImageCoverage& b);

/// Merges multiple coverage runs mapped against `analysis`, unioning hit blocks and instructions
/// without double-counting and recomputing per-function hit counts and percentages.
[[nodiscard]] ImageCoverage merge_coverage(std::span<const ImageCoverage> runs,
                                           const AnalysisResult& analysis);

}  // namespace donkey
