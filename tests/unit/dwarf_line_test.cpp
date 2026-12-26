#include "donkey/binary/dwarf_line.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace donkey {
namespace {

void append_u8(std::vector<std::byte>& out, std::uint8_t v) {
  out.push_back(static_cast<std::byte>(v));
}

void append_u16(std::vector<std::byte>& out, std::uint16_t v) {
  append_u8(out, static_cast<std::uint8_t>(v & 0xffU));
  append_u8(out, static_cast<std::uint8_t>((v >> 8U) & 0xffU));
}

void append_u32(std::vector<std::byte>& out, std::uint32_t v) {
  for (unsigned i = 0; i < 4; ++i) {
    append_u8(out, static_cast<std::uint8_t>((v >> (8U * i)) & 0xffU));
  }
}

void append_u64(std::vector<std::byte>& out, std::uint64_t v) {
  for (unsigned i = 0; i < 8; ++i) {
    append_u8(out, static_cast<std::uint8_t>((v >> (8U * i)) & 0xffU));
  }
}

void append_cstr(std::vector<std::byte>& out, const std::string& s) {
  for (char ch : s) {
    append_u8(out, static_cast<std::uint8_t>(ch));
  }
  append_u8(out, 0);
}

void append_set_address(std::vector<std::byte>& out, std::uint64_t addr) {
  append_u8(out, 0);  // extended
  append_u8(out, 9);  // length = 1 + 8
  append_u8(out, 2);  // DW_LNE_set_address
  append_u64(out, addr);
}

void append_end_sequence(std::vector<std::byte>& out) {
  append_u8(out, 0);  // extended
  append_u8(out, 1);  // length
  append_u8(out, 1);  // DW_LNE_end_sequence
}

TEST(DwarfLine, ParsesDwarf4LineTableAndResolvesAddresses) {
  std::vector<std::byte> header;
  append_u8(header, 1);                              // minimum_instruction_length
  append_u8(header, 1);                              // maximum_operations_per_instruction
  append_u8(header, 1);                              // default_is_stmt
  append_u8(header, static_cast<std::uint8_t>(-5));  // line_base = -5
  append_u8(header, 14);                             // line_range = 14
  append_u8(header, 13);                             // opcode_base = 13
  // standard_opcode_lengths[0..11]
  for (std::uint8_t len : {0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1}) {
    append_u8(header, len);
  }
  append_cstr(header, "/src");
  append_u8(header, 0);  // end directories
  append_cstr(header, "main.c");
  append_u8(header, 1);  // dir index (1-based)
  append_u8(header, 0);  // mtime
  append_u8(header, 0);  // size
  append_u8(header, 0);  // end files

  std::vector<std::byte> prog;
  append_set_address(prog, 0x401000);
  append_u8(prog, 3);   // DW_LNS_advance_line
  append_u8(prog, 9);   // +9 -> line 10
  append_u8(prog, 1);   // DW_LNS_copy (0x401000 -> line 10)
  append_u8(prog, 2);   // DW_LNS_advance_pc
  append_u8(prog, 16);  // 0x401010
  append_u8(prog, 3);   // DW_LNS_advance_line
  append_u8(prog, 5);   // +5 -> line 15
  append_u8(prog, 1);   // DW_LNS_copy (0x401010 -> line 15)
  append_u8(prog, 2);   // DW_LNS_advance_pc
  append_u8(prog, 16);  // 0x401020
  append_end_sequence(prog);

  std::vector<std::byte> unit;
  append_u32(unit, static_cast<std::uint32_t>(2 + 4 + header.size() + prog.size()));
  append_u16(unit, 4);  // version 4
  append_u32(unit, static_cast<std::uint32_t>(header.size()));
  unit.insert(unit.end(), header.begin(), header.end());
  unit.insert(unit.end(), prog.begin(), prog.end());

  auto parsed = parse_dwarf_line_tables(unit);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().size(), 1U);
  EXPECT_EQ(parsed.value()[0].version, 4U);
  ASSERT_EQ(parsed.value()[0].entries.size(), 3U);

  const DwarfLineEntry* e0 = find_dwarf_line(parsed.value(), 0x401000);
  ASSERT_NE(e0, nullptr);
  EXPECT_EQ(e0->directory, "/src");
  EXPECT_EQ(e0->file_name, "main.c");
  EXPECT_EQ(e0->line, 10);

  const DwarfLineEntry* e_mid = find_dwarf_line(parsed.value(), 0x401014);
  ASSERT_NE(e_mid, nullptr);
  EXPECT_EQ(e_mid->line, 15);

  EXPECT_EQ(find_dwarf_line(parsed.value(), 0x400fff), nullptr);
  EXPECT_EQ(find_dwarf_line(parsed.value(), 0x401020), nullptr);  // end_sequence
}

