#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/core/cancellation.h"
#include "donkey/core/result.h"

namespace donkey {

struct CallPathOptions {
  /// Maximum number of call edges along a single path (0 only matches source == target).
  std::size_t max_depth = 16;
  /// Maximum number of distinct simple paths returned.
  std::size_t max_paths = 64;
  /// Maximum number of search-state expansions before stopping with truncation.
  std::size_t max_expansions = 100'000;
  /// Maximum number of pending path copies kept queued in `find_call_paths`.
  std::size_t max_pending_paths = 100'000;
  /// Function entry addresses that paths must not traverse (exclusions).
  std::unordered_set<std::uint64_t> excluded_functions;
  /// Optional cooperative cancellation token.
  CancellationToken cancellation_token = CancellationToken::none();
};

/// One simple call path from `source` to `target`.
/// `nodes` has length `edges.size() + 1`, with `nodes.front() == source` and
/// `nodes.back() == target`. Each `edges[i]` has `caller == nodes[i]` and
/// `callee == nodes[i + 1]`, selecting the lowest call-site address when multiple
/// direct call sites share the same `(caller, callee)` pair.
struct CallPath {
  std::vector<std::uint64_t> nodes;
  std::vector<CallGraphEdge> edges;
};

struct CallPathResult {
  std::vector<CallPath> paths;
  std::size_t expansions = 0;
  /// True if search stopped early because `max_paths` or `max_expansions` was reached.
  bool truncated = false;
  /// True if `source` or `target` was listed in `excluded_functions`.
  bool endpoint_excluded = false;
};

/// Find shortest-first simple direct call paths from `source` to `target` in `call_graph`.
/// Uses bounded BFS over simple paths with deterministic callee order (sorted by callee
/// address, then earliest call-site address). Indirect/unresolved calls are never guessed.
[[nodiscard]] Result<CallPathResult> find_call_paths(const CallGraph& call_graph,
                                                     std::uint64_t source, std::uint64_t target,
                                                     const CallPathOptions& options = {});

/// Compute all functions reachable from `source` within `max_depth` direct call edges
/// (excluding `excluded_functions`), returned in sorted order. `source` itself is included
/// when not excluded. Returns `Status::ResourceLimit` (`call_paths.expansion_limit`) if
/// `max_expansions` stops traversal before all queued states are visited.
[[nodiscard]] Result<std::vector<std::uint64_t>> find_reachable_callees(
    const CallGraph& call_graph, std::uint64_t source, const CallPathOptions& options = {});

/// Compute all functions that can reach `target` within `max_depth` direct call edges
/// (excluding `excluded_functions`), returned in sorted order. `target` itself is included
/// when not excluded. Returns `Status::ResourceLimit` (`call_paths.expansion_limit`) if
/// `max_expansions` stops traversal before all queued states are visited.
[[nodiscard]] Result<std::vector<std::uint64_t>> find_reaching_callers(
    const CallGraph& call_graph, std::uint64_t target, const CallPathOptions& options = {});

}  // namespace donkey
