#include "donkey/binary/dwarf_line.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

// DWARF line-number standard opcodes.
constexpr std::uint8_t kLnsCopy = 1;
constexpr std::uint8_t kLnsAdvancePc = 2;
constexpr std::uint8_t kLnsAdvanceLine = 3;
constexpr std::uint8_t kLnsSetFile = 4;
constexpr std::uint8_t kLnsSetColumn = 5;
constexpr std::uint8_t kLnsNegateStmt = 6;
constexpr std::uint8_t kLnsSetBasicBlock = 7;
constexpr std::uint8_t kLnsConstAddPc = 8;
constexpr std::uint8_t kLnsFixedAdvancePc = 9;
constexpr std::uint8_t kLnsSetPrologueEnd = 10;
constexpr std::uint8_t kLnsSetEpilogueBegin = 11;
constexpr std::uint8_t kLnsSetIsa = 12;

// DWARF line-number extended opcodes.
constexpr std::uint8_t kLneEndSequence = 1;
constexpr std::uint8_t kLneSetAddress = 2;
constexpr std::uint8_t kLneDefineFile = 3;
constexpr std::uint8_t kLneSetDiscriminator = 4;

// DWARF 5 line-table header entry content types.
constexpr std::uint64_t kLnctPath = 1;
constexpr std::uint64_t kLnctDirectoryIndex = 2;

// DWARF forms used in DWARF 5 `.debug_line` headers.
constexpr std::uint64_t kFormBlock1 = 0x0a;
constexpr std::uint64_t kFormBlock2 = 0x03;
constexpr std::uint64_t kFormBlock4 = 0x04;
constexpr std::uint64_t kFormBlock = 0x09;
constexpr std::uint64_t kFormData1 = 0x0b;
constexpr std::uint64_t kFormData2 = 0x05;
constexpr std::uint64_t kFormData4 = 0x06;
constexpr std::uint64_t kFormData8 = 0x07;
constexpr std::uint64_t kFormData16 = 0x1e;
constexpr std::uint64_t kFormString = 0x08;
constexpr std::uint64_t kFormSdata = 0x0d;
constexpr std::uint64_t kFormStrp = 0x0e;
constexpr std::uint64_t kFormUdata = 0x0f;
constexpr std::uint64_t kFormLineStrp = 0x1f;

struct Reader {
  std::span<const std::byte> data;
  std::size_t pos = 0;
  std::size_t end = 0;

  [[nodiscard]] std::size_t remaining() const noexcept { return pos <= end ? end - pos : 0; }

  bool read_u8(std::uint8_t& out) {
    if (remaining() < 1) {
      return false;
    }
    out = static_cast<std::uint8_t>(data[pos++]);
    return true;
  }

  bool read_u16(std::uint16_t& out) {
    if (remaining() < 2) {
      return false;
    }
    out = static_cast<std::uint16_t>(
        static_cast<unsigned int>(static_cast<std::uint8_t>(data[pos])) |
        (static_cast<unsigned int>(static_cast<std::uint8_t>(data[pos + 1])) << 8U));
    pos += 2;
    return true;
  }

  bool read_u32(std::uint32_t& out) {
    if (remaining() < 4) {
      return false;
    }
    std::uint32_t v = 0;
    for (unsigned i = 0; i < 4; ++i) {
      v |= static_cast<std::uint32_t>(static_cast<std::uint8_t>(data[pos + i])) << (8U * i);
    }
    pos += 4;
    out = v;
    return true;
  }

