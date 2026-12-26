#include "donkey/binary/pdb_lines.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace donkey {
namespace {

void push_u8(std::vector<std::byte>& out, std::uint8_t v) {
  out.push_back(static_cast<std::byte>(v));
}

void push_u16(std::vector<std::byte>& out, std::uint16_t v) {
  push_u8(out, static_cast<std::uint8_t>(v & 0xFFU));
  push_u8(out, static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
}

void push_u32(std::vector<std::byte>& out, std::uint32_t v) {
  for (std::size_t i = 0; i < 4; ++i) {
    push_u8(out, static_cast<std::uint8_t>((v >> (8U * i)) & 0xFFU));
  }
}

void push_subsection(std::vector<std::byte>& out, std::uint32_t type,
                     const std::vector<std::byte>& payload) {
  push_u32(out, type);
  push_u32(out, static_cast<std::uint32_t>(payload.size()));
  out.insert(out.end(), payload.begin(), payload.end());
  while ((out.size() % 4) != 0) {
    push_u8(out, 0);
  }
}

std::vector<std::byte> build_c13_fixture(bool with_columns) {
  std::vector<std::byte> strtab;
  push_u8(strtab, 0);  // offset 0 = empty string
  const auto name_off = static_cast<std::uint32_t>(strtab.size());
  const std::string path = "src/main.cpp";
  for (char ch : path) {
    push_u8(strtab, static_cast<std::uint8_t>(ch));
  }
  push_u8(strtab, 0);

  std::vector<std::byte> chksms;
  push_u32(chksms, name_off);
  push_u8(chksms, 4);  // hash_len = 4
  push_u8(chksms, 1);  // MD5 marker
  push_u32(chksms, 0x11223344U);
  while ((chksms.size() % 4) != 0) {
    push_u8(chksms, 0);
  }

  std::vector<std::byte> lines;
  push_u32(lines, 0x100);                             // off_con
  push_u16(lines, 1);                                 // seg_con (section 1)
  push_u16(lines, with_columns ? 0x0001U : 0x0000U);  // flags
  push_u32(lines, 0x20);                              // cb_con
  // File block header: file_id=0, n_lines=2, cb_block
  const std::uint32_t cb_block = 12U + 2U * 8U + (with_columns ? 2U * 4U : 0U);
  push_u32(lines, 0);  // file_id (offset 0 in DEBUG_S_FILECHKSMS)
  push_u32(lines, 2);  // n_lines
  push_u32(lines, cb_block);
  // Line 1: offset +0x0, line 10..10, is_statement=true
  push_u32(lines, 0x0);
  push_u32(lines, 10U | 0x80000000U);
  // Line 2: offset +0x10, line 15..16 (delta_end=1), is_statement=false
  push_u32(lines, 0x10);
  push_u32(lines, 15U | (1U << 24U));
  if (with_columns) {
    push_u16(lines, 3);
    push_u16(lines, 12);
    push_u16(lines, 5);
    push_u16(lines, 20);
  }

  std::vector<std::byte> stream;
  push_subsection(stream, 0xF3U, strtab);
  push_subsection(stream, 0xF4U, chksms);
  push_subsection(stream, 0xF2U, lines);
  return stream;
}

TEST(PdbLines, ParsesLinesWithAndWithoutColumnsAndLooksUp) {
  auto res = parse_codeview_c13_lines(build_c13_fixture(true));
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  ASSERT_EQ(res.value().entries.size(), 2u);

  const auto& e0 = res.value().entries[0];
  EXPECT_EQ(e0.section, 1u);
  EXPECT_EQ(e0.offset, 0x100u);
  EXPECT_EQ(e0.line_start, 10u);
  EXPECT_EQ(e0.line_end, 10u);
  EXPECT_EQ(e0.column_start, 3u);
  EXPECT_EQ(e0.column_end, 12u);
  EXPECT_TRUE(e0.is_statement);
  EXPECT_EQ(e0.file_name, "src/main.cpp");

  const auto& e1 = res.value().entries[1];
  EXPECT_EQ(e1.offset, 0x110u);
  EXPECT_EQ(e1.line_start, 15u);
  EXPECT_EQ(e1.line_end, 16u);
  EXPECT_EQ(e1.column_start, 5u);
  EXPECT_EQ(e1.column_end, 20u);
  EXPECT_FALSE(e1.is_statement);

  const PdbLineEntry* exact = find_pdb_line(res.value(), 1, 0x100);
  ASSERT_NE(exact, nullptr);
  EXPECT_EQ(exact->line_start, 10u);
  const PdbLineEntry* interior = find_pdb_line(res.value(), 1, 0x115);
  ASSERT_NE(interior, nullptr);
  EXPECT_EQ(interior->line_start, 15u);
  EXPECT_EQ(find_pdb_line(res.value(), 2, 0x100), nullptr);

  auto no_cols = parse_codeview_c13_lines(build_c13_fixture(false));
  ASSERT_TRUE(no_cols.has_value());
  EXPECT_EQ(no_cols.value().entries[0].column_start, 0u);
}

TEST(PdbLines, RejectsMalformedAndOversizedInputs) {
  std::vector<std::byte> trunc;
  push_u32(trunc, 0xF2U);
  push_u32(trunc, 100U);
  auto r_trunc = parse_codeview_c13_lines(trunc);
  ASSERT_FALSE(r_trunc.has_value());
  EXPECT_EQ(r_trunc.diagnostic().code, "pdb_lines.truncated_subsection");

  std::vector<std::byte> bad_block;
  std::vector<std::byte> lines;
  push_u32(lines, 0);
  push_u16(lines, 1);
  push_u16(lines, 0);
  push_u32(lines, 4);
  push_u32(lines, 0);
  push_u32(lines, 5);   // claims 5 lines (40 bytes)
  push_u32(lines, 16);  // block too small
  push_subsection(bad_block, 0xF2U, lines);
  auto r_bad = parse_codeview_c13_lines(bad_block);
  ASSERT_FALSE(r_bad.has_value());
  EXPECT_EQ(r_bad.diagnostic().code, "pdb_lines.bad_file_block");

  PdbLineLimits tiny;
  tiny.max_entries = 1;
  auto r_lim = parse_codeview_c13_lines(build_c13_fixture(false), {}, tiny);
  ASSERT_FALSE(r_lim.has_value());
  EXPECT_EQ(r_lim.diagnostic().code, "pdb_lines.too_many_entries");

  // "src/main.cpp" is read once and copied for two lines: 36 bytes.
  tiny = {};
  tiny.max_string_bytes = 30;
  auto r_copies = parse_codeview_c13_lines(build_c13_fixture(false), {}, tiny);
  ASSERT_FALSE(r_copies.has_value());
  EXPECT_EQ(r_copies.diagnostic().code, "pdb_lines.string_budget_exceeded");

  auto unnamed = build_c13_fixture(false);
  // The block's file_id is the u32 36 bytes before the end: id, count, size, two 8-byte lines.
  unnamed[unnamed.size() - 28] = std::byte{4};
  auto r_file = parse_codeview_c13_lines(unnamed);
  ASSERT_FALSE(r_file.has_value());
  EXPECT_EQ(r_file.diagnostic().code, "pdb_lines.unknown_file");
}

}  // namespace
}  // namespace donkey
