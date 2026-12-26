#include "donkey/binary/pdb_lines.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::uint32_t kDebugSLines = 0x000000F2U;
constexpr std::uint32_t kDebugSStringTable = 0x000000F3U;
constexpr std::uint32_t kDebugSFileChksms = 0x000000F4U;
constexpr std::uint16_t kCvLinesHaveColumns = 0x0001U;

std::uint8_t read_u8(std::span<const std::byte> bytes, std::size_t off) {
  return static_cast<std::uint8_t>(bytes[off]);
}

std::uint16_t read_u16_le(std::span<const std::byte> bytes, std::size_t off) {
  return static_cast<std::uint16_t>(read_u8(bytes, off)) |
         static_cast<std::uint16_t>(static_cast<std::uint16_t>(read_u8(bytes, off + 1)) << 8U);
}

std::uint32_t read_u32_le(std::span<const std::byte> bytes, std::size_t off) {
  std::uint32_t v = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    v |= static_cast<std::uint32_t>(read_u8(bytes, off + i)) << (8U * i);
  }
  return v;
}

struct Subsection {
  std::uint32_t type = 0;
  std::span<const std::byte> payload;
};

Result<std::string> read_cstr_bounded(std::span<const std::byte> strtab, std::uint32_t off,
                                      std::size_t& retained_bytes, std::size_t max_retained) {
  if (off >= strtab.size()) {
    return Diagnostic::make(Status::InvalidInput, "pdb_lines.bad_string_offset",
                            "file name offset lies outside string table");
  }
  std::size_t end = off;
  while (end < strtab.size() && read_u8(strtab, end) != 0) {
    ++end;
  }
  if (end >= strtab.size()) {
    return Diagnostic::make(Status::InvalidInput, "pdb_lines.unterminated_string",
                            "file name string in string table is not NUL-terminated");
  }
  const std::size_t len = end - off;
  if (len > max_retained || retained_bytes > max_retained - len) {
    return Diagnostic::make(Status::ResourceLimit, "pdb_lines.string_budget_exceeded",
                            "retained file name strings exceed max_string_bytes");
  }
  retained_bytes += len;
  return std::string(reinterpret_cast<const char*>(strtab.data() + off), len);
}

}  // namespace

