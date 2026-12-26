#include "donkey/ir/text_search.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey {
namespace {

TEST(DecompiledTextSearch, FindsMatchesWithLineAndColumnAndCaseOptions) {
  const std::vector<DecompiledTextDocument> docs = {
      {0x1000, "parse_hdr", "int parse_hdr(void) {\n  return CheckMagic(0x42);\n}\n"},
      {0x2000, "helper", "void helper(void) {\n  checkmagic(1);\n}\n"},
  };

  DecompiledTextSearchOptions ci;
  ci.case_sensitive = false;
  const auto r1 = search_decompiled_text(docs, "checkmagic", ci);
  ASSERT_TRUE(r1.has_value());
  EXPECT_EQ(r1.value().functions_scanned, 2u);
  EXPECT_FALSE(r1.value().truncated);
  ASSERT_EQ(r1.value().hits.size(), 2u);
  EXPECT_EQ(r1.value().hits[0].function_address, 0x1000u);
  EXPECT_EQ(r1.value().hits[0].line, 2u);
  EXPECT_EQ(r1.value().hits[0].column, 9u);
  EXPECT_EQ(r1.value().hits[1].function_address, 0x2000u);

  DecompiledTextSearchOptions cs;
  cs.case_sensitive = true;
  const auto r2 = search_decompiled_text(docs, "CheckMagic", cs);
  ASSERT_TRUE(r2.has_value());
  ASSERT_EQ(r2.value().hits.size(), 1u);
  EXPECT_EQ(r2.value().hits[0].function_address, 0x1000u);
}

TEST(DecompiledTextSearch, RejectsEmptyQueryHonoursLimitsAndCancellation) {
  const std::vector<DecompiledTextDocument> docs = {
      {0x1000, "fn", "aaa aaa aaa\n"},
  };
  EXPECT_EQ(search_decompiled_text(docs, "").status(), Status::InvalidInput);

  DecompiledTextSearchOptions limited;
  limited.max_hits = 2;
  const auto r = search_decompiled_text(docs, "aaa", limited);
  ASSERT_TRUE(r.has_value());
  EXPECT_TRUE(r.value().truncated);
  EXPECT_EQ(r.value().hits.size(), 2u);

  CancellationToken token;
  token.cancel();
  DecompiledTextSearchOptions cancelled;
  cancelled.cancellation_token = token;
  EXPECT_EQ(search_decompiled_text(docs, "aaa", cancelled).status(), Status::Cancelled);
}

TEST(DecompiledTextSearch, ARepetitiveLineMatchesInLinearTimeAndKeepsOverlaps) {
  const std::vector<DecompiledTextDocument> docs = {{0x1000, "fn", std::string(65536, 'a')}};
  const auto none = search_decompiled_text(docs, std::string(8191, 'a') + "b");
  ASSERT_TRUE(none.has_value());
  EXPECT_TRUE(none.value().hits.empty());
  const std::vector<DecompiledTextDocument> short_docs = {{0x1000, "fn", "aaabaaab"}};
  const auto two = search_decompiled_text(short_docs, "aab");
  ASSERT_TRUE(two.has_value());
  ASSERT_EQ(two.value().hits.size(), 2u);
  EXPECT_EQ(two.value().hits[0].column, 1u);
  EXPECT_EQ(two.value().hits[1].column, 5u);
}

}  // namespace
}  // namespace donkey
