#include "donkey/analysis/coverage.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

namespace {

void append_le32(std::string& out, std::uint32_t v) {
  out.push_back(static_cast<char>(v & 0xffU));
  out.push_back(static_cast<char>((v >> 8U) & 0xffU));
  out.push_back(static_cast<char>((v >> 16U) & 0xffU));
  out.push_back(static_cast<char>((v >> 24U) & 0xffU));
}

void append_le16(std::string& out, std::uint16_t v) {
  out.push_back(static_cast<char>(v & 0xffU));
  out.push_back(static_cast<char>((v >> 8U) & 0xffU));
}

std::string make_binary_drcov() {
  std::string out =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 2\n"
      "Columns: id, base, end, entry, checksum, timestamp, path\n"
      "0, 0x00007ff700000000, 0x00007ff700010000, 0x00007ff700001000, 0x12345678, 0x00000000, "
      "C:\\bin\\target.exe\n"
      "1, 0x00007ff800000000, 0x00007ff800020000, 0x00007ff800001000, 0x00000000, 0x00000000, "
      "C:\\Windows\\System32\\other.dll\n"
      "BB Table: 3 bbs\n";
  // Block in module 0: offset 0x1000, size 8.
  append_le32(out, 0x1000);
  append_le16(out, 8);
  append_le16(out, 0);
  // Block in module 0: offset 0x1020, size 4.
  append_le32(out, 0x1020);
  append_le16(out, 4);
  append_le16(out, 0);
  // Block in module 1 (unmatched): offset 0x100, size 4.
  append_le32(out, 0x100);
  append_le16(out, 4);
  append_le16(out, 1);
  return out;
}

std::string make_text_drcov() {
  return "DRCOV VERSION: 2\n"
         "DRCOV FLAVOR: drcov\n"
         "Module Table: version 2, count 1\n"
         "Columns: id, base, end, entry, checksum, timestamp, path\n"
         "0, 0x000055aa00000000, 0x000055aa00010000, 0x000055aa00001000, 0x12345678, 0x00000000, "
         "/tmp/target.exe\n"
         "BB Table: 2 bbs\n"
         "module id, start, size:\n"
         "module[  0]: 0x00001000,   8\n"
         "module[  0]: 0x00001010,   4\n";
}

}  // namespace

TEST(Coverage, ParsesBinaryAndTextDrcovV2) {
  auto bin = donkey::parse_drcov(make_binary_drcov());
  ASSERT_TRUE(bin.has_value()) << bin.diagnostic().message;
  EXPECT_EQ(bin.value().version, 2U);
  EXPECT_FALSE(bin.value().text_table);
  ASSERT_EQ(bin.value().modules.size(), 2U);
  EXPECT_EQ(bin.value().modules[0].file_name(), "target.exe");
  EXPECT_EQ(bin.value().modules[0].checksum, 0x12345678U);
  ASSERT_EQ(bin.value().blocks.size(), 3U);
  EXPECT_EQ(bin.value().blocks[0].start_offset, 0x1000U);
  EXPECT_EQ(bin.value().blocks[0].size, 8U);

  auto txt = donkey::parse_drcov(make_text_drcov());
  ASSERT_TRUE(txt.has_value()) << txt.diagnostic().message;
  EXPECT_TRUE(txt.value().text_table);
  ASSERT_EQ(txt.value().modules.size(), 1U);
  EXPECT_EQ(txt.value().modules[0].file_name(), "target.exe");
  ASSERT_EQ(txt.value().blocks.size(), 2U);
  EXPECT_EQ(txt.value().blocks[1].start_offset, 0x1010U);
}

