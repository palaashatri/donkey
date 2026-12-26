#include "donkey/analysis/problems.h"

#include <algorithm>
#include <unordered_set>
#include <utility>

namespace donkey {
namespace {

ProblemSeverity severity_for_status(Status status) noexcept {
  switch (status) {
    case Status::InternalError:
    case Status::CorruptProject:
    case Status::InvalidInput:
      return ProblemSeverity::Error;
    case Status::Partial:
    case Status::Unsupported:
    case Status::ResourceLimit:
      return ProblemSeverity::Warning;
    case Status::Success:
    case Status::Cancelled:
    case Status::PermissionDenied:
      return ProblemSeverity::Info;
  }
  return ProblemSeverity::Info;
}

void push_diagnostic(const Diagnostic& diag, std::vector<AnalysisProblem>& out) {
  AnalysisProblem p;
  p.severity = severity_for_status(diag.status);
  p.category = ProblemCategory::Diagnostic;
  p.address = diag.offset.value_or(0);
  p.code = diag.code;
  p.message = diag.message;
  out.push_back(std::move(p));
}

}  // namespace

const char* problem_severity_name(ProblemSeverity s) noexcept {
  switch (s) {
    case ProblemSeverity::Info:
      return "info";
    case ProblemSeverity::Warning:
      return "warning";
    case ProblemSeverity::Error:
      return "error";
  }
  return "info";
}

const char* problem_category_name(ProblemCategory c) noexcept {
  switch (c) {
    case ProblemCategory::Diagnostic:
      return "diagnostic";
    case ProblemCategory::UnresolvedIndirectCall:
      return "unresolved_indirect_call";
    case ProblemCategory::PartialCfg:
      return "partial_cfg";
    case ProblemCategory::EstimatedFunction:
      return "estimated_function";
    case ProblemCategory::ZeroExtentFunction:
      return "zero_extent_function";
    case ProblemCategory::GapHeuristicFunction:
      return "gap_heuristic_function";
  }
  return "diagnostic";
}

ProblemReport collect_analysis_problems(const AnalysisResult& analysis,
                                        const ProblemReportOptions& options) {
  std::vector<AnalysisProblem> raw;
  for (const Diagnostic& diag : analysis.diagnostics) {
    push_diagnostic(diag, raw);
  }
  for (const Diagnostic& diag : analysis.cfg.diagnostics) {
    push_diagnostic(diag, raw);
  }

  std::unordered_set<std::uint64_t> flagged_indirect_sites;
  for (const IndirectCallTargets& rec : analysis.cfg.indirect_calls) {
    if (!rec.complete()) {
      flagged_indirect_sites.insert(rec.site);
      AnalysisProblem p;
      p.severity = ProblemSeverity::Warning;
      p.category = ProblemCategory::UnresolvedIndirectCall;
      p.address = rec.site;
      p.code = "cfg.unresolved_indirect_call";
      p.message = std::string("unresolved indirect call (state: ") +
                  indirect_call_targets_state_name(rec.state) + ")";
      raw.push_back(std::move(p));
    }
  }
  for (const auto& u : analysis.call_graph.unresolved) {
    if (flagged_indirect_sites.find(u.site) != flagged_indirect_sites.end()) {
      continue;
    }
    AnalysisProblem p;
    p.severity = ProblemSeverity::Warning;
    p.category = ProblemCategory::UnresolvedIndirectCall;
    p.address = u.site;
    p.code = "callgraph.unresolved_call";
    p.message = "unresolved call target";
    raw.push_back(std::move(p));
  }

  for (const Function& fn : analysis.functions) {
    if (!fn.has_extent || fn.block_count == 0) {
      AnalysisProblem p;
      p.severity = ProblemSeverity::Warning;
      p.category = ProblemCategory::ZeroExtentFunction;
      p.address = fn.address;
      p.code = "analysis.zero_extent_function";
      p.message = "function '" + fn.name + "' has no recovered blocks";
      raw.push_back(std::move(p));
    }
    if (options.include_gap_heuristics && fn.from_gap) {
      AnalysisProblem p;
      p.severity = ProblemSeverity::Info;
      p.category = ProblemCategory::GapHeuristicFunction;
      p.address = fn.address;
      p.code = "analysis.gap_heuristic";
      p.message = "function '" + fn.name + "' discovered by gap heuristic";
      raw.push_back(std::move(p));
    }
    if (options.include_estimated_functions && fn.estimated && fn.has_extent &&
        fn.block_count > 0) {
      AnalysisProblem p;
      p.severity = ProblemSeverity::Info;
      p.category = ProblemCategory::EstimatedFunction;
      p.address = fn.address;
      p.code = "analysis.estimated_extent";
      p.message = "function '" + fn.name + "' extent is estimated";
      raw.push_back(std::move(p));
    }
  }

  std::sort(raw.begin(), raw.end(), [](const AnalysisProblem& a, const AnalysisProblem& b) {
    if (a.severity != b.severity) {
      return static_cast<std::uint8_t>(a.severity) > static_cast<std::uint8_t>(b.severity);
    }
    if (a.address != b.address) {
      return a.address < b.address;
    }
    if (a.category != b.category) {
      return static_cast<std::uint8_t>(a.category) < static_cast<std::uint8_t>(b.category);
    }
    if (a.code != b.code) {
      return a.code < b.code;
    }
    return a.message < b.message;
  });
  raw.erase(std::unique(raw.begin(), raw.end()), raw.end());

  ProblemReport report;
  report.total_count = raw.size();
  if (raw.size() > options.max_problems) {
    report.truncated = true;
    raw.resize(options.max_problems);
  }
  report.problems = std::move(raw);
  return report;
}

}  // namespace donkey