  bool read_u64(std::uint64_t& out) {
    if (remaining() < 8) {
      return false;
    }
    std::uint64_t v = 0;
    for (unsigned i = 0; i < 8; ++i) {
      v |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(data[pos + i])) << (8U * i);
    }
    pos += 8;
    out = v;
    return true;
  }

  bool read_offset(bool is_dwarf64, std::uint64_t& out) {
    if (is_dwarf64) {
      return read_u64(out);
    }
    std::uint32_t v = 0;
    if (!read_u32(v)) {
      return false;
    }
    out = v;
    return true;
  }

  bool read_addr(std::uint8_t addr_size, std::uint64_t& out) {
    if (addr_size == 4) {
      std::uint32_t v = 0;
      if (!read_u32(v)) {
        return false;
      }
      out = v;
      return true;
    }
    if (addr_size == 8) {
      return read_u64(out);
    }
    return false;
  }

  bool skip(std::size_t count) {
    if (remaining() < count) {
      return false;
    }
    pos += count;
    return true;
  }

  bool read_cstring(std::string& out, std::size_t max_len = 4096) {
    out.clear();
    while (pos < end) {
      const char ch = static_cast<char>(data[pos++]);
      if (ch == '\0') {
        return true;
      }
      if (out.size() >= max_len) {
        return false;
      }
      out.push_back(ch);
    }
    return false;
  }

  bool read_uleb128(std::uint64_t& out) {
    out = 0;
    unsigned shift = 0;
    for (int i = 0; i < 10; ++i) {
      std::uint8_t byte = 0;
      if (!read_u8(byte)) {
        return false;
      }
      if (shift == 63 && (byte & 0x7eU) != 0) {
        return false;  // overflow past 64 bits
      }
      out |= static_cast<std::uint64_t>(byte & 0x7fU) << shift;
      if ((byte & 0x80U) == 0) {
        return true;
      }
      shift += 7;
    }
    return false;
  }

  bool read_sleb128(std::int64_t& out) {
    std::uint64_t result = 0;
    unsigned shift = 0;
    std::uint8_t byte = 0;
    for (int i = 0; i < 10; ++i) {
      if (!read_u8(byte)) {
        return false;
      }
      if (i == 9) {
        const std::uint8_t sign_bit = (byte & 0x01U);
        const std::uint8_t upper = (byte & 0xfeU);
        if ((sign_bit == 0 && upper != 0) || (sign_bit == 1 && upper != 0x7eU)) {
          return false;
        }
      }
      result |= static_cast<std::uint64_t>(byte & 0x7fU) << shift;
      shift += 7;
      if ((byte & 0x80U) == 0) {
        if (shift < 64 && (byte & 0x40U) != 0) {
          result |= (~std::uint64_t{0}) << shift;
        }
        out = static_cast<std::int64_t>(result);
        return true;
      }
    }
    return false;
  }
};

bool read_cstr_at(std::span<const std::byte> strtab, std::uint64_t offset, std::string& out,
                  std::size_t max_len = 4096) {
  if (offset >= strtab.size()) {
    return false;
  }
  out.clear();
  for (std::size_t i = static_cast<std::size_t>(offset); i < strtab.size(); ++i) {
    const char ch = static_cast<char>(strtab[i]);
    if (ch == '\0') {
      return true;
    }
    if (out.size() >= max_len) {
      return false;
    }
    out.push_back(ch);
  }
  return false;
}

struct FormatPair {
  std::uint64_t content_type = 0;
  std::uint64_t form = 0;
};

bool read_format_list(Reader& r, std::vector<FormatPair>& out) {
  std::uint8_t count = 0;
  if (!r.read_u8(count)) {
    return false;
  }
  out.clear();
  out.reserve(count);
  for (std::uint8_t i = 0; i < count; ++i) {
    FormatPair pair;
    if (!r.read_uleb128(pair.content_type) || !r.read_uleb128(pair.form)) {
      return false;
    }
    out.push_back(pair);
  }
  return true;
}

bool read_v5_form_value(Reader& r, std::uint64_t form, bool is_dwarf64,
                        std::span<const std::byte> line_str, std::span<const std::byte> debug_str,
                        std::string& str_out, std::uint64_t& u64_out, bool& is_str) {
  is_str = false;
  str_out.clear();
  u64_out = 0;
  switch (form) {
    case kFormString:
      is_str = true;
      return r.read_cstring(str_out);
    case kFormLineStrp: {
      std::uint64_t off = 0;
      if (!r.read_offset(is_dwarf64, off) || !read_cstr_at(line_str, off, str_out)) {
        return false;
      }
      is_str = true;
      return true;
    }
    case kFormStrp: {
      std::uint64_t off = 0;
      if (!r.read_offset(is_dwarf64, off)) {
        return false;
      }
      if (!debug_str.empty()) {
        if (!read_cstr_at(debug_str, off, str_out)) {
          return false;
        }
        is_str = true;
        return true;
      }
      u64_out = off;
      return true;
    }
    case kFormData1: {
      std::uint8_t v = 0;
      if (!r.read_u8(v)) {
        return false;
      }
      u64_out = v;
      return true;
    }
    case kFormData2: {
      std::uint16_t v = 0;
      if (!r.read_u16(v)) {
        return false;
      }
      u64_out = v;
      return true;
    }
    case kFormData4: {
      std::uint32_t v = 0;
      if (!r.read_u32(v)) {
        return false;
      }
      u64_out = v;
      return true;
    }
    case kFormData8:
      return r.read_u64(u64_out);
    case kFormData16:
      return r.skip(16);
    case kFormUdata:
      return r.read_uleb128(u64_out);
    case kFormSdata: {
      std::int64_t v = 0;
      if (!r.read_sleb128(v)) {
        return false;
      }
      u64_out = static_cast<std::uint64_t>(v);
      return true;
    }
    case kFormBlock1: {
      std::uint8_t len = 0;
      return r.read_u8(len) && r.skip(len);
    }
    case kFormBlock2: {
      std::uint16_t len = 0;
      return r.read_u16(len) && r.skip(len);
    }
    case kFormBlock4: {
      std::uint32_t len = 0;
      return r.read_u32(len) && r.skip(len);
    }
    case kFormBlock: {
      std::uint64_t len = 0;
      return r.read_uleb128(len) && len <= r.remaining() && r.skip(static_cast<std::size_t>(len));
    }
    default:
      return false;
  }
}

