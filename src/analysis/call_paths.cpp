#include "donkey/analysis/call_paths.h"

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>

namespace donkey {

namespace {

constexpr std::size_t kCancelCheckMask = 0xff;

using Adjacency = std::unordered_map<std::uint64_t, std::vector<CallGraphEdge>>;

/// Deduplicate multiple call sites with the same `(caller, callee)` pair, keeping the lowest
/// call-site address for deterministic shortest-first path enumeration.
Result<Adjacency> build_deterministic_adjacency(const CallGraph& call_graph,
                                                const CancellationToken& cancellation_token,
                                                const char* cancel_message) {
  std::map<std::pair<std::uint64_t, std::uint64_t>, CallGraphEdge> unique_edges;
  std::size_t iter = 0;
  for (const auto& edge : call_graph.edges) {
    if ((iter++ & kCancelCheckMask) == 0 && cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled", cancel_message);
    }
    const auto key = std::make_pair(edge.caller, edge.callee);
    auto it = unique_edges.find(key);
    if (it == unique_edges.end() || edge.site < it->second.site) {
      unique_edges[key] = edge;
    }
  }

  Adjacency adj;
  std::size_t build_iter = 0;
  for (const auto& [key, edge] : unique_edges) {
    if ((build_iter++ & kCancelCheckMask) == 0 && cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled", cancel_message);
    }
    adj[key.first].push_back(edge);
  }
  return adj;
}

bool contains_node(const std::vector<std::uint64_t>& nodes, std::uint64_t target) {
  return std::find(nodes.begin(), nodes.end(), target) != nodes.end();
}

}  // namespace

Result<CallPathResult> find_call_paths(const CallGraph& call_graph, std::uint64_t source,
                                       std::uint64_t target, const CallPathOptions& options) {
  CallPathResult out;

  if (options.cancellation_token.is_cancelled()) {
    return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                            "Call-path search was cancelled");
  }

  if (options.excluded_functions.count(source) != 0 ||
      options.excluded_functions.count(target) != 0) {
    out.endpoint_excluded = true;
    return out;
  }

  if (options.max_paths == 0) {
    out.truncated = true;
    return out;
  }

  if (source == target) {
    CallPath trivial;
    trivial.nodes.push_back(source);
    out.paths.push_back(std::move(trivial));
    return out;
  }

  if (options.max_depth == 0) {
    return out;
  }

  auto adj_res = build_deterministic_adjacency(call_graph, options.cancellation_token,
                                               "Call-path search was cancelled");
  if (!adj_res) {
    return adj_res.diagnostic();
  }
  const Adjacency& adj = adj_res.value();

  // Reverse reachability pruning: only expand nodes that can still reach `target` within the
  // remaining depth budget, without touching excluded functions.
  std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> rev_adj;
  std::size_t rev_iter = 0;
  for (const auto& [caller, edges] : adj) {
    if ((rev_iter++ & kCancelCheckMask) == 0 && options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                              "Call-path search was cancelled");
    }
    if (options.excluded_functions.count(caller) != 0) {
      continue;
    }
    for (const auto& edge : edges) {
      if ((rev_iter++ & kCancelCheckMask) == 0 && options.cancellation_token.is_cancelled()) {
        return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                                "Call-path search was cancelled");
      }
      if (options.excluded_functions.count(edge.callee) != 0) {
        continue;
      }
      rev_adj[edge.callee].push_back(caller);
    }
  }

  std::unordered_map<std::uint64_t, std::size_t> min_dist_to_target;
  std::deque<std::uint64_t> rev_queue;
  min_dist_to_target[target] = 0;
  rev_queue.push_back(target);

  while (!rev_queue.empty()) {
    if (options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                              "Call-path search was cancelled");
    }
    const std::uint64_t node = rev_queue.front();
    rev_queue.pop_front();
    const std::size_t dist = min_dist_to_target[node];
    if (dist >= options.max_depth) {
      continue;
    }
    auto it = rev_adj.find(node);
    if (it == rev_adj.end()) {
      continue;
    }
    for (const std::uint64_t pred : it->second) {
      if (min_dist_to_target.find(pred) == min_dist_to_target.end()) {
        min_dist_to_target[pred] = dist + 1;
        rev_queue.push_back(pred);
      }
    }
  }

  if (min_dist_to_target.find(source) == min_dist_to_target.end()) {
    return out;
  }

  std::deque<CallPath> queue;
  CallPath start;
  start.nodes.push_back(source);
  queue.push_back(std::move(start));

  while (!queue.empty()) {
    if (options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                              "Call-path search was cancelled");
    }
    if (out.expansions >= options.max_expansions) {
      out.truncated = true;
      break;
    }

    CallPath current = std::move(queue.front());
    queue.pop_front();
    ++out.expansions;

    const std::uint64_t tail = current.nodes.back();
    const std::size_t depth = current.edges.size();
    if (depth >= options.max_depth) {
      continue;
    }

    auto it = adj.find(tail);
    if (it == adj.end()) {
      continue;
    }

    for (const auto& edge : it->second) {
      const std::uint64_t next = edge.callee;
      if (options.excluded_functions.count(next) != 0) {
        continue;
      }
      if (contains_node(current.nodes, next)) {
        continue;
      }
      const auto dist_it = min_dist_to_target.find(next);
      if (dist_it == min_dist_to_target.end()) {
        continue;
      }
      if (depth + 1 + dist_it->second > options.max_depth) {
        continue;
      }

      if (next == target) {
        CallPath extended = current;
        extended.nodes.push_back(next);
        extended.edges.push_back(edge);
        out.paths.push_back(std::move(extended));
        if (out.paths.size() >= options.max_paths) {
          out.truncated = true;
          return out;
        }
      } else {
        if (queue.size() >= options.max_pending_paths) {
          out.truncated = true;
          return out;
        }
        CallPath extended = current;
        extended.nodes.push_back(next);
        extended.edges.push_back(edge);
        queue.push_back(std::move(extended));
      }
    }
  }

  return out;
}

