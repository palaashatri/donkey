#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"

namespace donkey {

/// Severity of an aggregated analysis problem (#266 slice 3).
enum class ProblemSeverity : std::uint8_t {
  Info = 0,
  Warning = 1,
  Error = 2,
};

/// Category of an aggregated analysis problem.
enum class ProblemCategory : std::uint8_t {
  Diagnostic = 0,
  UnresolvedIndirectCall = 1,
  PartialCfg = 2,
  EstimatedFunction = 3,
  ZeroExtentFunction = 4,
  GapHeuristicFunction = 5,
};

[[nodiscard]] const char* problem_severity_name(ProblemSeverity s) noexcept;
[[nodiscard]] const char* problem_category_name(ProblemCategory c) noexcept;

/// One deterministic problem entry surfaced from static analysis.
struct AnalysisProblem {
  ProblemSeverity severity = ProblemSeverity::Info;
  ProblemCategory category = ProblemCategory::Diagnostic;
  std::uint64_t address = 0;
  std::string code;
  std::string message;

  [[nodiscard]] bool operator==(const AnalysisProblem& other) const noexcept {
    return severity == other.severity && category == other.category && address == other.address &&
           code == other.code && message == other.message;
  }
};

/// Filtering and bounding options for `collect_analysis_problems`.
struct ProblemReportOptions {
  std::size_t max_problems = 10'000;
  bool include_gap_heuristics = true;
  bool include_estimated_functions = true;
};

/// Bounded, deduplicated, deterministically sorted analysis problem list.
struct ProblemReport {
  std::vector<AnalysisProblem> problems;
  std::size_t total_count = 0;
  bool truncated = false;
};

/// Aggregates diagnostics, unresolved indirect calls, zero-extent functions, gap heuristics,
/// and estimated extents from `analysis` into a deterministic report.
[[nodiscard]] ProblemReport collect_analysis_problems(const AnalysisResult& analysis,
                                                      const ProblemReportOptions& options = {});

}  // namespace donkey
