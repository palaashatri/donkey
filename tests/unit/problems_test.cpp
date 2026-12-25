#include "donkey/analysis/problems.h"

#include <gtest/gtest.h>

namespace donkey {
namespace {

TEST(AnalysisProblems, AggregatesDeduplicatesSortsAndSkipsCompleteIndirectCalls) {
  AnalysisResult ar;
  ar.diagnostics.push_back(
      Diagnostic::make(Status::InvalidInput, "bin.bad", "invalid section", 0x2000));
  // Duplicate diagnostic in CFG should be deduplicated.
  ar.cfg.diagnostics.push_back(
      Diagnostic::make(Status::InvalidInput, "bin.bad", "invalid section", 0x2000));
  ar.cfg.diagnostics.push_back(
      Diagnostic::make(Status::Partial, "cfg.limit", "partial cfg", 0x1000));

  IndirectCallTargets complete_call;
  complete_call.site = 0x1010;
  complete_call.state = IndirectCallTargets::State::Single;
  complete_call.targets = {0x2000};
  ar.cfg.indirect_calls.push_back(complete_call);

  IndirectCallTargets incomplete_call;
  incomplete_call.site = 0x1020;
  incomplete_call.state = IndirectCallTargets::State::Joined;
  incomplete_call.targets = {0x2000};
  ar.cfg.indirect_calls.push_back(incomplete_call);

  // Same site in call_graph.unresolved must not duplicate the indirect_calls warning.
  ar.call_graph.unresolved.push_back({0x1000, 0x1020});
  ar.call_graph.unresolved.push_back({0x1000, 0x1030});

  Function zero_fn;
  zero_fn.name = "sub_3000";
  zero_fn.address = 0x3000;
  zero_fn.has_extent = false;
  zero_fn.block_count = 0;
  ar.functions.push_back(zero_fn);

  Function gap_fn;
  gap_fn.name = "sub_4000";
  gap_fn.address = 0x4000;
  gap_fn.has_extent = true;
  gap_fn.block_count = 2;
  gap_fn.from_gap = true;
  gap_fn.estimated = true;
  ar.functions.push_back(gap_fn);

  const ProblemReport report = collect_analysis_problems(ar);
  EXPECT_FALSE(report.truncated);
  EXPECT_EQ(report.total_count, 7u);
  ASSERT_EQ(report.problems.size(), 7u);

  // Error first.
  EXPECT_EQ(report.problems[0].severity, ProblemSeverity::Error);
  EXPECT_EQ(report.problems[0].address, 0x2000u);
  EXPECT_EQ(report.problems[0].code, "bin.bad");

  // Warnings sorted by address; complete indirect call at 0x1010 must not appear.
  EXPECT_EQ(report.problems[1].severity, ProblemSeverity::Warning);
  EXPECT_EQ(report.problems[1].address, 0x1000u);
  EXPECT_EQ(report.problems[2].address, 0x1020u);
  EXPECT_EQ(report.problems[2].code, "cfg.unresolved_indirect_call");
  EXPECT_EQ(report.problems[3].address, 0x1030u);
  EXPECT_EQ(report.problems[3].code, "callgraph.unresolved_call");
  EXPECT_EQ(report.problems[4].address, 0x3000u);
  EXPECT_EQ(report.problems[4].category, ProblemCategory::ZeroExtentFunction);

  // Infos last.
  EXPECT_EQ(report.problems[5].severity, ProblemSeverity::Info);
  EXPECT_EQ(report.problems[5].category, ProblemCategory::EstimatedFunction);
  EXPECT_EQ(report.problems[6].category, ProblemCategory::GapHeuristicFunction);
}

TEST(AnalysisProblems, RespectsOptionsAndTruncationCap) {
  AnalysisResult ar;
  Function gap_fn;
  gap_fn.name = "sub_4000";
  gap_fn.address = 0x4000;
  gap_fn.has_extent = true;
  gap_fn.block_count = 1;
  gap_fn.from_gap = true;
  gap_fn.estimated = true;
  ar.functions.push_back(gap_fn);

  ProblemReportOptions filtered;
  filtered.include_gap_heuristics = false;
  filtered.include_estimated_functions = false;
  EXPECT_EQ(collect_analysis_problems(ar, filtered).total_count, 0u);

  ProblemReportOptions capped;
  capped.max_problems = 1;
  const ProblemReport r = collect_analysis_problems(ar, capped);
  EXPECT_TRUE(r.truncated);
  EXPECT_EQ(r.total_count, 2u);
  EXPECT_EQ(r.problems.size(), 1u);
  EXPECT_STREQ(problem_severity_name(ProblemSeverity::Warning), "warning");
  EXPECT_STREQ(problem_category_name(ProblemCategory::PartialCfg), "partial_cfg");
}

}  // namespace
}  // namespace donkey
