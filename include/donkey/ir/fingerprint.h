#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/ir/ir.h"

namespace donkey {

/// Compact BSim-style behavioral fingerprint derived from a function's lifted IR.
/// Intentionally ignores instruction addresses, symbol names, and register spellings so
/// equivalent logic compiled with different registers or layouts scores closely.
/// Library-only building block (#265 slice 1): corpus persistence, CLI/diff integration,
/// and reference-disambiguated scoring remain deferred.
struct IrFunctionFingerprint {
  static constexpr std::size_t kOpBuckets = 256;

  std::uint64_t entry = 0;
  std::string name;
  /// Exact counts per `IrOp` value (`static_cast<std::size_t>(stmt.op)`).
  std::array<std::uint32_t, kOpBuckets> op_histogram{};
  /// Structural counts: blocks, statements, calls, branches, conditional branches, switches,
  /// loads, stores, returns, and parameters.
  std::uint32_t block_count = 0;
  std::uint32_t statement_count = 0;
  std::uint32_t call_count = 0;
  std::uint32_t branch_count = 0;
  std::uint32_t cond_branch_count = 0;
  std::uint32_t switch_count = 0;
  std::uint32_t load_count = 0;
  std::uint32_t store_count = 0;
  std::uint32_t return_count = 0;
  std::uint32_t parameter_count = 0;
  /// Exact hash over canonical `parameter_count` and `(op, condition, width, lane_width)` sequences
  /// per block (ignores operand identities).
  std::uint64_t exact_hash = 0;
};

struct IrSimilarityMatch {
  std::uint64_t entry = 0;
  std::string name;
  /// Cosine similarity over the IR op histogram in `[0.0, 1.0]`.
  double op_cosine = 0.0;
  /// Combined behavioral score weighting op cosine and structural similarity in `[0.0, 1.0]`.
  double score = 0.0;
  /// True when `exact_hash`, `statement_count`, `block_count`, `parameter_count`, and
  /// `op_histogram` all match (does not compare operand identities).
  bool exact_hash_match = false;
};

/// Build a deterministic behavioral fingerprint for a lifted `IrFunction`.
[[nodiscard]] IrFunctionFingerprint fingerprint_ir_function(const IrFunction& function);

/// Compute cosine similarity between two IR op histograms (`[0.0, 1.0]`).
[[nodiscard]] double ir_op_cosine_similarity(const IrFunctionFingerprint& a,
                                             const IrFunctionFingerprint& b) noexcept;

/// Compute combined behavioral similarity score (`[0.0, 1.0]`) between two fingerprints.
[[nodiscard]] double ir_fingerprint_similarity(const IrFunctionFingerprint& a,
                                               const IrFunctionFingerprint& b) noexcept;

/// Rank the top `max_results` corpus entries most similar to `query` whose score meets
/// `min_score`. Deterministic ordering: descending score, exact-hash tie-break, ascending entry.
[[nodiscard]] std::vector<IrSimilarityMatch> search_similar_ir_functions(
    const IrFunctionFingerprint& query, std::span<const IrFunctionFingerprint> corpus,
    double min_score = 0.5, std::size_t max_results = 20);

}  // namespace donkey
