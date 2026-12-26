#include "donkey/binary/symserver.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

namespace donkey {
namespace {

TEST(SymServer, FormatsCodeViewSignatureAndBuildsUrls) {
  PdbCodeViewId id;
  id.pdb_name = "ntkrnlmp.pdb";
  // GUID 3844DBB9-2017-4967-BE7A-A4A2C20430FA stored in LE Data1/2/3 order.
  id.guid = {0xB9, 0xDB, 0x44, 0x38, 0x17, 0x20, 0x67, 0x49,
             0xBE, 0x7A, 0xA4, 0xA2, 0xC2, 0x04, 0x30, 0xFA};
  id.age = 0x1;

  auto sig = format_symsrv_signature(id);
  ASSERT_TRUE(sig.has_value());
  EXPECT_EQ(sig.value(), "3844DBB920174967BE7AA4A2C20430FA1");

  auto url = build_symsrv_url("https://msdl.microsoft.com/download/symbols/", id);
  ASSERT_TRUE(url.has_value());
  EXPECT_EQ(url.value(),
            "https://msdl.microsoft.com/download/symbols/ntkrnlmp.pdb/"
            "3844DBB920174967BE7AA4A2C20430FA1/ntkrnlmp.pdb");

  const std::array<std::byte, 4> bid = {std::byte{0xde}, std::byte{0xad}, std::byte{0xbe},
                                        std::byte{0xef}};
  auto di = build_debuginfod_url("https://debuginfod.example.org", bid);
  ASSERT_TRUE(di.has_value());
  EXPECT_EQ(di.value(), "https://debuginfod.example.org/buildid/deadbeef/debuginfo");
  auto ex =
      build_debuginfod_url("https://debuginfod.example.org/", bid, DebuginfodArtifact::Executable);
  ASSERT_TRUE(ex.has_value());
  EXPECT_EQ(ex.value(), "https://debuginfod.example.org/buildid/deadbeef/executable");
}

TEST(SymServer, RejectsTraversalBadSchemesAndInvalidBuildIds) {
  PdbCodeViewId bad;
  for (const char* name : {"", ".", "..", "../secret.pdb", "dir/foo.pdb", "dir\\foo.pdb"}) {
    bad.pdb_name = name;
    auto res = build_symsrv_relative_path(bad);
    ASSERT_FALSE(res.has_value()) << name;
    EXPECT_EQ(res.diagnostic().code, "symserver.invalid_filename");
  }

  PdbCodeViewId ok{"app.pdb", {}, 1};
  for (const char* url :
       {"file:///etc/passwd", "ftp://host/sym", "https://host/a?b=c", "https://host/a\r\nEvil: 1",
        "https://", "https://:443", "https://user@/sym", "https://[]/sym"}) {
    auto res = build_symsrv_url(url, ok);
    ASSERT_FALSE(res.has_value()) << url;
    EXPECT_EQ(res.diagnostic().code, "symserver.invalid_server_url");
  }

  EXPECT_EQ(build_debuginfod_url("https://example.org", {}).diagnostic().code,
            "symserver.invalid_build_id");
  const std::array<std::byte, 65> too_long{};
  EXPECT_EQ(build_debuginfod_url("https://example.org", too_long).diagnostic().code,
            "symserver.invalid_build_id");
}

}  // namespace
}  // namespace donkey