TEST(Coverage, RebasesMatchesReportsUnmatchedAndDiffsRuns) {
  auto trace_a = donkey::parse_drcov(make_binary_drcov());
  auto trace_b = donkey::parse_drcov(make_text_drcov());
  ASSERT_TRUE(trace_a.has_value());
  ASSERT_TRUE(trace_b.has_value());

  donkey::BinaryImage image;
  image.path = "target.exe";
  image.image_base = 0x140000000ULL;

  donkey::AnalysisResult analysis;
  donkey::Function fn;
  fn.id = donkey::FunctionId{1};
  fn.address = 0x140001000ULL;
  fn.name = "func_a";
  analysis.functions.push_back(fn);

  donkey::Instruction i0;
  i0.address = 0x140001000ULL;
  i0.length = 4;
  donkey::Instruction i1;
  i1.address = 0x140001004ULL;
  i1.length = 4;
  donkey::Instruction i2;
  i2.address = 0x140001010ULL;
  i2.length = 4;
  donkey::Instruction i3;
  i3.address = 0x140001020ULL;
  i3.length = 4;
  analysis.instructions = {i0, i1, i2, i3};

  donkey::BasicBlock b0;
  b0.function = fn.id;
  b0.address = 0x140001000ULL;
  b0.end_address = 0x140001008ULL;
  b0.first_instruction = 0;
  b0.instruction_count = 2;
  donkey::BasicBlock b1;
  b1.function = fn.id;
  b1.address = 0x140001010ULL;
  b1.end_address = 0x140001014ULL;
  b1.first_instruction = 2;
  b1.instruction_count = 1;
  donkey::BasicBlock b2;
  b2.function = fn.id;
  b2.address = 0x140001020ULL;
  b2.end_address = 0x140001024ULL;
  b2.first_instruction = 3;
  b2.instruction_count = 1;
  analysis.cfg.blocks = {b0, b1, b2};

  donkey::CoverageMatchOptions opts;
  opts.image_checksum = 0x12345678U;
  const donkey::ImageCoverage cov_a =
      donkey::map_drcov_to_analysis(trace_a.value(), image, analysis, opts);
  EXPECT_TRUE(cov_a.matched);
  EXPECT_EQ(cov_a.matched_by, "name_and_checksum");
  EXPECT_EQ(cov_a.rebased_from, 0x00007ff700000000ULL);
  EXPECT_EQ(cov_a.rebased_to, 0x140000000ULL);
  ASSERT_EQ(cov_a.unmatched_modules.size(), 1U);
  EXPECT_EQ(cov_a.unmatched_modules[0].file_name(), "other.dll");
  EXPECT_EQ(cov_a.hit_blocks, 2U);
  EXPECT_EQ(cov_a.total_blocks, 3U);
  EXPECT_EQ(cov_a.hit_instructions, 3U);
  EXPECT_EQ(cov_a.total_instructions, 4U);

  const donkey::ImageCoverage cov_b =
      donkey::map_drcov_to_analysis(trace_b.value(), image, analysis, opts);
  EXPECT_TRUE(cov_b.matched);
  const donkey::CoverageDiff diff = donkey::diff_coverage(cov_a, cov_b);
  ASSERT_EQ(diff.blocks_in_both.size(), 1U);
  EXPECT_EQ(diff.blocks_in_both[0], 0x140001000ULL);
  ASSERT_EQ(diff.blocks_only_in_a.size(), 1U);
  EXPECT_EQ(diff.blocks_only_in_a[0], 0x140001020ULL);
  ASSERT_EQ(diff.blocks_only_in_b.size(), 1U);
  EXPECT_EQ(diff.blocks_only_in_b[0], 0x140001010ULL);
  EXPECT_TRUE(diff.changed_functions.empty());

  // Checksum mismatch refuses to match.
  opts.image_checksum = 0xdeadbeefU;
  const donkey::ImageCoverage miss =
      donkey::map_drcov_to_analysis(trace_a.value(), image, analysis, opts);
  EXPECT_FALSE(miss.matched);
  EXPECT_EQ(miss.matched_by, "none");
  EXPECT_EQ(miss.unmatched_modules.size(), 2U);
}

TEST(Coverage, RefusesMalformedTruncatedAndCappedDrcov) {
  EXPECT_FALSE(donkey::parse_drcov("").has_value());
  EXPECT_FALSE(donkey::parse_drcov("DRCOV VERSION: 1\n").has_value());
  EXPECT_FALSE(donkey::parse_drcov("DRCOV VERSION: 2\nDRCOV FLAVOR: drcov\n").has_value());

  // Duplicate module id.
  const std::string dup =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 2\n"
      "0, 0x1000, 0x2000, 0x1000, 0x0, 0x0, a\n"
      "0, 0x3000, 0x4000, 0x3000, 0x0, 0x0, b\n"
      "BB Table: 0 bbs\n";
  EXPECT_FALSE(donkey::parse_drcov(dup).has_value());

  // Truncated binary BB table.
  std::string trunc = make_binary_drcov();
  trunc.pop_back();
  EXPECT_FALSE(donkey::parse_drcov(trunc).has_value());

  // Unknown module id in binary BB table.
  std::string bad_mod =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 1\n"
      "0, 0x1000, 0x2000, 0x1000, 0x0, 0x0, a\n"
      "BB Table: 1 bbs\n";
  append_le32(bad_mod, 0x10);
  append_le16(bad_mod, 4);
  append_le16(bad_mod, 99);
  EXPECT_FALSE(donkey::parse_drcov(bad_mod).has_value());

  // Capped max_blocks.
  donkey::DrcovLimits limits;
  limits.max_blocks = 1;
  EXPECT_FALSE(donkey::parse_drcov(make_binary_drcov(), limits).has_value());
}

