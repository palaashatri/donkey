#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

/// One file entry recorded in a DWARF `.debug_line` header.
struct DwarfLineFile {
  std::uint64_t directory_index = 0;
  std::string name;
};

/// One row emitted by the DWARF line-number program state machine.
struct DwarfLineEntry {
  std::uint64_t address = 0;
  std::uint64_t file_index = 0;
  std::int64_t line = 0;
  std::uint64_t column = 0;
  std::string directory;
  std::string file_name;
  bool is_stmt = false;
  bool basic_block = false;
  bool end_sequence = false;
  bool prologue_end = false;
  bool epilogue_begin = false;
  std::uint64_t isa = 0;
  std::uint64_t discriminator = 0;
};

/// One parsed DWARF 2-5 `.debug_line` compilation-unit line table.
struct DwarfLineTable {
  std::uint16_t version = 0;
  std::uint8_t address_size = 8;
  bool is_dwarf64 = false;
  std::vector<std::string> directories;
  std::vector<DwarfLineFile> files;
  /// Emitted rows sorted by `(address, end_sequence, line)` for lookup.
  std::vector<DwarfLineEntry> entries;
};

/// Resource limits enforced while parsing untrusted `.debug_line` sections.
struct DwarfLineLimits {
  std::size_t max_bytes = 64U * 1024U * 1024U;
  std::size_t max_units = 65'536;
  std::size_t max_directories = 65'536;
  std::size_t max_files = 65'536;
  std::size_t max_entries = std::size_t{1} << 20;
  std::size_t max_program_steps = std::size_t{1} << 22;
  std::size_t max_retained_string_bytes = 64U * 1024U * 1024U;
};

/// Parses all DWARF 2-5 line-number tables from a `.debug_line` section (#267 slice 1).
/// `debug_line_str` is optional and used to resolve DWARF 5 `DW_FORM_line_strp` entries;
/// `debug_str` is optional and used to resolve DWARF 5 `DW_FORM_strp` entries.
/// All reads are bounds-checked and deterministic `dwarf_line.*` errors are returned on
/// malformed, truncated, overflowing, or unsupported input.
[[nodiscard]] Result<std::vector<DwarfLineTable>> parse_dwarf_line_tables(
    std::span<const std::byte> debug_line, std::span<const std::byte> debug_line_str = {},
    const DwarfLineLimits& limits = {}, std::span<const std::byte> debug_str = {});

/// Returns the active source-line row covering `address` (greatest entry address `<= address`
/// before an `end_sequence` boundary), or `nullptr` if none covers it.
[[nodiscard]] const DwarfLineEntry* find_dwarf_line(const std::vector<DwarfLineTable>& tables,
                                                    std::uint64_t address);

}  // namespace donkey
