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
  EXPECT_NE(xml1.find("TYPE=\"end-of-line\""), std::string::npos);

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

TEST(GhidraXml, HandlesHexAddressesWhitespaceEntitiesUtf8AndRawLessThan) {
  const std::string raw =
      "<PROGRAM NAME=\"p\">"
      "<COMMENTS>"
      "<COMMENT ADDRESS=\"00401000\" TYPE=\"end-of-line\">caf&#233;</COMMENT>"
      "<COMMENT ADDRESS=\"004010ab\" TYPE=\"end-of-line\">hex</COMMENT>"
      "<COMMENT ADDRESS=\"0x4010cd\" TYPE=\"end-of-line\">prefixed</COMMENT>"
      "</COMMENTS>"
      "<BOOKMARKS>"
      "<BOOKMARK ADDRESS=\"00401000\" DESCRIPTION=\"first&#10;second&#9;third&#13;end\"/>"
      "</BOOKMARKS>"
      "</PROGRAM>";
  auto parsed = parse_ghidra_xml(raw);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().annotations.size(), 4u);
  EXPECT_EQ(parsed.value().annotations[0].address, 0x00401000u);
  EXPECT_EQ(parsed.value().annotations[0].text, "caf\xC3\xA9");
  EXPECT_EQ(parsed.value().annotations[1].address, 0x004010abu);
  EXPECT_EQ(parsed.value().annotations[2].address, 0x004010cdu);
  EXPECT_EQ(parsed.value().annotations[3].text, "first\nsecond\tthird\rend");

  const std::string exported = export_ghidra_xml(parsed.value());
  EXPECT_NE(exported.find("&#10;"), std::string::npos);
  EXPECT_NE(exported.find("&#9;"), std::string::npos);
  EXPECT_NE(exported.find("&#13;"), std::string::npos);

  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"a<b\"/>").has_value());
  EXPECT_TRUE(parse_ghidra_xml("<PROGRAM NAME=\"a&lt;b\"/>").has_value());

  // XML 1.0 forbids U+FFFE and U+FFFF; U+FFFD and supplementary plane characters stay accepted.
  const auto fffe = parse_ghidra_xml("<PROGRAM NAME=\"&#xFFFE;\"/>");
  ASSERT_FALSE(fffe.has_value());
  EXPECT_EQ(fffe.diagnostic().code, "ghidra_xml.bad_entity");
  const auto ffff = parse_ghidra_xml("<PROGRAM NAME=\"&#xFFFF;\"/>");
  ASSERT_FALSE(ffff.has_value());
  EXPECT_EQ(ffff.diagnostic().code, "ghidra_xml.bad_entity");
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"&#65534;\"/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"&#65535;\"/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"\xEF\xBF\xBE\"/>").has_value());
  EXPECT_FALSE(parse_ghidra_xml("<PROGRAM NAME=\"\xEF\xBF\xBF\"/>").has_value());

  const auto fffd = parse_ghidra_xml("<PROGRAM NAME=\"&#xFFFD;\"/>");
  ASSERT_TRUE(fffd.has_value()) << fffd.diagnostic().message;
  EXPECT_EQ(fffd.value().image.path, "\xEF\xBF\xBD");

  const auto supp = parse_ghidra_xml("<PROGRAM NAME=\"&#x1F600;\"/>");
  ASSERT_TRUE(supp.has_value()) << supp.diagnostic().message;
  EXPECT_EQ(supp.value().image.path, "\xF0\x9F\x98\x80");
  const auto supp_roundtrip = parse_ghidra_xml(export_ghidra_xml(supp.value()));
  ASSERT_TRUE(supp_roundtrip.has_value()) << supp_roundtrip.diagnostic().message;
  EXPECT_EQ(supp_roundtrip.value().image.path, "\xF0\x9F\x98\x80");
}

}  // namespace
}  // namespace donkey