TEST(Coverage, HandlesUnixV2CommaPathBadFieldsOutOfSpanAndOverlappingRanges) {
  // Unix v2 (5 columns) with a comma in the module path and native BB header.
  const std::string unix_v2 =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 1\n"
      "0, 0x1000, 0x2000, 0x1000, /tmp/dir,with,comma/app\n"
      "BB Table: 1 bbs\n"
      "module id, start, size:\n"
      "module[  0]: 0x00000010,   4\n";
  auto parsed = donkey::parse_drcov(unix_v2);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().modules[0].path, "/tmp/dir,with,comma/app");

  // Invalid checksum must fail rather than defaulting to 0.
  const std::string bad_csum =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 1\n"
      "Columns: id, base, end, entry, checksum, timestamp, path\n"
      "0, 0x1000, 0x2000, 0x1000, not_hex, 0x0, /tmp/app\n"
      "BB Table: 0 bbs\n";
  EXPECT_FALSE(donkey::parse_drcov(bad_csum).has_value());

  // Out-of-span BB record must be rejected.
  const std::string out_of_span =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 1\n"
      "0, 0x1000, 0x1100, 0x1000, 0x0, 0x0, /tmp/app\n"
      "BB Table: 1 bbs\n"
      "module id, start, size:\n"
      "module[  0]: 0x000000fe,   8\n";
  EXPECT_FALSE(donkey::parse_drcov(out_of_span).has_value());

  // Overlapping ranges must merge so binary search finds instructions covered by the wider range.
  const std::string overlap =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 2, count 1\n"
      "0, 0x1000, 0x2000, 0x1000, 0x0, 0x0, /tmp/target.exe\n"
      "BB Table: 3 bbs\n"
      "module id, start, size:\n"
      "module[  0]: 0x00000100, 256\n"
      "module[  0]: 0x00000110,  16\n"
      "module[  0]: 0x00000130,  16\n";
  auto ov = donkey::parse_drcov(overlap);
  ASSERT_TRUE(ov.has_value()) << ov.diagnostic().message;
  donkey::BinaryImage image;
  image.path = "target.exe";
  image.image_base = 0x400000ULL;
  donkey::AnalysisResult analysis;
  donkey::Instruction insn;
  insn.address = 0x400180ULL;
  insn.length = 4;
  analysis.instructions.push_back(insn);
  const donkey::ImageCoverage cov = donkey::map_drcov_to_analysis(ov.value(), image, analysis);
  EXPECT_EQ(cov.hit_instructions, 1U);
}