void resolve_file_strings(const DwarfLineTable& table, std::uint64_t file_index,
                          std::string& dir_out, std::string& file_out) {
  dir_out.clear();
  file_out.clear();
  std::size_t idx = 0;
  if (table.version >= 5) {
    if (file_index >= table.files.size()) {
      return;
    }
    idx = static_cast<std::size_t>(file_index);
    const DwarfLineFile& f = table.files[idx];
    file_out = f.name;
    if (f.directory_index < table.directories.size()) {
      dir_out = table.directories[f.directory_index];
    }
  } else {
    // DWARF 2-4 file indices are 1-based; directory_index 1 maps to directories[0].
    if (file_index == 0 || file_index > table.files.size()) {
      return;
    }
    idx = static_cast<std::size_t>(file_index - 1);
    const DwarfLineFile& f = table.files[idx];
    file_out = f.name;
    if (f.directory_index > 0 && f.directory_index <= table.directories.size()) {
      dir_out = table.directories[static_cast<std::size_t>(f.directory_index - 1)];
    }
  }
}

struct LineState {
  std::uint64_t address = 0;
  std::uint64_t op_index = 0;
  std::uint64_t file = 1;
  std::int64_t line = 1;
  std::uint64_t column = 0;
  bool is_stmt = false;
  bool basic_block = false;
  bool end_sequence = false;
  bool prologue_end = false;
  bool epilogue_begin = false;
  std::uint64_t isa = 0;
  std::uint64_t discriminator = 0;

  void reset(bool default_is_stmt) {
    address = 0;
    op_index = 0;
    file = 1;
    line = 1;
    column = 0;
    is_stmt = default_is_stmt;
    basic_block = false;
    end_sequence = false;
    prologue_end = false;
    epilogue_begin = false;
    isa = 0;
    discriminator = 0;
  }
};

bool advance_pc(LineState& state, std::uint64_t op_advance, std::uint8_t min_insn_len,
                std::uint8_t max_ops_per_insn) {
  const std::uint64_t total_ops =
      state.op_index > std::numeric_limits<std::uint64_t>::max() - op_advance
          ? 0
          : state.op_index + op_advance;
  if (total_ops == 0 && op_advance > 0) {
    return false;
  }
  const std::uint64_t addr_steps = total_ops / max_ops_per_insn;
  const std::uint64_t new_op_index = total_ops % max_ops_per_insn;
  std::uint64_t delta = 0;
  if (checked::mul_overflow(static_cast<std::uint64_t>(min_insn_len), addr_steps, delta) ||
      checked::add_overflow(state.address, delta, state.address)) {
    return false;
  }
  state.op_index = new_op_index;
  return true;
}

bool add_i64_checked(std::int64_t a, std::int64_t b, std::int64_t& out) noexcept {
  if (b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) {
    return false;
  }
  if (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b) {
    return false;
  }
  out = a + b;
  return true;
}

}  // namespace

