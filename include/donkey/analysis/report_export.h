#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// Output format for annotated disassembly listings (#262 slice 2).
enum class ListingFormat : std::uint8_t {
  Text = 0,
  Html = 1,
};

/// Options controlling deterministic annotated disassembly listing export.
struct ListingExportOptions {
  ListingFormat format = ListingFormat::Text;
  bool include_bytes = true;
  bool include_xrefs = true;
  /// Hard cap on emitted instruction rows to bound output size on large binaries.
  std::size_t max_instructions = 200'000;
  /// Optional user renames keyed by virtual address.
  std::map<std::uint64_t, std::string> renames;
  /// Optional user comments keyed by virtual address.
  std::map<std::uint64_t, std::string> comments;
  /// Optional user bookmarks keyed by virtual address.
  std::map<std::uint64_t, std::string> bookmarks;
  /// Optional data definitions (already formatted) keyed by virtual address.
  std::map<std::uint64_t, std::string> data_definitions;
};

/// One byte patch entry rendered in a deterministic patch diff report.
struct PatchDiffEntry {
  std::uint64_t address = 0;
  std::uint64_t file_offset = 0;
  std::vector<std::byte> original_bytes;
  std::vector<std::byte> replacement_bytes;
  std::string comment;
};

/// Output format for patch diff reports (#262 slice 2).
enum class PatchDiffFormat : std::uint8_t {
  Text = 0,
  Json = 1,
};

/// Exports a deterministic annotated disassembly listing (plain text or XSS-escaped HTML)
/// containing function headers, renames, comments, and incoming cross-references.
[[nodiscard]] Result<std::string> export_annotated_listing(
    const BinaryImage& image, const AnalysisResult& analysis,
    const ListingExportOptions& options = {});

/// Formats staged/applied patches as a deterministic plain-text or JSON diff report sorted by
/// `(address, file_offset)`.
[[nodiscard]] std::string format_patch_diff(const std::vector<PatchDiffEntry>& patches,
                                            PatchDiffFormat format = PatchDiffFormat::Text);

}  // namespace donkey
