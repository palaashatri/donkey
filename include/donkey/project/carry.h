#pragma once

// Carrying user work from one build to the next (G28-T2). Given the T1
// function matching of two images already imported in one project, decide for
// every annotation, local name and type application of the old image whether
// it carries to the new image, is skipped by rule, or conflicts with work
// already on the new image. Conflicts are never overwritten. The resulting
// report is the provenance record: there is no provenance column in the
// schema, so durable in-database provenance remains a named future task.

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/diff.h"
#include "donkey/core/result.h"
#include "donkey/project/project.h"

namespace donkey {

enum class CarryOutcome : std::uint8_t { Carried = 0, Skipped, Conflict };

/// One old-image item and what happened (or would happen) to it. `kind` is an
/// annotation kind name ("rename", "comment", "bookmark", "function", "code",
/// "data"), "local_name", or "type_application" (distinguished by `type_kind`).
struct CarryItem {
  CarryOutcome outcome = CarryOutcome::Skipped;
  std::string kind;
  std::uint64_t old_address = 0;
  /// The address on the new image, when one was determined.
  std::optional<std::uint64_t> new_address;
  /// The match that produced `new_address`, when there was one.
  std::optional<DiffStatus> match_status;
  std::string match_evidence;
  /// Why an item was skipped or conflicted; empty when carried.
  std::string reason;
  /// Annotation text, or the local name's name. Empty for type applications.
  std::string text;
  /// The local's key, for local names only.
  std::string variable;
  /// For type applications only.
  std::optional<TypeApplicationKind> type_kind;
  TypeId type_id{};
  /// For annotations only: which kind to write when applying.
  std::optional<AnnotationKind> annotation_kind;
};

struct CarryReport {
  std::int64_t old_image_id = 0;
  std::int64_t new_image_id = 0;
  /// True only when `apply` was requested and the writes committed.
  bool applied = false;
  bool partial = false;
  std::vector<CarryItem> carried;
  std::vector<CarryItem> skipped;
  std::vector<CarryItem> conflicts;
};

/// Plans (and, when `apply`, performs) the carry of the old image's
/// annotations, local names and type applications onto the new image,
/// following `diff` (the T1 matching of the two images, whose old function
/// extents are read from `old_analysis`). Per kind:
/// - rename at a paired function's start, and comment/bookmark at a paired
///   start, carry for identical, matched and changed pairs;
/// - comment/bookmark at an interior address carries only for identical
///   pairs, translated by the offset inside the function;
/// - function, code and data annotations never carry;
/// - local names carry only for identical pairs, key verbatim;
/// - a FunctionPrototype type application at a paired start follows the
///   pairing, a DataSlot application only for identical pairs by offset;
///   carried applications are written with source User.
/// An item whose target already holds a different user value on the new image
/// (for types: a non-library application) is a conflict and is never
/// overwritten; an identical value already there is skipped as already
/// present, which makes a re-apply leave the project unchanged. Ambiguous,
/// removed and unpaired functions carry nothing and are listed as skipped.
/// With `apply`, all writes run in one write transaction: a failure rolls
/// every write back. With `apply` false nothing is written. The two ids must
/// differ (`diff.same_image`) and exist in the project.
[[nodiscard]] Result<CarryReport> carry_annotations(Project& project, std::int64_t old_image_id,
                                                    std::int64_t new_image_id,
                                                    const DiffResult& diff,
                                                    const AnalysisResult& old_analysis, bool apply);

}  // namespace donkey