Result<std::vector<std::uint64_t>> find_reachable_callees(const CallGraph& call_graph,
                                                          std::uint64_t source,
                                                          const CallPathOptions& options) {
  if (options.cancellation_token.is_cancelled()) {
    return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                            "Reachability search was cancelled");
  }

  std::vector<std::uint64_t> result;
  if (options.excluded_functions.count(source) != 0) {
    return result;
  }

  auto adj_res = build_deterministic_adjacency(call_graph, options.cancellation_token,
                                               "Reachability search was cancelled");
  if (!adj_res) {
    return adj_res.diagnostic();
  }
  const Adjacency& adj = adj_res.value();
  std::set<std::uint64_t> visited;
  std::deque<std::pair<std::uint64_t, std::size_t>> queue;
  visited.insert(source);
  queue.emplace_back(source, 0);

  std::size_t expansions = 0;
  while (!queue.empty()) {
    if (options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                              "Reachability search was cancelled");
    }
    const auto [node, depth] = queue.front();
    queue.pop_front();
    if (depth >= options.max_depth) {
      continue;
    }
    if (expansions >= options.max_expansions) {
      return Diagnostic::make(
          Status::ResourceLimit, "call_paths.expansion_limit",
          "Reachability search exceeded max_expansions before completing traversal");
    }
    ++expansions;

    auto it = adj.find(node);
    if (it == adj.end()) {
      continue;
    }

    for (const auto& edge : it->second) {
      if (options.excluded_functions.count(edge.callee) != 0) {
        continue;
      }
      if (visited.insert(edge.callee).second && depth + 1 < options.max_depth) {
        queue.emplace_back(edge.callee, depth + 1);
      }
    }
  }

  result.assign(visited.begin(), visited.end());
  return result;
}

Result<std::vector<std::uint64_t>> find_reaching_callers(const CallGraph& call_graph,
                                                         std::uint64_t target,
                                                         const CallPathOptions& options) {
  if (options.cancellation_token.is_cancelled()) {
    return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                            "Reverse reachability search was cancelled");
  }

  std::vector<std::uint64_t> result;
  if (options.excluded_functions.count(target) != 0) {
    return result;
  }

  std::map<std::uint64_t, std::set<std::uint64_t>> rev_adj;
  std::size_t iter = 0;
  for (const auto& edge : call_graph.edges) {
    if ((iter++ & kCancelCheckMask) == 0 && options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                              "Reverse reachability search was cancelled");
    }
    if (options.excluded_functions.count(edge.caller) != 0 ||
        options.excluded_functions.count(edge.callee) != 0) {
      continue;
    }
    rev_adj[edge.callee].insert(edge.caller);
  }

  std::set<std::uint64_t> visited;
  std::deque<std::pair<std::uint64_t, std::size_t>> queue;
  visited.insert(target);
  queue.emplace_back(target, 0);

  std::size_t expansions = 0;
  while (!queue.empty()) {
    if (options.cancellation_token.is_cancelled()) {
      return Diagnostic::make(Status::Cancelled, "call_paths.cancelled",
                              "Reverse reachability search was cancelled");
    }
    const auto [node, depth] = queue.front();
    queue.pop_front();
    if (depth >= options.max_depth) {
      continue;
    }
    if (expansions >= options.max_expansions) {
      return Diagnostic::make(
          Status::ResourceLimit, "call_paths.expansion_limit",
          "Reverse reachability search exceeded max_expansions before completing traversal");
    }
    ++expansions;

    const auto it = rev_adj.find(node);
    if (it == rev_adj.end()) {
      continue;
    }

    for (const std::uint64_t caller : it->second) {
      if (visited.insert(caller).second && depth + 1 < options.max_depth) {
        queue.emplace_back(caller, depth + 1);
      }
    }
  }

  result.assign(visited.begin(), visited.end());
  return result;
}

}  // namespace donkey