Result<PdbLineTable> parse_codeview_c13_lines(std::span<const std::byte> c13_subsections,
                                              std::span<const std::byte> string_table,
                                              const PdbLineLimits& limits) {
  if (c13_subsections.size() > limits.max_bytes) {
    return Diagnostic::make(Status::ResourceLimit, "pdb_lines.too_large",
                            "CodeView C13 subsection stream exceeds max_bytes");
  }

  std::vector<Subsection> subsections;
  std::span<const std::byte> active_strtab = string_table;
  std::size_t pos = 0;
  while (pos < c13_subsections.size()) {
    if (subsections.size() >= limits.max_subsections) {
      return Diagnostic::make(Status::ResourceLimit, "pdb_lines.too_many_subsections",
                              "CodeView C13 stream exceeds max_subsections");
    }
    if (c13_subsections.size() - pos < 8) {
      return Diagnostic::make(Status::InvalidInput, "pdb_lines.truncated_subsection",
                              "truncated CodeView C13 subsection header", pos);
    }
    const std::uint32_t type = read_u32_le(c13_subsections, pos);
    const std::uint32_t length = read_u32_le(c13_subsections, pos + 4);
    std::uint64_t payload_start = 0;
    std::uint64_t payload_end = 0;
    std::uint64_t next_pos = 0;
    if (checked::add_overflow(pos, 8, payload_start) ||
        checked::add_overflow(payload_start, length, payload_end) ||
        payload_end > c13_subsections.size() || !checked::align_up(payload_end, 4, next_pos)) {
      return Diagnostic::make(Status::InvalidInput, "pdb_lines.truncated_subsection",
                              "CodeView C13 subsection extends past stream end", pos);
    }
    const auto payload = c13_subsections.subspan(static_cast<std::size_t>(payload_start), length);
    if (type == kDebugSStringTable && active_strtab.empty()) {
      active_strtab = payload;
    }
    subsections.push_back({type, payload});
    if (next_pos > c13_subsections.size()) {
      break;
    }
    pos = static_cast<std::size_t>(next_pos);
  }

  // Pass 1: collect DEBUG_S_FILECHKSMS mapping from subsection byte offset -> file name.
  std::map<std::uint32_t, std::string> file_names;
  std::size_t retained_string_bytes = 0;
  std::size_t checksum_records = 0;  // over all subsections, which reuse the same offsets
  for (const Subsection& sub : subsections) {
    if (sub.type != kDebugSFileChksms) {
      continue;
    }
    std::size_t off = 0;
    while (off < sub.payload.size()) {
      if (checksum_records++ >= limits.max_file_checksums) {
        return Diagnostic::make(Status::ResourceLimit, "pdb_lines.too_many_files",
                                "DEBUG_S_FILECHKSMS exceeds max_file_checksums");
      }
      if (sub.payload.size() - off < 6) {
        return Diagnostic::make(Status::InvalidInput, "pdb_lines.truncated_checksum",
                                "truncated DEBUG_S_FILECHKSMS entry", off);
      }
      const std::uint32_t name_off = read_u32_le(sub.payload, off);
      const std::uint8_t hash_len = read_u8(sub.payload, off + 4);
      std::uint64_t entry_end = 0;
      std::uint64_t next_off = 0;
      if (checked::add_overflow(off + 6, hash_len, entry_end) || entry_end > sub.payload.size() ||
          !checked::align_up(entry_end, 4, next_off)) {
        return Diagnostic::make(Status::InvalidInput, "pdb_lines.truncated_checksum",
                                "DEBUG_S_FILECHKSMS hash extends past subsection end", off);
      }
      auto name = read_cstr_bounded(active_strtab, name_off, retained_string_bytes,
                                    limits.max_string_bytes);
      if (!name) {
        return name.diagnostic();
      }
      file_names[static_cast<std::uint32_t>(off)] = std::move(name.value());
      if (next_off > sub.payload.size()) {
        break;
      }
      off = static_cast<std::size_t>(next_off);
    }
  }

  // Pass 2: parse all DEBUG_S_LINES subsections.
  PdbLineTable table;
  for (const Subsection& sub : subsections) {
    if (sub.type != kDebugSLines) {
      continue;
    }
    if (sub.payload.size() < 12) {
      return Diagnostic::make(Status::InvalidInput, "pdb_lines.truncated_lines_header",
                              "DEBUG_S_LINES header is truncated");
    }
    const std::uint32_t off_con = read_u32_le(sub.payload, 0);
    const std::uint16_t seg_con = read_u16_le(sub.payload, 4);
    const std::uint16_t flags = read_u16_le(sub.payload, 6);
    const std::uint32_t cb_con = read_u32_le(sub.payload, 8);
    (void)cb_con;
    const bool has_columns = (flags & kCvLinesHaveColumns) != 0;

    std::size_t pos_in_sub = 12;
    while (pos_in_sub < sub.payload.size()) {
      if (sub.payload.size() - pos_in_sub < 12) {
        return Diagnostic::make(Status::InvalidInput, "pdb_lines.truncated_file_block",
                                "DEBUG_S_LINES file block header is truncated", pos_in_sub);
      }
      const std::uint32_t file_id = read_u32_le(sub.payload, pos_in_sub);
      const std::uint32_t n_lines = read_u32_le(sub.payload, pos_in_sub + 4);
      const std::uint32_t cb_block = read_u32_le(sub.payload, pos_in_sub + 8);
      if (cb_block < 12 || sub.payload.size() - pos_in_sub < cb_block) {
        return Diagnostic::make(Status::InvalidInput, "pdb_lines.bad_file_block",
                                "DEBUG_S_LINES file block size is out of bounds", pos_in_sub);
      }
      std::uint64_t line_bytes = 0;
      std::uint64_t col_bytes = 0;
      std::uint64_t needed = 12;
      if (checked::mul_overflow(n_lines, 8, line_bytes) ||
          checked::add_overflow(needed, line_bytes, needed) ||
          (has_columns && (checked::mul_overflow(n_lines, 4, col_bytes) ||
                           checked::add_overflow(needed, col_bytes, needed))) ||
          needed > cb_block) {
        return Diagnostic::make(Status::InvalidInput, "pdb_lines.bad_file_block",
                                "DEBUG_S_LINES line/column arrays exceed block size", pos_in_sub);
      }
      if (n_lines > limits.max_entries || table.entries.size() > limits.max_entries - n_lines) {
        return Diagnostic::make(Status::ResourceLimit, "pdb_lines.too_many_entries",
                                "CodeView C13 line count exceeds max_entries");
      }

      const auto it = file_names.find(file_id);
      if (it == file_names.end()) {
        return Diagnostic::make(Status::InvalidInput, "pdb_lines.unknown_file",
                                "DEBUG_S_LINES names no file checksum record", pos_in_sub);
      }
      const std::string& fname = it->second;
      // Every line keeps its own copy of the name, so the copies are charged before they exist.
      std::uint64_t name_bytes = 0;
      if (checked::mul_overflow(static_cast<std::uint64_t>(fname.size()), std::uint64_t{n_lines},
                                name_bytes) ||
          name_bytes > limits.max_string_bytes - retained_string_bytes) {
        return Diagnostic::make(Status::ResourceLimit, "pdb_lines.string_budget_exceeded",
                                "retained file name strings exceed max_string_bytes");
      }
      retained_string_bytes += static_cast<std::size_t>(name_bytes);

      const std::size_t lines_base = pos_in_sub + 12;
      const std::size_t cols_base = lines_base + static_cast<std::size_t>(line_bytes);
      for (std::uint32_t i = 0; i < n_lines; ++i) {
        const std::uint32_t rel_off = read_u32_le(sub.payload, lines_base + i * 8);
        const std::uint32_t line_flags = read_u32_le(sub.payload, lines_base + i * 8 + 4);
        std::uint64_t abs_off = 0;
        if (checked::add_overflow(off_con, rel_off, abs_off) || abs_off > UINT32_MAX) {
          return Diagnostic::make(Status::InvalidInput, "pdb_lines.offset_overflow",
                                  "DEBUG_S_LINES line offset overflows 32 bits", pos_in_sub);
        }
        const std::uint32_t line_start = line_flags & 0x00FFFFFFU;
        const std::uint32_t delta_end = (line_flags >> 24U) & 0x7FU;
        const bool is_stmt = (line_flags & 0x80000000U) != 0;

        PdbLineEntry entry;
        entry.section = seg_con;
        entry.offset = static_cast<std::uint32_t>(abs_off);
        entry.line_start = line_start;
        entry.line_end = line_start + delta_end;
        entry.is_statement = is_stmt;
        entry.file_name = fname;
        if (has_columns) {
          entry.column_start = read_u16_le(sub.payload, cols_base + i * 4);
          entry.column_end = read_u16_le(sub.payload, cols_base + i * 4 + 2);
        }
        table.entries.push_back(std::move(entry));
      }
      pos_in_sub += cb_block;
    }
  }

  std::stable_sort(table.entries.begin(), table.entries.end(),
                   [](const PdbLineEntry& a, const PdbLineEntry& b) {
                     if (a.section != b.section) {
                       return a.section < b.section;
                     }
                     if (a.offset != b.offset) {
                       return a.offset < b.offset;
                     }
                     return a.line_start < b.line_start;
                   });
  return table;
}

const PdbLineEntry* find_pdb_line(const PdbLineTable& table, std::uint16_t section,
                                  std::uint32_t offset) {
  const PdbLineEntry* best = nullptr;
  for (const PdbLineEntry& entry : table.entries) {
    if (entry.section < section) {
      continue;
    }
    if (entry.section > section) {
      break;
    }
    if (entry.offset <= offset) {
      best = &entry;
    } else {
      break;
    }
  }
  return best;
}

}  // namespace donkey