TEST(DwarfLine, ParsesDwarf5LineTableWithLineStrpAndMd5) {
  std::vector<std::byte> line_str;
  const std::uint32_t dir_off = 0;
  append_cstr(line_str, "/opt/app");
  const std::uint32_t file_off = static_cast<std::uint32_t>(line_str.size());
  append_cstr(line_str, "app.cpp");

  std::vector<std::byte> header;
  append_u8(header, 1);  // minimum_instruction_length
  append_u8(header, 1);  // maximum_operations_per_instruction
  append_u8(header, 1);  // default_is_stmt
  append_u8(header, static_cast<std::uint8_t>(-5));
  append_u8(header, 14);
  append_u8(header, 13);
  for (std::uint8_t len : {0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1}) {
    append_u8(header, len);
  }
  // Directories: 1 format (DW_LNCT_path, DW_FORM_line_strp), 1 entry.
  append_u8(header, 1);
  append_u8(header, 1);     // DW_LNCT_path
  append_u8(header, 0x1f);  // DW_FORM_line_strp
  append_u8(header, 1);     // count = 1
  append_u32(header, dir_off);
  // Files: 3 formats (path, dir_index, md5), 1 entry.
  append_u8(header, 3);
  append_u8(header, 1);     // DW_LNCT_path
  append_u8(header, 0x1f);  // DW_FORM_line_strp
  append_u8(header, 2);     // DW_LNCT_directory_index
  append_u8(header, 0x0f);  // DW_FORM_udata
  append_u8(header, 5);     // DW_LNCT_MD5
  append_u8(header, 0x1e);  // DW_FORM_data16
  append_u8(header, 1);     // count = 1
  append_u32(header, file_off);
  append_u8(header, 0);  // directory_index = 0 (0-based in DWARF 5)
  for (int i = 0; i < 16; ++i) {
    append_u8(header, static_cast<std::uint8_t>(i));
  }

  std::vector<std::byte> prog;
  append_set_address(prog, 0x1000);
  append_u8(prog, 4);   // DW_LNS_set_file
  append_u8(prog, 0);   // 0-based file 0
  append_u8(prog, 3);   // DW_LNS_advance_line
  append_u8(prog, 41);  // +41 -> line 42
  append_u8(prog, 1);   // DW_LNS_copy
  append_u8(prog, 2);   // DW_LNS_advance_pc
  append_u8(prog, 16);  // 0x1010 (exclusive end_sequence)
  append_end_sequence(prog);

  std::vector<std::byte> unit;
  append_u32(unit, static_cast<std::uint32_t>(2 + 1 + 1 + 4 + header.size() + prog.size()));
  append_u16(unit, 5);  // version 5
  append_u8(unit, 8);   // address_size
  append_u8(unit, 0);   // segment_selector_size
  append_u32(unit, static_cast<std::uint32_t>(header.size()));
  unit.insert(unit.end(), header.begin(), header.end());
  unit.insert(unit.end(), prog.begin(), prog.end());

  auto parsed = parse_dwarf_line_tables(unit, line_str);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().size(), 1U);
  EXPECT_EQ(parsed.value()[0].version, 5U);
  const DwarfLineEntry* e = find_dwarf_line(parsed.value(), 0x1000);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->directory, "/opt/app");
  EXPECT_EQ(e->file_name, "app.cpp");
  EXPECT_EQ(e->line, 42);
}

TEST(DwarfLine, RejectsTruncatedUnsupportedAndMalformedHeaders) {
  std::vector<std::byte> short_buf{std::byte{0x01}, std::byte{0x02}};
  EXPECT_FALSE(parse_dwarf_line_tables(short_buf).has_value());

  // Unsupported version 6.
  std::vector<std::byte> bad_ver;
  append_u32(bad_ver, 2);
  append_u16(bad_ver, 6);
  EXPECT_FALSE(parse_dwarf_line_tables(bad_ver).has_value());

  // Non-zero segment_selector_size in DWARF 5.
  std::vector<std::byte> bad_seg;
  append_u32(bad_seg, 8);
  append_u16(bad_seg, 5);
  append_u8(bad_seg, 8);
  append_u8(bad_seg, 2);
  append_u32(bad_seg, 0);
  EXPECT_FALSE(parse_dwarf_line_tables(bad_seg).has_value());

  // line_range == 0 with otherwise complete DWARF 4 header must fail with dwarf_line.malformed.
  std::vector<std::byte> bad_range;
  append_u32(bad_range, 25);  // unit_length: 2 (ver) + 4 (hdr_len) + 19 (header bytes)
  append_u16(bad_range, 4);   // version
  append_u32(bad_range, 19);  // header_length: 5 fields + 12 std opcode lens + dir\0 + file\0
  append_u8(bad_range, 1);    // min_insn_len
  append_u8(bad_range, 1);    // max_ops
  append_u8(bad_range, 1);    // default_is_stmt
  append_u8(bad_range, 0);    // line_base
  append_u8(bad_range, 0);    // line_range = 0 (invalid)
  append_u8(bad_range, 13);   // opcode_base
  for (int i = 0; i < 12; ++i) {
    append_u8(bad_range, 0);  // standard_opcode_lengths
  }
  append_u8(bad_range, 0);  // end include_directories
  append_u8(bad_range, 0);  // end file_names
  const auto bad_range_res = parse_dwarf_line_tables(bad_range);
  ASSERT_FALSE(bad_range_res.has_value());
  EXPECT_EQ(bad_range_res.diagnostic().code, "dwarf_line.malformed");
}

