#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

/// One source-line record decoded from a PDB/COFF CodeView C13 `DEBUG_S_LINES` subsection
/// (#267 slice 3 / #111).
struct PdbLineEntry {
  /// 1-based COFF/PE section index (`seg_con`).
  std::uint16_t section = 0;
  /// Byte offset from the start of `section` (`off_con + cv_line.offset`).
  std::uint32_t offset = 0;
  std::uint32_t line_start = 0;
  std::uint32_t line_end = 0;
  std::uint16_t column_start = 0;
  std::uint16_t column_end = 0;
  bool is_statement = false;
  std::string file_name;
};

/// Sorted table of CodeView C13 source-line entries (`(section, offset, line_start)`).
struct PdbLineTable {
  std::vector<PdbLineEntry> entries;
};

/// Resource limits enforced on untrusted CodeView C13 line subsections.
struct PdbLineLimits {
  std::size_t max_bytes = 64U * 1024U * 1024U;
  std::size_t max_subsections = 65'536;
  std::size_t max_file_checksums = 65'536;
  std::size_t max_entries = std::size_t{1} << 20;
  std::size_t max_string_bytes = 64U * 1024U * 1024U;
};

/// Parses CodeView C13 debug subsections (`DEBUG_S_STRINGTABLE`, `DEBUG_S_FILECHKSMS`,
/// `DEBUG_S_LINES`) into a sorted `PdbLineTable`. If `string_table` is empty and a
/// `DEBUG_S_STRINGTABLE` subsection is present, that subsection supplies filenames.
/// Returns deterministic `pdb_lines.*` diagnostics on malformed, truncated, overflowing, or
/// limit-exceeding input.
[[nodiscard]] Result<PdbLineTable> parse_codeview_c13_lines(
    std::span<const std::byte> c13_subsections, std::span<const std::byte> string_table = {},
    const PdbLineLimits& limits = {});

/// Returns the active source-line entry covering `(section, offset)` (greatest entry in `section`
/// with `entry.offset <= offset`), or `nullptr` if none covers it.
[[nodiscard]] const PdbLineEntry* find_pdb_line(const PdbLineTable& table, std::uint16_t section,
                                                std::uint32_t offset);

}  // namespace donkey
