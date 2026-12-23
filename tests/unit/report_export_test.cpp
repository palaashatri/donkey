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

}  // namespace
}  // namespace donkey