TEST(DwarfLine, ParsesDwarf5LineTableWithDebugStrFormStrpAndValidatesErrors) {
  auto build_unit = [](std::uint32_t dir_off, std::uint32_t file_off) {
    std::vector<std::byte> header;
    append_u8(header, 1);
    append_u8(header, 1);
    append_u8(header, 1);
    append_u8(header, static_cast<std::uint8_t>(-5));
    append_u8(header, 14);
    append_u8(header, 13);
    for (std::uint8_t len : {0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1}) {
      append_u8(header, len);
    }
    append_u8(header, 1);     // 1 dir format
    append_u8(header, 1);     // DW_LNCT_path
    append_u8(header, 0x0e);  // DW_FORM_strp
    append_u8(header, 1);     // 1 directory
    append_u32(header, dir_off);
    append_u8(header, 2);     // 2 file formats
    append_u8(header, 1);     // DW_LNCT_path
    append_u8(header, 0x0e);  // DW_FORM_strp
    append_u8(header, 2);     // DW_LNCT_directory_index
    append_u8(header, 0x0f);  // DW_FORM_udata
    append_u8(header, 1);     // 1 file
    append_u32(header, file_off);
    append_u8(header, 0);

    std::vector<std::byte> prog;
    append_set_address(prog, 0x2000);
    append_u8(prog, 4);  // DW_LNS_set_file
    append_u8(prog, 0);
    append_u8(prog, 3);  // DW_LNS_advance_line
    append_u8(prog, 9);  // line 10
    append_u8(prog, 1);  // DW_LNS_copy
    append_u8(prog, 2);  // DW_LNS_advance_pc
    append_u8(prog, 8);
    append_end_sequence(prog);

    std::vector<std::byte> unit;
    append_u32(unit, static_cast<std::uint32_t>(2 + 1 + 1 + 4 + header.size() + prog.size()));
    append_u16(unit, 5);
    append_u8(unit, 8);
    append_u8(unit, 0);
    append_u32(unit, static_cast<std::uint32_t>(header.size()));
    unit.insert(unit.end(), header.begin(), header.end());
    unit.insert(unit.end(), prog.begin(), prog.end());
    return unit;
  };

  std::vector<std::byte> debug_str;
  append_cstr(debug_str, "/work/proj");
  const std::uint32_t file_off = static_cast<std::uint32_t>(debug_str.size());
  append_cstr(debug_str, "unit.c");
  const auto unit = build_unit(0, file_off);

  // Resolved when .debug_str is supplied.
  const auto parsed = parse_dwarf_line_tables(unit, {}, {}, debug_str);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().code << ": "
                                  << parsed.diagnostic().message;
  const DwarfLineEntry* e = find_dwarf_line(parsed.value(), 0x2000);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->directory, "/work/proj");
  EXPECT_EQ(e->file_name, "unit.c");
  EXPECT_EQ(e->line, 10);

  // Without .debug_str, DW_LNCT_path with DW_FORM_strp stays unsupported.
  const auto missing_str = parse_dwarf_line_tables(unit);
  ASSERT_FALSE(missing_str.has_value());
  EXPECT_EQ(missing_str.diagnostic().code, "dwarf_line.unsupported_form");

  // Out-of-bounds offset into .debug_str is malformed.
  const auto bad_off_unit = build_unit(999, file_off);
  const auto bad_off = parse_dwarf_line_tables(bad_off_unit, {}, {}, debug_str);
  ASSERT_FALSE(bad_off.has_value());
  EXPECT_EQ(bad_off.diagnostic().code, "dwarf_line.malformed");

  // Unterminated string in .debug_str is malformed.
  const std::vector<std::byte> unterminated{std::byte{'a'}, std::byte{'b'}};
  const auto bad_term = parse_dwarf_line_tables(build_unit(0, 0), {}, {}, unterminated);
  ASSERT_FALSE(bad_term.has_value());
  EXPECT_EQ(bad_term.diagnostic().code, "dwarf_line.malformed");
}

}  // namespace
}  // namespace donkey
