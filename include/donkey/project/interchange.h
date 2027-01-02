#pragma once

// Canonical, Git-diffable open annotation interchange (`donkey.annotations.v1`, issue #257 Slice
// 1). Exports and imports the user-authored state that `Project` actually stores for an image:
// image identity metadata, annotations (rename, comment, bookmark, function, code, data), local
// names, local types, type library records (metadata only; `.dtl` bodies are not embedded), the
// type store, and type applications with their provenance. Staged byte patches and image endianness
// are not stored by `Project` and are not fabricated here. SARIF 2.1.0 and Ghidra XML are
// separate follow-up slices under #257.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"
#include "donkey/project/project.h"

namespace donkey {

inline constexpr std::string_view kAnnotationInterchangeSchema = "donkey.annotations.v1";

/// Strict bounds applied by `parse_annotations_json` before allocating or inserting entries.
struct AnnotationImportLimits {
  std::size_t max_bytes = 16U * 1024U * 1024U;
  std::size_t max_depth = 32;
  std::size_t max_nodes = 1'000'000;
  std::size_t max_annotations = 100'000;
  std::size_t max_local_names = 100'000;
  std::size_t max_local_types = 100'000;
  std::size_t max_types = 50'000;
  std::size_t max_type_members = 200'000;
  std::size_t max_type_applications = 100'000;
  std::size_t max_type_libraries = 1'024;
  std::size_t max_library_provides = 4'096;
};

struct AnnotationImageIdentity {
  std::string path;
  std::string sha256;
  std::string format;
  std::string architecture;
  unsigned bits = 0;
  std::uint64_t image_base = 0;
  std::uint64_t entry_point = 0;
  std::uint64_t file_size = 0;
};

/// Parsed representation of one `donkey.annotations.v1` JSON document.
struct AnnotationBundle {
  std::string schema;
  std::string tool;
  std::string tool_version;
  int project_schema_version = 0;
  AnnotationImageIdentity image;
  std::vector<Annotation> annotations;
  std::vector<LocalName> local_names;
  std::vector<LocalType> local_types;
  std::vector<TypeLibraryRecord> type_libraries;
  TypeTable types;
  std::vector<TypeApplication> type_applications;
};

enum class AnnotationImportOutcome : std::uint8_t {
  Added = 0,
  SkippedIdentical = 1,
  Conflict = 2,
  Rejected = 3,
};

const char* annotation_import_outcome_name(AnnotationImportOutcome outcome) noexcept;

/// One item planned or applied during `import_annotations`.
struct AnnotationImportItem {
  AnnotationImportOutcome outcome = AnnotationImportOutcome::SkippedIdentical;
  std::string kind;
  std::optional<std::uint64_t> address;
  std::optional<std::uint64_t> source_id;
  std::optional<std::uint64_t> target_id;
  /// Variable key (local names/types), application kind ("prototype"/"data"), type name, or
  /// library name.
  std::string key;
  std::string value;
  /// Existing stored value when `outcome == Conflict`.
  std::string existing_value;
  /// Machine-readable reason code (empty when `outcome == Added`).
  std::string reason;
};

struct AnnotationImportOptions {
  /// When false (the default), nothing is written to the project database.
  bool apply = false;
};

struct AnnotationImportReport {
  std::int64_t image_id = 0;
  std::string image_sha256;
  std::string bundle_sha256;
  /// True only when `options.apply` was true and the single write transaction committed.
  bool applied = false;
  std::vector<AnnotationImportItem> added;
  std::vector<AnnotationImportItem> skipped_identical;
  std::vector<AnnotationImportItem> conflicts;
  std::vector<AnnotationImportItem> rejected;
};

/// Reads the image's metadata and annotations, local names/types, type library records, type
/// store, and type applications from `project` into a sorted, canonical `AnnotationBundle`.
[[nodiscard]] Result<AnnotationBundle> export_annotations_bundle(const Project& project,
                                                                 std::int64_t image_id);

/// Serializes `bundle` deterministically as canonical `donkey.annotations.v1` JSON (UTF-8,
/// sorted object keys, sorted arrays, 2-space indent, LF line endings, trailing newline).
[[nodiscard]] std::string format_annotations_json(const AnnotationBundle& bundle);

/// Exports `image_id` from `project` directly as canonical `donkey.annotations.v1` JSON.
[[nodiscard]] Result<std::string> export_annotations_json(const Project& project,
                                                          std::int64_t image_id);

/// Parses and strictly validates one `donkey.annotations.v1` JSON document from memory (no file
/// I/O, suitable for fuzzing). Rejects malformed/truncated/oversized input, unknown or missing
/// fields, duplicate keys/entries, invalid UTF-8/NUL bytes, non-integer or overflowing numbers,
/// bad hex addresses, invalid local keys/types, invalid `TypeTable` definitions, and dangling
/// type or type-library references.
[[nodiscard]] Result<AnnotationBundle> parse_annotations_json(
    std::string_view json, const AnnotationImportLimits& limits = {});

/// Plans (and when `options.apply` is true, applies in one `Project::write_transaction`) merging
/// `bundle` onto `image_id` in `project`. Refuses a missing image (`project.image_not_found`) or
/// a SHA-256 mismatch (`interchange.sha256_mismatch`). Existing different annotations, local
/// names, local types, and type applications are reported under `conflicts` and never overwritten.
/// Imported types that match an existing type structurally reuse its `TypeId`; colliding distinct
/// types are assigned fresh unused ids without clobbering existing types, and type references are
/// remapped before validating the merged `TypeTable`.
[[nodiscard]] Result<AnnotationImportReport> import_annotations(
    Project& project, std::int64_t image_id, const AnnotationBundle& bundle,
    const AnnotationImportOptions& options = {});

/// Convenience wrapper: parses `json` with `limits`, then runs `import_annotations`.
[[nodiscard]] Result<AnnotationImportReport> import_annotations_json(
    Project& project, std::int64_t image_id, std::string_view json,
    const AnnotationImportOptions& options = {}, const AnnotationImportLimits& limits = {});

/// Formats `report` as deterministic JSON for CLI output.
[[nodiscard]] std::string format_annotation_import_report_json(const AnnotationImportReport& report,
                                                               std::string_view database = {},
                                                               std::string_view input_path = {});

/// One entry where `ours` and `theirs` diverged relative to `base` (either both modified it
/// differently or one modified an entry the other deleted). `merged` preserves `ours`.
struct AnnotationMergeConflict {
  /// "annotation", "local_name", "local_type", or "type_application".
  /// Note: for "type_application", `base_value` formats `base`'s unmapped TypeId while
  /// `theirs_value` formats `theirs`'s remapped TypeId.
  std::string kind;
  std::optional<std::uint64_t> address;
  std::string key;
  std::optional<std::string> base_value;
  std::optional<std::string> ours_value;
  std::optional<std::string> theirs_value;
  /// "modify_modify" or "modify_delete".
  std::string reason;
};

struct AnnotationMergeResult {
  AnnotationBundle merged;
  std::vector<AnnotationMergeConflict> conflicts;
};

/// Deterministic 3-way merge of three `donkey.annotations.v1` bundles sharing the same image
/// SHA-256. Validates all three bundles (same rules as `import_annotations`), applies disjoint
/// additions, edits, and deletions to annotations, local names, local types, and type applications
/// (recording concurrent differing edits or edit-vs-deletes in `conflicts` while keeping `ours`),
/// and combines the type and type-library catalogs additively with structural `TypeId`
/// deduplication and remapping (no three-way edit, deletion, or conflict handling on those
/// catalogs).
[[nodiscard]] Result<AnnotationMergeResult> merge_annotation_bundles(
    const AnnotationBundle& base, const AnnotationBundle& ours, const AnnotationBundle& theirs);

}  // namespace donkey
