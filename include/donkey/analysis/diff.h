#pragma once

// Function matching between two images (G28-T1): masked byte hashes first, then a canonical
// instruction fingerprint, then call-graph and CFG structure. A group that is not one-to-one is
// ambiguous at that stage and is never paired by a later stage. Import stubs are never paired.
// Nothing is written and no input is executed; both images pass through load_binary and analyze
// in the caller, and this function only compares the results it is given.
//
// Masking: address fields that point outside the function (a direct call/jump target, a
// RIP-relative target, a mapped `mov` immediate) are left out of the masked bytes, because
// relocation moves them legitimately between builds. Two functions that differ only in such
// an external target -- for example only in which external callee they call -- therefore
// report `identical` with evidence `masked_hash`; that is what the evidence states. Targets
// inside the function itself are not masked away: they are normalized to their offset from
// the function start and must agree (Stage A full masked-byte verification, Stage B
// `addr@<offset>` tokens), so functions differing in an internal branch/call target do not
// pair as identical. Stage A's grouping key is a hash (length, wildcards, first-32-byte
// prefix, CRC-32 of the masked tail); a one-to-one group is verified byte for byte before it
// pairs, so a CRC-32 collision in the tail cannot pair different functions. Stage C runs on
// a dirty-group worklist under a total candidate-evaluation budget; exhausting it leaves
// the remaining candidates unpaired and marks the result partial.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

enum class DiffStatus : std::uint8_t { Identical = 0, Matched, Changed };

const char* diff_status_name(DiffStatus status) noexcept;

struct DiffPair {
  std::uint64_t old_address = 0;
  std::uint64_t new_address = 0;
  DiffStatus status = DiffStatus::Matched;
  /// How the pair was decided: "masked_hash", "instruction_fingerprint", "call_graph_cfg" or
  /// "thunk_target".
  std::string evidence;
  std::string old_name;
  std::string new_name;
  std::uint64_t old_size = 0;
  std::uint64_t new_size = 0;
  /// True only for a masked-hash pair, where the compared bytes agreed with the address fields
  /// (the wildcards) left out.
  bool masked_equal = false;
  /// Either function's extent is an estimate (Function::estimated).
  bool extent_estimated = false;
};

struct DiffAmbiguous {
  /// The stage that left these candidates unresolved: "masked_hash",
  /// "instruction_fingerprint", "call_graph_cfg" or "thunk_target".
  std::string stage;
  std::vector<std::uint64_t> old_candidates;  ///< sorted
  std::vector<std::uint64_t> new_candidates;  ///< sorted
};

struct DiffFunctionRef {
  std::uint64_t address = 0;
  std::string name;
  std::uint64_t size = 0;  ///< 0 when the function has no extent
};

struct DiffResult {
  std::size_t old_functions = 0;  ///< every function the old analysis seeded
  std::size_t new_functions = 0;
  std::size_t excluded_stubs = 0;      ///< both images: import stubs, never paired
  std::size_t excluded_no_extent = 0;  ///< both images: no extent, or unreadable/oversized bytes
  bool partial = false;  ///< either image or analysis is partial, or Stage C stopped on its
                         ///< evaluation budget (remaining candidates stay unpaired)
  std::vector<DiffPair> matches;         ///< sorted by old, then new, address
  std::vector<DiffAmbiguous> ambiguous;  ///< sorted by stage, then candidate addresses
  std::vector<DiffFunctionRef> added;    ///< new-only, sorted by address
  std::vector<DiffFunctionRef> removed;  ///< old-only, sorted by address

  [[nodiscard]] std::size_t count(DiffStatus status) const noexcept;
  /// Number of ambiguous groups (DiffAmbiguous entries), not functions.
  [[nodiscard]] std::size_t ambiguous_count() const noexcept { return ambiguous.size(); }
};

/// Matches the functions of two images of the same architecture, bit width and endianness.
/// Different architectures are refused with `diff.architecture`. The analyses are taken as
/// given: stages that need decoded instructions use the ones inside each function's extent.
[[nodiscard]] Result<DiffResult> diff_images(const BinaryImage& old_image,
                                             std::span<const std::byte> old_file,
                                             const AnalysisResult& old_analysis,
                                             const BinaryImage& new_image,
                                             std::span<const std::byte> new_file,
                                             const AnalysisResult& new_analysis);

}  // namespace donkey
