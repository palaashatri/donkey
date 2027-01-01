#include "donkey/analysis/report_export.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <vector>

namespace donkey {
namespace {

TEST(ReportExport, ExportsDeterministicTextAndEscapedHtmlListing) {
  BinaryImage image;
  image.path = "sample.bin";
  image.sha256 = "abc123";
  image.architecture = Architecture::X86_64;

  AnalysisResult analysis;
  Function fn;
  fn.address = 0x1000;
  fn.name = "auto_fn";
  analysis.functions.push_back(fn);

  Instruction insn;
  insn.address = 0x1000;
  insn.length = 1;
  insn.bytes[0] = 0xc3;
  insn.mnemonic = "ret";
  analysis.instructions.push_back(insn);

  Xref xr;
  xr.from = 0x2000;
  xr.to = 0x1000;
  analysis.xrefs.push_back(xr);

  ListingExportOptions opts;
  opts.renames[0x1000] = "<script>alert(1)</script>";
  opts.comments[0x1000] = "a & b\nnewline";

  auto text = export_annotated_listing(image, analysis, opts);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  EXPECT_NE(text.value().find("0x1000"), std::string::npos);
  EXPECT_NE(text.value().find("c3  ret"), std::string::npos);
  EXPECT_NE(text.value().find("xrefs from: 0x2000"), std::string::npos);
  EXPECT_NE(text.value().find("a & b newline"), std::string::npos);

  opts.format = ListingFormat::Html;
  auto html = export_annotated_listing(image, analysis, opts);
  ASSERT_TRUE(html.has_value()) << html.diagnostic().message;
  EXPECT_EQ(html.value().find("<script>"), std::string::npos);
  EXPECT_NE(html.value().find("&lt;script&gt;alert(1)&lt;/script&gt;"), std::string::npos);
  EXPECT_NE(html.value().find("a &amp; b newline"), std::string::npos);
}

TEST(ReportExport, FormatsSortedPatchDiffTextAndJson) {
  std::vector<PatchDiffEntry> patches = {
      {0x2000, 0x1000, {std::byte{0x90}}, {std::byte{0xc3}}, "early ret"},
      {0x1000,
       0x0200,
       {std::byte{0x74}, std::byte{0x05}},
       {std::byte{0xeb}, std::byte{0x05}},
       "force"},
  };

  const std::string text = format_patch_diff(patches, PatchDiffFormat::Text);
  const std::size_t p1 = text.find("0x1000");
  const std::size_t p2 = text.find("0x2000");
  ASSERT_NE(p1, std::string::npos);
  ASSERT_NE(p2, std::string::npos);
  EXPECT_LT(p1, p2);
  EXPECT_NE(text.find("74 05 -> eb 05"), std::string::npos);

  const std::string json = format_patch_diff(patches, PatchDiffFormat::Json);
  EXPECT_NE(json.find("\"format\": \"donkey.patch_diff.v1\""), std::string::npos);
  EXPECT_NE(json.find("\"original\": \"74 05\""), std::string::npos);
  EXPECT_NE(json.find("\"replacement\": \"eb 05\""), std::string::npos);
}

TEST(ReportExport, SaysWhenTheAnalysisIsPartial) {
  BinaryImage image;
  AnalysisResult analysis;
  auto complete = export_annotated_listing(image, analysis, {});
  ASSERT_TRUE(complete.has_value());
  EXPECT_EQ(complete.value().find("partial analysis"), std::string::npos);
  analysis.partial = true;
  auto partial = export_annotated_listing(image, analysis, {});
  ASSERT_TRUE(partial.has_value());
  EXPECT_NE(partial.value().find("; partial analysis"), std::string::npos);
}

TEST(ReportExport, AnnotatesDataRowsAndSharedAddressesOnce) {
  BinaryImage image;
  image.architecture = Architecture::X86_64;
  AnalysisResult analysis;
  Instruction insn;
  insn.address = 0x1010;
  insn.length = 1;
  insn.bytes[0] = 0x90;
  insn.mnemonic = "nop";
  analysis.instructions = {insn};

  ListingExportOptions opts;
  opts.data_definitions[0x1000] = "db 1";
  opts.data_definitions[0x1010] = "db 2";
  opts.comments[0x1000] = "on data";
  opts.comments[0x1010] = "shared";
  auto text = export_annotated_listing(image, analysis, opts);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& t = text.value();
  EXPECT_NE(t.find("0x1000  db 1  ; on data"), std::string::npos);
  EXPECT_EQ(t.find("; shared"), t.rfind("; shared"));
  EXPECT_NE(t.find("; shared"), std::string::npos);
}

TEST(ReportExport, EmitsBookmarksNonFunctionLabelsAndDataDefinitionsInOrder) {
  BinaryImage image;
  image.path = "sample.bin";
  image.sha256 = "def456";
  image.architecture = Architecture::X86_64;

  AnalysisResult analysis;
  Instruction i1;
  i1.address = 0x1010;
  i1.length = 1;
  i1.bytes[0] = 0x90;
  i1.mnemonic = "nop";
  Instruction i2;
  i2.address = 0x1030;
  i2.length = 1;
  i2.bytes[0] = 0xc3;
  i2.mnemonic = "ret";
  analysis.instructions = {i2, i1};

  ListingExportOptions opts;
  opts.renames[0x1010] = "loop_head";
  opts.bookmarks[0x1010] = "hot <b>spot</b>";
  opts.data_definitions[0x1000] = "db \"hdr\"";
  opts.data_definitions[0x1020] = "dd 0x1234";
  opts.data_definitions[0x1040] = "dq 0xdeadbeef";
  opts.renames[0x1040] = "tail_slot";
  opts.bookmarks[0x1040] = "end";

  auto text = export_annotated_listing(image, analysis, opts);
  ASSERT_TRUE(text.has_value()) << text.diagnostic().message;
  const std::string& t = text.value();
  const std::size_t p_hdr = t.find("0x1000  db \"hdr\"");
  const std::size_t p_lbl = t.find("loop_head:");
  const std::size_t p_bm = t.find("; bookmark: hot <b>spot</b>");
  const std::size_t p_i1 = t.find("0x1010  90  nop");
  const std::size_t p_mid = t.find("0x1020  dd 0x1234");
  const std::size_t p_i2 = t.find("0x1030  c3  ret");
  const std::size_t p_tail_lbl = t.find("tail_slot:");
  const std::size_t p_tail = t.find("0x1040  dq 0xdeadbeef");
  ASSERT_NE(p_hdr, std::string::npos);
  ASSERT_NE(p_lbl, std::string::npos);
  ASSERT_NE(p_bm, std::string::npos);
  ASSERT_NE(p_i1, std::string::npos);
  ASSERT_NE(p_mid, std::string::npos);
  ASSERT_NE(p_i2, std::string::npos);
  ASSERT_NE(p_tail_lbl, std::string::npos);
  ASSERT_NE(p_tail, std::string::npos);
  EXPECT_LT(p_hdr, p_lbl);
  EXPECT_LT(p_lbl, p_bm);
  EXPECT_LT(p_bm, p_i1);
  EXPECT_LT(p_i1, p_mid);
  EXPECT_LT(p_mid, p_i2);
  EXPECT_LT(p_i2, p_tail_lbl);
  EXPECT_LT(p_tail_lbl, p_tail);

  opts.format = ListingFormat::Html;
  auto html = export_annotated_listing(image, analysis, opts);
  ASSERT_TRUE(html.has_value()) << html.diagnostic().message;
  EXPECT_EQ(html.value().find("<b>spot</b>"), std::string::npos);
  EXPECT_NE(html.value().find("&lt;b&gt;spot&lt;/b&gt;"), std::string::npos);

  // Deterministic tie-breaking when address and file_offset match.
  std::vector<PatchDiffEntry> tied = {
      {0x1000, 0x100, {std::byte{0x02}}, {std::byte{0x90}}, "b"},
      {0x1000, 0x100, {std::byte{0x01}}, {std::byte{0x90}}, "a"},
  };
  const std::string diff_text = format_patch_diff(tied, PatchDiffFormat::Text);
  EXPECT_LT(diff_text.find("01 -> 90"), diff_text.find("02 -> 90"));
}

}  // namespace
}  // namespace donkey