TEST(Coverage, ParsesAndMapsMultiSegmentV4AndV5Drcov) {
  // ELF-style v4 module split into two segments sharing containing_id 0.
  const std::string v4 =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 4, count 2\n"
      "Columns: id, containing_id, start, end, entry, offset, checksum, timestamp, path\n"
      "0, 0, 0x0000550000, 0x0000551000, 0x0000550100, 0x0, 0x11223344, 0x0, /tmp/target.bin\n"
      "1, 0, 0x0000551000, 0x0000553000, 0x0000550100, 0x1000, 0x11223344, 0x0, /tmp/target.bin\n"
      "BB Table: 2 bbs\n"
      "module id, start, size:\n"
      "module[  0]: 0x00000100,   8\n"
      "module[  1]: 0x00001200,   4\n";
  auto parsed = donkey::parse_drcov(v4);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().modules.size(), 2U);
  EXPECT_EQ(parsed.value().modules.at(0).segment_offset, 0x0ULL);
  EXPECT_EQ(parsed.value().modules.at(1).segment_offset, 0x1000ULL);

  donkey::BinaryImage image;
  image.path = "target.bin";
  image.image_base = 0x400000ULL;

  donkey::AnalysisResult analysis;
  donkey::Function fn;
  fn.id = donkey::FunctionId{1};
  fn.address = 0x400100ULL;
  fn.name = "main";
  analysis.functions.push_back(fn);

  donkey::Instruction i0;
  i0.address = 0x400100ULL;
  i0.length = 4;
  donkey::Instruction i1;
  i1.address = 0x401200ULL;
  i1.length = 4;
  analysis.instructions = {i0, i1};

  donkey::BasicBlock b0;
  b0.function = fn.id;
  b0.address = 0x400100ULL;
  b0.end_address = 0x400108ULL;
  b0.first_instruction = 0;
  b0.instruction_count = 1;
  donkey::BasicBlock b1;
  b1.function = fn.id;
  b1.address = 0x401200ULL;
  b1.end_address = 0x401204ULL;
  b1.first_instruction = 1;
  b1.instruction_count = 1;
  analysis.cfg.blocks = {b0, b1};

  const donkey::ImageCoverage cov = donkey::map_drcov_to_analysis(parsed.value(), image, analysis);
  EXPECT_TRUE(cov.matched);
  EXPECT_EQ(cov.rebased_from, 0x0000550000ULL);
  EXPECT_EQ(cov.rebased_to, 0x400000ULL);
  EXPECT_EQ(cov.hit_blocks, 2U);
  EXPECT_EQ(cov.hit_instructions, 2U);

  // Out-of-segment block in v4 must be rejected.
  const std::string v4_oob =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 4, count 2\n"
      "Columns: id, containing_id, start, end, entry, offset, checksum, timestamp, path\n"
      "0, 0, 0x0000550000, 0x0000551000, 0x0000550100, 0x0, 0x0, 0x0, /tmp/target.bin\n"
      "1, 0, 0x0000551000, 0x0000552000, 0x0000550100, 0x1000, 0x0, 0x0, /tmp/target.bin\n"
      "BB Table: 1 bbs\n"
      "module id, start, size:\n"
      "module[  1]: 0x00002500,   4\n";
  EXPECT_FALSE(donkey::parse_drcov(v4_oob).has_value());

  // v5 with explicit Columns header including preferred_base succeeds.
  const std::string v5 =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 5, count 1\n"
      "Columns: id, containing_id, start, end, entry, offset, preferred_base, checksum, timestamp, "
      "path\n"
      "0, 0, 0x00007ff700000000, 0x00007ff700010000, 0x00007ff700001000, 0x0, 0x140000000, "
      "0x12345678, 0x0, C:\\bin\\target.exe\n"
      "BB Table: 1 bbs\n"
      "module id, start, size:\n"
      "module[  0]: 0x00001000,   4\n";
  auto p5 = donkey::parse_drcov(v5);
  ASSERT_TRUE(p5.has_value()) << p5.diagnostic().message;
  EXPECT_EQ(p5.value().modules.at(0).segment_offset, 0x0ULL);
  EXPECT_EQ(p5.value().modules.at(0).checksum, 0x12345678U);
  EXPECT_EQ(p5.value().modules.at(0).file_name(), "target.exe");

  // v5 without Columns header is refused.
  const std::string v5_no_cols =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 5, count 1\n"
      "0, 0, 0x1000, 0x2000, 0x1000, 0x0, 0x1000, 0x0, 0x0, /tmp/target.bin\n"
      "BB Table: 0 bbs\n";
  auto p5_bad = donkey::parse_drcov(v5_no_cols);
  ASSERT_FALSE(p5_bad.has_value());
  EXPECT_EQ(p5_bad.diagnostic().code, "drcov.malformed");
}

