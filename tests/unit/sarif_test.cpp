#include "donkey/project/sarif.h"

#include <gtest/gtest.h>

namespace donkey {
namespace {

TEST(Sarif, RoundTripsDeterministicDocumentWithDiagnosticsAndAddresses) {
  SarifDocument doc;
  doc.tool_name = "donkey";
  doc.tool_version = "0.1.0";
  doc.artifact_uri = "sample.elf";
  doc.image_sha256 = "0123456789abcdef";

  SarifResult b;
  b.rule_id = "analysis.unresolved_indirect";
  b.level = "warning";
  b.message = "indirect jump unresolved";
  b.artifact_uri = "sample.elf";
  b.address = 0x401234;
  b.file_offset = 0x1234;

  const Diagnostic diag =
      Diagnostic::make(Status::InvalidInput, "analysis.truncated", "input truncated", 0x200);
  SarifResult a = sarif_result_from_diagnostic(diag, "sample.elf");

  doc.results.push_back(b);
  doc.results.push_back(a);

  const auto exported = export_sarif(doc);
  ASSERT_TRUE(exported.has_value());
  EXPECT_NE(exported.value().find("\"version\": \"2.1.0\""), std::string::npos);
  EXPECT_NE(exported.value().find("sarif-2.1.0.json"), std::string::npos);

  const auto imported = import_sarif(exported.value());
  ASSERT_TRUE(imported.has_value());
  EXPECT_EQ(imported.value().tool_name, "donkey");
  EXPECT_EQ(imported.value().tool_version, "0.1.0");
  EXPECT_EQ(imported.value().artifact_uri, "sample.elf");
  EXPECT_EQ(imported.value().image_sha256, "0123456789abcdef");
  ASSERT_EQ(imported.value().results.size(), 2u);

  // Sorted deterministically by rule_id: "analysis.truncated" before
  // "analysis.unresolved_indirect".
  EXPECT_EQ(imported.value().results[0].rule_id, "analysis.truncated");
  EXPECT_EQ(imported.value().results[0].level, "error");
  EXPECT_EQ(imported.value().results[0].file_offset, 0x200u);

  EXPECT_EQ(imported.value().results[1].rule_id, "analysis.unresolved_indirect");
  EXPECT_EQ(imported.value().results[1].level, "warning");
  EXPECT_EQ(imported.value().results[1].address, 0x401234u);
  EXPECT_EQ(imported.value().results[1].file_offset, 0x1234u);
}

TEST(Sarif, RejectsBadVersionInvalidLevelAndExceededLimits) {
  const auto bad_ver = import_sarif(R"({"version":"2.0.0","runs":[]})");
  EXPECT_FALSE(bad_ver.has_value());
  EXPECT_EQ(bad_ver.status(), Status::Unsupported);

  const auto bad_lvl = import_sarif(
      R"({"version":"2.1.0","runs":[{"results":[{"ruleId":"r","level":"fatal","message":{"text":"x"}}]}]})");
  EXPECT_FALSE(bad_lvl.has_value());
  EXPECT_EQ(bad_lvl.status(), Status::InvalidInput);

  SarifDocument doc;
  SarifResult r1;
  r1.rule_id = "r1";
  r1.level = "note";
  r1.message = "m1";
  SarifResult r2;
  r2.rule_id = "r2";
  r2.level = "note";
  r2.message = "m2";
  doc.results.push_back(r1);
  doc.results.push_back(r2);
  SarifLimits tiny;
  tiny.max_results = 1;
  const auto too_many = export_sarif(doc, tiny);
  EXPECT_FALSE(too_many.has_value());
  EXPECT_EQ(too_many.status(), Status::ResourceLimit);
}

TEST(Sarif, HandlesExponentOffsetsDefaultsArtifactIndexLevelOrderAndRegionOnly) {
  const std::string input =
      R"({"version":"2.1.0","runs":[{"tool":{"driver":{"name":"donkey","rules":[{"id":"rule.note","defaultConfiguration":{"level":"note"}}]}},"artifacts":[{"location":{"uri":"first.elf"}},{"location":{"uri":"second.elf"}}],"results":[{"ruleId":"r.default","message":{"text":"m"},"locations":[{"physicalLocation":{"artifactLocation":{"index":1},"region":{"byteOffset":1e3}}}]},{"ruleId":"rule.note","message":{"text":"m2"}}]}]})";
  auto parsed = import_sarif(input);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().results.size(), 2u);
  EXPECT_EQ(parsed.value().results[0].level, "warning");
  EXPECT_EQ(parsed.value().results[0].artifact_uri, "second.elf");
  EXPECT_EQ(parsed.value().results[0].file_offset, 1000u);
  EXPECT_EQ(parsed.value().results[1].level, "note");

  EXPECT_FALSE(
      import_sarif(
          R"({"version":"2.1.0","runs":[{"results":[{"ruleId":"r","message":{"text":"m"},"locations":[{"physicalLocation":{"artifactLocation":{"uri":"a"},"region":{"byteOffset":1.5}}}]}]}]})")
          .has_value());
  auto bad_idx = import_sarif(
      R"({"version":"2.1.0","runs":[{"artifacts":[{"location":{"uri":"only.elf"}}],"results":[{"ruleId":"r","message":{"text":"m"},"locations":[{"physicalLocation":{"artifactLocation":{"index":2}}}]}]}]})");
  ASSERT_FALSE(bad_idx.has_value());
  EXPECT_EQ(bad_idx.diagnostic().code, "sarif.bad_artifact_index");

  SarifDocument region_only;
  SarifResult ro;
  ro.rule_id = "r";
  ro.level = "warning";
  ro.message = "m";
  ro.file_offset = 512;
  region_only.results.push_back(ro);
  auto ro_out = export_sarif(region_only);
  ASSERT_FALSE(ro_out.has_value());
  EXPECT_EQ(ro_out.diagnostic().code, "sarif.invalid_location");

  SarifResult r_err{"r", "error", "same", "a.elf", std::nullopt, std::nullopt};
  SarifResult r_warn{"r", "warning", "same", "a.elf", std::nullopt, std::nullopt};
  SarifDocument d1{"donkey", "", "a.elf", "", {r_err, r_warn}};
  SarifDocument d2{"donkey", "", "a.elf", "", {r_warn, r_err}};
  auto e1 = export_sarif(d1);
  auto e2 = export_sarif(d2);
  ASSERT_TRUE(e1.has_value() && e2.has_value());
  EXPECT_EQ(e1.value(), e2.value());
}

}  // namespace
}  // namespace donkey
