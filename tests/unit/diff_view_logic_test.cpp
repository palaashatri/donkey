#include "diff_logic.h"

#include <gtest/gtest.h>

namespace donkey::ui {
namespace {

TEST(DiffViewLogic, BuildsSummarizesAndFiltersAllCategories) {
  DiffResult result;
  result.partial = true;
  result.excluded_stubs = 2;
  result.excluded_no_extent = 1;
  result.matches.push_back(
      {0x1000, 0x2000, DiffStatus::Identical, "masked_hash", "foo", "foo_v2", 16, 16, true, false});
  result.matches.push_back({0x1020, 0x2040, DiffStatus::Changed, "instruction_fingerprint",
                            "parse_hdr", "parse_hdr", 64, 72, false, true});
  result.removed.push_back({0x1100, "old_helper", 20});
  result.added.push_back({0x2200, "new_helper", 28});
  result.ambiguous.push_back({"masked_hash", {0x1200, 0x1240}, {0x2300, 0x2340}});

  const DiffSummaryCounts counts = summarize_diff(result);
  EXPECT_EQ(counts.identical, 1U);
  EXPECT_EQ(counts.matched, 0U);
  EXPECT_EQ(counts.changed, 1U);
  EXPECT_EQ(counts.removed, 1U);
  EXPECT_EQ(counts.added, 1U);
  EXPECT_EQ(counts.ambiguous, 1U);
  EXPECT_EQ(counts.excluded_stubs, 2U);
  EXPECT_EQ(counts.excluded_no_extent, 1U);
  EXPECT_TRUE(counts.partial);

  const std::vector<DiffViewRow> rows = build_diff_rows(result);
  ASSERT_EQ(rows.size(), 5U);
  EXPECT_EQ(filter_diff_rows(rows, DiffRowFilter::All, "").size(), 5U);
  EXPECT_EQ(filter_diff_rows(rows, DiffRowFilter::Identical, "").size(), 1U);
  EXPECT_EQ(filter_diff_rows(rows, DiffRowFilter::Changed, "parse").size(), 1U);
  EXPECT_EQ(filter_diff_rows(rows, DiffRowFilter::Removed, "0x1100").size(), 1U);
  EXPECT_EQ(filter_diff_rows(rows, DiffRowFilter::Added, "NEW_HELPER").size(), 1U);
  const auto ambig = filter_diff_rows(rows, DiffRowFilter::Ambiguous, "2 old");
  ASSERT_EQ(ambig.size(), 1U);
  EXPECT_EQ(rows[ambig[0]].evidence, "masked_hash (2 old / 2 new)");
  EXPECT_TRUE(filter_diff_rows(rows, DiffRowFilter::All, "does_not_exist").empty());
}

}  // namespace
}  // namespace donkey::ui