TEST(Coverage, ParsesUnheaderedUnixV3AndV4Rows) {
  const std::string v3_unix =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 3, count 1\n"
      "0, 0, 0x1000, 0x2000, 0x1000, /tmp/dir,v3/app\n"
      "BB Table: 1 bbs\n"
      "module id, start, size:\n"
      "module[  0]: 0x00000010,   4\n";
  auto p3 = donkey::parse_drcov(v3_unix);
  ASSERT_TRUE(p3.has_value()) << p3.diagnostic().message;
  EXPECT_EQ(p3.value().modules.at(0).containing_id, 0U);
  EXPECT_EQ(p3.value().modules.at(0).path, "/tmp/dir,v3/app");

  const std::string v4_unix =
      "DRCOV VERSION: 2\n"
      "DRCOV FLAVOR: drcov\n"
      "Module Table: version 4, count 2\n"
      "0, 0, 0x1000, 0x2000, 0x1000, 0x0, /tmp/dir,v4/app\n"
      "1, 0, 0x2000, 0x4000, 0x1000, 0x1000, /tmp/dir,v4/app\n"
      "BB Table: 1 bbs\n"
      "module id, start, size:\n"
      "module[  1]: 0x00001200,   4\n";
  auto p4 = donkey::parse_drcov(v4_unix);
  ASSERT_TRUE(p4.has_value()) << p4.diagnostic().message;
  EXPECT_EQ(p4.value().modules.at(1).containing_id, 0U);
  EXPECT_EQ(p4.value().modules.at(1).segment_offset, 0x1000ULL);
  EXPECT_EQ(p4.value().modules.at(1).path, "/tmp/dir,v4/app");
}

TEST(Coverage, MergesMultipleRunsWithoutDoubleCounting) {
  auto trace_a = donkey::parse_drcov(make_binary_drcov());
  auto trace_b = donkey::parse_drcov(make_text_drcov());
  ASSERT_TRUE(trace_a.has_value());
  ASSERT_TRUE(trace_b.has_value());

  donkey::BinaryImage image;
  image.path = "target.exe";
  image.image_base = 0x140000000ULL;

  donkey::AnalysisResult analysis;
  donkey::Function fn;
  fn.id = donkey::FunctionId{1};
  fn.address = 0x140001000ULL;
  fn.name = "func_a";
  analysis.functions.push_back(fn);

  donkey::Instruction i0;
  i0.address = 0x140001000ULL;
  i0.length = 4;
  donkey::Instruction i1;
  i1.address = 0x140001004ULL;
  i1.length = 4;
  donkey::Instruction i2;
  i2.address = 0x140001010ULL;
  i2.length = 4;
  donkey::Instruction i3;
  i3.address = 0x140001020ULL;
  i3.length = 4;
  analysis.instructions = {i0, i1, i2, i3};

  donkey::BasicBlock b0;
  b0.function = fn.id;
  b0.address = 0x140001000ULL;
  b0.end_address = 0x140001008ULL;
  b0.first_instruction = 0;
  b0.instruction_count = 2;
  donkey::BasicBlock b1;
  b1.function = fn.id;
  b1.address = 0x140001010ULL;
  b1.end_address = 0x140001014ULL;
  b1.first_instruction = 2;
  b1.instruction_count = 1;
  donkey::BasicBlock b2;
  b2.function = fn.id;
  b2.address = 0x140001020ULL;
  b2.end_address = 0x140001024ULL;
  b2.first_instruction = 3;
  b2.instruction_count = 1;
  analysis.cfg.blocks = {b0, b1, b2};

  donkey::CoverageMatchOptions opts;
  opts.image_checksum = 0x12345678U;
  const donkey::ImageCoverage cov_a =
      donkey::map_drcov_to_analysis(trace_a.value(), image, analysis, opts);
  const donkey::ImageCoverage cov_b =
      donkey::map_drcov_to_analysis(trace_b.value(), image, analysis, opts);
  donkey::ImageCoverage unmatched;

  const donkey::ImageCoverage empty_merged =
      donkey::merge_coverage(std::span<const donkey::ImageCoverage>{&unmatched, 1}, analysis);
  EXPECT_FALSE(empty_merged.matched);
  EXPECT_EQ(empty_merged.matched_by, "none");

  const std::vector<donkey::ImageCoverage> runs = {unmatched, cov_a, cov_b};
  const donkey::ImageCoverage merged = donkey::merge_coverage(runs, analysis);
  EXPECT_TRUE(merged.matched);
  EXPECT_EQ(merged.matched_by, "merged");
  EXPECT_EQ(merged.hit_blocks, 3U);
  EXPECT_EQ(merged.total_blocks, 3U);
  EXPECT_EQ(merged.hit_instructions, 4U);
  EXPECT_EQ(merged.total_instructions, 4U);
  ASSERT_EQ(merged.functions.size(), 1U);
  EXPECT_DOUBLE_EQ(merged.functions.at(0).block_coverage_pct, 100.0);
  EXPECT_DOUBLE_EQ(merged.functions.at(0).instruction_coverage_pct, 100.0);
}