Result<std::vector<DwarfLineTable>> parse_dwarf_line_tables(
    std::span<const std::byte> debug_line, std::span<const std::byte> debug_line_str,
    const DwarfLineLimits& limits, std::span<const std::byte> debug_str) {
  if (debug_line.size() > limits.max_bytes) {
    return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                   ".debug_line exceeds max_bytes limit");
  }

  std::vector<DwarfLineTable> tables;
  std::size_t unit_offset = 0;
  std::size_t total_entries = 0;
  std::size_t total_steps = 0;
  std::size_t total_retained_bytes = 0;

  while (unit_offset < debug_line.size()) {
    if (tables.size() >= limits.max_units) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                     ".debug_line exceeds max_units limit");
    }

    Reader len_reader{debug_line, unit_offset, debug_line.size()};
    std::uint32_t initial_len32 = 0;
    if (!len_reader.read_u32(initial_len32)) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                     "truncated .debug_line unit length");
    }
    bool is_dwarf64 = false;
    std::uint64_t unit_length = initial_len32;
    if (initial_len32 == 0xffffffffU) {
      is_dwarf64 = true;
      if (!len_reader.read_u64(unit_length)) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                       "truncated DWARF64 .debug_line unit length");
      }
    } else if (initial_len32 >= 0xfffffff0U) {
      return make_error<std::vector<DwarfLineTable>>(
          Status::Unsupported, "dwarf_line.reserved_length", "reserved .debug_line initial length");
    }
    if (unit_length > len_reader.remaining()) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                     ".debug_line unit extends past section end");
    }
    const std::size_t unit_end = len_reader.pos + static_cast<std::size_t>(unit_length);
    unit_offset = unit_end;

    Reader r{debug_line, len_reader.pos, unit_end};
    DwarfLineTable table;
    table.is_dwarf64 = is_dwarf64;
    if (!r.read_u16(table.version)) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                     "truncated .debug_line version");
    }
    if (table.version < 2 || table.version > 5) {
      return make_error<std::vector<DwarfLineTable>>(Status::Unsupported,
                                                     "dwarf_line.unsupported_version",
                                                     "only DWARF versions 2-5 are supported");
    }
    if (table.version >= 5) {
      std::uint8_t seg_size = 0;
      if (!r.read_u8(table.address_size) || !r.read_u8(seg_size)) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                       "truncated DWARF5 address/segment size");
      }
      if (seg_size != 0) {
        return make_error<std::vector<DwarfLineTable>>(
            Status::Unsupported, "dwarf_line.segment_selector",
            "non-zero segment_selector_size unsupported");
      }
      if (table.address_size != 4 && table.address_size != 8) {
        return make_error<std::vector<DwarfLineTable>>(Status::Unsupported,
                                                       "dwarf_line.address_size",
                                                       "only 4- or 8-byte addresses are supported");
      }
    }

    std::uint64_t header_length = 0;
    if (!r.read_offset(is_dwarf64, header_length) || header_length > r.remaining()) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                     "invalid .debug_line header_length");
    }
    const std::size_t program_start = r.pos + static_cast<std::size_t>(header_length);
    if (program_start > unit_end) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                     ".debug_line header extends past unit end");
    }

    Reader hr{debug_line, r.pos, program_start};
    std::uint8_t min_insn_len = 0;
    std::uint8_t max_ops_per_insn = 1;
    std::uint8_t default_is_stmt_u8 = 0;
    std::uint8_t line_base_u8 = 0;
    std::uint8_t line_range = 0;
    std::uint8_t opcode_base = 0;
    if (!hr.read_u8(min_insn_len) || min_insn_len == 0) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.malformed",
                                                     "invalid minimum_instruction_length");
    }
    if (table.version >= 4) {
      if (!hr.read_u8(max_ops_per_insn) || max_ops_per_insn == 0) {
        return make_error<std::vector<DwarfLineTable>>(
            Status::InvalidInput, "dwarf_line.malformed",
            "invalid maximum_operations_per_instruction");
      }
    }
    if (!hr.read_u8(default_is_stmt_u8) || !hr.read_u8(line_base_u8) || !hr.read_u8(line_range) ||
        !hr.read_u8(opcode_base)) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                     "truncated .debug_line header fields");
    }
    const std::int8_t line_base = static_cast<std::int8_t>(line_base_u8);
    if (opcode_base == 0 || line_range == 0) {
      return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.malformed",
                                                     "invalid opcode_base or line_range");
    }
    const bool default_is_stmt = (default_is_stmt_u8 != 0);

    std::vector<std::uint8_t> std_opcode_lengths(static_cast<std::size_t>(opcode_base - 1));
    for (std::uint8_t& len : std_opcode_lengths) {
      if (!hr.read_u8(len)) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.truncated",
                                                       "truncated standard_opcode_lengths");
      }
    }

    if (table.version >= 5) {
      std::vector<FormatPair> dir_formats;
      if (!read_format_list(hr, dir_formats)) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.malformed",
                                                       "invalid DWARF5 directory_entry_format");
      }
      std::uint64_t dir_count = 0;
      if (!hr.read_uleb128(dir_count) || dir_count > limits.max_directories) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                       "invalid DWARF5 directories_count");
      }
      if (dir_count > 0 && dir_formats.empty()) {
        return make_error<std::vector<DwarfLineTable>>(
            Status::InvalidInput, "dwarf_line.malformed",
            "nonzero DWARF5 directories_count with empty format list");
      }
      table.directories.reserve(static_cast<std::size_t>(dir_count));
      for (std::uint64_t d = 0; d < dir_count; ++d) {
        std::string dir_path;
        for (const FormatPair& fmt : dir_formats) {
          std::string sval;
          std::uint64_t uval = 0;
          bool is_str = false;
          if (!read_v5_form_value(hr, fmt.form, is_dwarf64, debug_line_str, debug_str, sval, uval,
                                  is_str)) {
            return make_error<std::vector<DwarfLineTable>>(
                Status::InvalidInput, "dwarf_line.malformed", "invalid DWARF5 directory entry");
          }
          if (fmt.content_type == kLnctPath) {
            if (!is_str && fmt.form == kFormStrp) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::Unsupported, "dwarf_line.unsupported_form",
                  "DW_LNCT_path with DW_FORM_strp requires .debug_str");
            }
            if (is_str) {
              dir_path = std::move(sval);
            }
          }
        }
        table.directories.push_back(std::move(dir_path));
      }

      std::vector<FormatPair> file_formats;
      if (!read_format_list(hr, file_formats)) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.malformed",
                                                       "invalid DWARF5 file_name_entry_format");
      }
      std::uint64_t file_count = 0;
      if (!hr.read_uleb128(file_count) || file_count > limits.max_files) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                       "invalid DWARF5 file_names_count");
      }
      if (file_count > 0 && file_formats.empty()) {
        return make_error<std::vector<DwarfLineTable>>(
            Status::InvalidInput, "dwarf_line.malformed",
            "nonzero DWARF5 file_names_count with empty format list");
      }
      table.files.reserve(static_cast<std::size_t>(file_count));
      for (std::uint64_t f = 0; f < file_count; ++f) {
        DwarfLineFile entry;
        for (const FormatPair& fmt : file_formats) {
          std::string sval;
          std::uint64_t uval = 0;
          bool is_str = false;
          if (!read_v5_form_value(hr, fmt.form, is_dwarf64, debug_line_str, debug_str, sval, uval,
                                  is_str)) {
            return make_error<std::vector<DwarfLineTable>>(
                Status::InvalidInput, "dwarf_line.malformed", "invalid DWARF5 file entry");
          }
          if (fmt.content_type == kLnctPath) {
            if (!is_str && fmt.form == kFormStrp) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::Unsupported, "dwarf_line.unsupported_form",
                  "DW_LNCT_path with DW_FORM_strp requires .debug_str");
            }
            if (is_str) {
              entry.name = std::move(sval);
            }
          } else if (fmt.content_type == kLnctDirectoryIndex && !is_str) {
            entry.directory_index = uval;
          }
        }
        table.files.push_back(std::move(entry));
      }
    } else {
      // DWARF 2-4 include_directories (NUL-terminated sequence ending in empty string).
      while (true) {
        std::string dir;
        if (!hr.read_cstring(dir)) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.truncated", "truncated include_directories");
        }
        if (dir.empty()) {
          break;
        }
        if (table.directories.size() >= limits.max_directories) {
          return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                         "too many include_directories");
        }
        table.directories.push_back(std::move(dir));
      }
      // DWARF 2-4 file_names.
      while (true) {
        DwarfLineFile f;
        if (!hr.read_cstring(f.name)) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.truncated", "truncated file_names");
        }
        if (f.name.empty()) {
          break;
        }
        std::uint64_t mtime = 0;
        std::uint64_t fsize = 0;
        if (!hr.read_uleb128(f.directory_index) || !hr.read_uleb128(mtime) ||
            !hr.read_uleb128(fsize)) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.truncated", "truncated file_names metadata");
        }
        if (table.files.size() >= limits.max_files) {
          return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                         "too many file_names entries");
        }
        table.files.push_back(std::move(f));
      }
    }

    // Run line-number program state machine.
    Reader pr{debug_line, program_start, unit_end};
    LineState state;
    state.reset(default_is_stmt);
    bool sequence_open = false;

    auto emit_row = [&]() -> bool {
      if (total_entries >= limits.max_entries) {
        return false;
      }
      std::string dir_str;
      std::string file_str;
      resolve_file_strings(table, state.file, dir_str, file_str);
      const std::size_t add_bytes = dir_str.size() + file_str.size();
      if (add_bytes > limits.max_retained_string_bytes - total_retained_bytes) {
        return false;
      }
      total_retained_bytes += add_bytes;
      DwarfLineEntry row;
      row.address = state.address;
      row.file_index = state.file;
      row.line = state.line;
      row.column = state.column;
      row.is_stmt = state.is_stmt;
      row.basic_block = state.basic_block;
      row.end_sequence = state.end_sequence;
      row.prologue_end = state.prologue_end;
      row.epilogue_begin = state.epilogue_begin;
      row.isa = state.isa;
      row.discriminator = state.discriminator;
      row.directory = std::move(dir_str);
      row.file_name = std::move(file_str);
      sequence_open = !row.end_sequence;
      table.entries.push_back(std::move(row));
      ++total_entries;
      return true;
    };

    while (pr.pos < pr.end) {
      if (++total_steps > limits.max_program_steps) {
        return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                       ".debug_line exceeds max_program_steps");
      }
      std::uint8_t opcode = 0;
      if (!pr.read_u8(opcode)) {
        break;
      }
      if (opcode == 0) {
        // Extended opcode.
        std::uint64_t ext_len = 0;
        if (!pr.read_uleb128(ext_len) || ext_len == 0 || ext_len > pr.remaining()) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.malformed", "invalid extended opcode length");
        }
        const std::size_t ext_end = pr.pos + static_cast<std::size_t>(ext_len);
        std::uint8_t ext_op = 0;
        if (!pr.read_u8(ext_op)) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.truncated", "truncated extended opcode");
        }
        switch (ext_op) {
          case kLneEndSequence:
            state.end_sequence = true;
            if (!emit_row()) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.limit", "exceeded max_entries limit");
            }
            state.reset(default_is_stmt);
            break;
          case kLneSetAddress: {
            const std::size_t addr_bytes = ext_end - pr.pos;
            if (addr_bytes != 4 && addr_bytes != 8) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::Unsupported, "dwarf_line.address_size",
                  "DW_LNE_set_address requires 4- or 8-byte address");
            }
            if (!pr.read_addr(static_cast<std::uint8_t>(addr_bytes), state.address)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.truncated", "truncated DW_LNE_set_address");
            }
            state.op_index = 0;
            break;
          }
          case kLneDefineFile: {
            DwarfLineFile f;
            std::uint64_t mtime = 0;
            std::uint64_t fsize = 0;
            if (!pr.read_cstring(f.name) || !pr.read_uleb128(f.directory_index) ||
                !pr.read_uleb128(mtime) || !pr.read_uleb128(fsize) || pr.pos > ext_end) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "malformed DW_LNE_define_file");
            }
            if (table.files.size() >= limits.max_files) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.limit", "too many file_names entries");
            }
            table.files.push_back(std::move(f));
            break;
          }
          case kLneSetDiscriminator:
            if (!pr.read_uleb128(state.discriminator) || pr.pos > ext_end) {
              return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput,
                                                             "dwarf_line.malformed",
                                                             "malformed DW_LNE_set_discriminator");
            }
            break;
          default:
            break;
        }
        pr.pos = ext_end;
      } else if (opcode < opcode_base) {
        switch (opcode) {
          case kLnsCopy:
            if (!emit_row()) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.limit", "exceeded max_entries limit");
            }
            state.discriminator = 0;
            state.basic_block = false;
            state.prologue_end = false;
            state.epilogue_begin = false;
            break;
          case kLnsAdvancePc: {
            std::uint64_t op_adv = 0;
            if (!pr.read_uleb128(op_adv) ||
                !advance_pc(state, op_adv, min_insn_len, max_ops_per_insn)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_advance_pc");
            }
            break;
          }
          case kLnsAdvanceLine: {
            std::int64_t delta = 0;
            if (!pr.read_sleb128(delta) || !add_i64_checked(state.line, delta, state.line)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_advance_line");
            }
            break;
          }
          case kLnsSetFile:
            if (!pr.read_uleb128(state.file)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_set_file");
            }
            break;
          case kLnsSetColumn:
            if (!pr.read_uleb128(state.column)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_set_column");
            }
            break;
          case kLnsNegateStmt:
            state.is_stmt = !state.is_stmt;
            break;
          case kLnsSetBasicBlock:
            state.basic_block = true;
            break;
          case kLnsConstAddPc: {
            const std::uint64_t op_adv = (255U - opcode_base) / line_range;
            if (!advance_pc(state, op_adv, min_insn_len, max_ops_per_insn)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_const_add_pc");
            }
            break;
          }
          case kLnsFixedAdvancePc: {
            std::uint16_t delta = 0;
            if (!pr.read_u16(delta) ||
                checked::add_overflow(state.address, static_cast<std::uint64_t>(delta),
                                      state.address)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_fixed_advance_pc");
            }
            state.op_index = 0;
            break;
          }
          case kLnsSetPrologueEnd:
            state.prologue_end = true;
            break;
          case kLnsSetEpilogueBegin:
            state.epilogue_begin = true;
            break;
          case kLnsSetIsa:
            if (!pr.read_uleb128(state.isa)) {
              return make_error<std::vector<DwarfLineTable>>(
                  Status::InvalidInput, "dwarf_line.malformed", "invalid DW_LNS_set_isa");
            }
            break;
          default: {
            const std::uint8_t n_args = std_opcode_lengths[opcode - 1];
            for (std::uint8_t a = 0; a < n_args; ++a) {
              std::uint64_t ignored = 0;
              if (!pr.read_uleb128(ignored)) {
                return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput,
                                                               "dwarf_line.malformed",
                                                               "invalid unknown standard opcode");
              }
            }
            break;
          }
        }
      } else {
        // Special opcode.
        const std::uint32_t adjusted = static_cast<std::uint32_t>(opcode - opcode_base);
        const std::uint64_t op_adv = adjusted / line_range;
        const std::int64_t line_inc =
            static_cast<std::int64_t>(line_base) + static_cast<std::int64_t>(adjusted % line_range);
        if (!advance_pc(state, op_adv, min_insn_len, max_ops_per_insn)) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.malformed", "special opcode address overflow");
        }
        if (!add_i64_checked(state.line, line_inc, state.line)) {
          return make_error<std::vector<DwarfLineTable>>(
              Status::InvalidInput, "dwarf_line.malformed", "special opcode line overflow");
        }
        if (!emit_row()) {
          return make_error<std::vector<DwarfLineTable>>(Status::InvalidInput, "dwarf_line.limit",
                                                         "exceeded max_entries limit");
        }
        state.basic_block = false;
        state.prologue_end = false;
        state.epilogue_begin = false;
        state.discriminator = 0;
      }
    }

    if (sequence_open) {
      return make_error<std::vector<DwarfLineTable>>(
          Status::InvalidInput, "dwarf_line.malformed",
          ".debug_line sequence missing DW_LNE_end_sequence");
    }

    // Preserve program order for rows at the same address, and place end_sequence markers
    // before new active rows at the same address so lookups land on the new sequence.
    std::stable_sort(table.entries.begin(), table.entries.end(),
                     [](const DwarfLineEntry& a, const DwarfLineEntry& b) {
                       if (a.address != b.address) {
                         return a.address < b.address;
                       }
                       return a.end_sequence && !b.end_sequence;
                     });
    tables.push_back(std::move(table));
  }

  return tables;
}

const DwarfLineEntry* find_dwarf_line(const std::vector<DwarfLineTable>& tables,
                                      std::uint64_t address) {
  const DwarfLineEntry* best = nullptr;
  for (const DwarfLineTable& table : tables) {
    if (table.entries.empty()) {
      continue;
    }
    const auto it = std::upper_bound(
        table.entries.begin(), table.entries.end(), address,
        [](std::uint64_t addr, const DwarfLineEntry& e) { return addr < e.address; });
    if (it == table.entries.begin()) {
      continue;
    }
    const DwarfLineEntry& candidate = *std::prev(it);
    if (candidate.end_sequence) {
      continue;
    }
    if (best == nullptr || candidate.address >= best->address) {
      best = &candidate;
    }
  }
  return best;
}

}  // namespace donkey
