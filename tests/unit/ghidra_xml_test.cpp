#include "donkey/project/ghidra_xml.h"

#include <gtest/gtest.h>

#include <string>

namespace donkey {
namespace {

TEST(GhidraXml, RoundTripsDeterministicSubsetWithEscaping) {
  AnnotationBundle bundle;
  bundle.tool_version = "0.1.0";
  bundle.image.path = "sample<1>&\"test\".elf";
  bundle.image.image_base = 0x400000;
  bundle.annotations.push_back({AnnotationKind::FunctionStart, 0x401000, "define"});
  bundle.annotations.push_back({AnnotationKind::FunctionStart, 0x401080, "remove"});
  bundle.annotations.push_back({AnnotationKind::Rename, 0x401000, "main"});
  bundle.annotations.push_back({AnnotationKind::Comment, 0x401010, "a < b && c > d \"ok\" 'q'"});
  bundle.annotations.push_back({AnnotationKind::Bookmark, 0x401020, "check & verify"});

  const std::string xml1 = export_ghidra_xml(bundle);
  const std::string xml2 = export_ghidra_xml(bundle);
  EXPECT_EQ(xml1, xml2);
  EXPECT_EQ(xml1.find("NAME=\"remove\""), std::string::npos);

  auto parsed = parse_ghidra_xml(xml1);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().image.path, bundle.image.path);
  EXPECT_EQ(parsed.value().image.image_base, bundle.image.image_base);
  ASSERT_EQ(parsed.value().annotations.size(), 4u);
  EXPECT_EQ(parsed.value().annotations[0].kind, AnnotationKind::FunctionStart);
  EXPECT_EQ(parsed.value().annotations[0].text, "define");
  EXPECT_EQ(parsed.value().annotations[1].kind, AnnotationKind::Rename);
  EXPECT_EQ(parsed.value().annotations[1].text, "main");
  EXPECT_EQ(parsed.value().annotations[2].kind, AnnotationKind::Comment);
  EXPECT_EQ(parsed.value().annotations[2].text, "a < b && c > d \"ok\" 'q'");
  EXPECT_EQ(parsed.value().annotations[3].kind, AnnotationKind::Bookmark);
  EXPECT_EQ(parsed.value().annotations[3].text, "check & verify");
}

TEST(GhidraXml, RejectsDtdBadRootMismatchAndLimits) {
  const auto r_dtd =
      parse_ghidra_xml("<!DOCTYPE foo [<!ENTITY xxe SYSTEM \"file:///etc/passwd\">]><PROGRAM/>");
  ASSERT_FALSE(r_dtd.has_value());
  EXPECT_EQ(r_dtd.diagnostic().code, "ghidra_xml.dtd_forbidden");

  EXPECT_FALSE(parse_ghidra_xml("<OTHER/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM><COMMENTS></PROGRAM>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM IMAGE_BASE=\"nothex\"/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM/>&bogus;").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"a\"IMAGE_BASE=\"0x0\"/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"a\" NAME=\"b\"/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"&#1;\"/>").has_value());

  GhidraXmlLimits shallow;
  shallow.max_depth = 1;
  auto r_depth = parse_ghidra_xml("<PROGRAM><FUNCTIONS/></PROGRAM>", shallow);
  ASSERT_FALSE(r_depth.has_value());
  EXPECT_EQ(r_depth.diagnostic().code, "ghidra_xml.too_deep");

  GhidraXmlLimits small;
  small.max_bytes = 4;
  auto r_size = parse_ghidra_xml("<PROGRAM/>", small);
  ASSERT_FALSE(r_size.has_value());
  EXPECT_EQ(r_size.diagnostic().code, "ghidra_xml.too_large");
}

}  // namespace
}  // namespace donkey
