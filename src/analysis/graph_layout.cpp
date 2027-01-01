#include "donkey/analysis/graph_layout.h"

#include <algorithm>
#include <unordered_map>
#include <utility>

namespace donkey {

GraphLayout layout_function_graph(const ControlFlowGraph& cfg, FunctionId function,
                                  const GraphLayoutOptions& options) {
  GraphLayout layout;
  std::vector<std::size_t> blocks;
  for (std::size_t i = 0; i < cfg.blocks.size(); ++i) {
    if (cfg.blocks[i].function == function) {
      blocks.push_back(i);
    }
  }
  layout.total_blocks = blocks.size();
  if (blocks.empty()) {
    return layout;
  }
  std::sort(blocks.begin(), blocks.end(), [&](std::size_t a, std::size_t b) {
    return cfg.blocks[a].address < cfg.blocks[b].address;
  });
  if (blocks.size() > options.max_nodes) {
    blocks.resize(options.max_nodes);
    layout.truncated = true;
  }
  const std::size_t count = blocks.size();

  // Block start address -> position in `blocks`.
  std::unordered_map<std::uint64_t, std::size_t> by_address;
  by_address.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    by_address.emplace(cfg.blocks[blocks[i]].address, i);
  }
  // Edges sorted by source address, so each block finds its own with a
  // binary search over [address, end_address).
  std::vector<const CfgEdge*> edges;
  edges.reserve(cfg.edges.size());
  for (const CfgEdge& edge : cfg.edges) {
    if (edge.to != 0 && edge.kind != CfgEdgeKind::Call && edge.kind != CfgEdgeKind::TailCall &&
        edge.kind != CfgEdgeKind::LandingPad) {
      edges.push_back(&edge);
    }
  }
  std::sort(edges.begin(), edges.end(),
            [](const CfgEdge* a, const CfgEdge* b) { return a->from < b->from; });

  std::vector<std::uint32_t> rank(count, 0);
  std::vector<bool> visited(count, false);
  std::vector<std::pair<std::size_t, std::size_t>> intra_edges;
  visited[0] = true;
  std::vector<std::size_t> frontier{0};
  std::uint32_t deepest = 0;
  while (!frontier.empty()) {
    std::vector<std::size_t> next;
    for (const std::size_t index : frontier) {
      const BasicBlock& source = cfg.blocks[blocks[index]];
      auto it = std::lower_bound(
          edges.begin(), edges.end(), source.address,
          [](const CfgEdge* edge, std::uint64_t value) { return edge->from < value; });
      for (; it != edges.end() && (*it)->from < source.end_address; ++it) {
        const auto target = by_address.find((*it)->to);
        if (target == by_address.end()) {
          continue;
        }
        intra_edges.emplace_back(index, target->second);
        if (visited[target->second]) {
          continue;
        }
        visited[target->second] = true;
        rank[target->second] = rank[index] + 1;
        deepest = std::max(deepest, rank[target->second]);
        next.push_back(target->second);
      }
    }
    frontier = std::move(next);
  }
  for (std::size_t i = 0; i < count; ++i) {
    if (!visited[i]) {
      rank[i] = deepest + 1;
    }
  }

  std::vector<std::vector<std::size_t>> preds(count);
  for (const auto& [from, to] : intra_edges) {
    if (rank[from] < rank[to]) {
      preds[to].push_back(from);
    }
  }

  auto height_of = [&](const BasicBlock& block) {
    const std::size_t lines =
        std::min<std::size_t>(block.instruction_count, options.max_lines_per_node);
    return options.header_height + options.node_padding * 2.0f +
           static_cast<float>(lines) * options.line_height;
  };
  const std::size_t num_ranks = static_cast<std::size_t>(deepest) + 2;
  std::vector<std::vector<std::size_t>> layers(num_ranks);
  std::vector<float> column_height(num_ranks, 0.0f);
  for (std::size_t i = 0; i < count; ++i) {
    layers[rank[i]].push_back(i);
    column_height[rank[i]] += height_of(cfg.blocks[blocks[i]]) + options.row_gap;
  }

  // Stack each column top to bottom, centred on y = 0. Within each reachable rank > 0, order
  // blocks by the mean vertical center of their earlier-rank predecessors (ties broken by address)
  // to avoid unnecessary edge crossings.
  std::vector<float> y_of(count, 0.0f);
  std::vector<float> center_y(count, 0.0f);
  for (std::size_t r = 0; r < num_ranks; ++r) {
    auto& layer = layers[r];
    if (r > 0 && r <= deepest && layer.size() > 1) {
      struct SortKey {
        bool has_pred = false;
        double avg_y = 0.0;
        std::size_t index = 0;
      };
      std::vector<SortKey> keys;
      keys.reserve(layer.size());
      for (const std::size_t idx : layer) {
        SortKey key;
        key.index = idx;
        if (!preds[idx].empty()) {
          double sum = 0.0;
          for (const std::size_t p : preds[idx]) {
            sum += static_cast<double>(center_y[p]);
          }
          key.has_pred = true;
          key.avg_y = sum / static_cast<double>(preds[idx].size());
        }
        keys.push_back(key);
      }
      std::sort(keys.begin(), keys.end(), [](const SortKey& a, const SortKey& b) {
        if (a.has_pred != b.has_pred) {
          return a.has_pred;
        }
        if (a.avg_y != b.avg_y) {
          return a.avg_y < b.avg_y;
        }
        return a.index < b.index;
      });
      for (std::size_t j = 0; j < layer.size(); ++j) {
        layer[j] = keys[j].index;
      }
    }
    float cursor = -column_height[r] * 0.5f;
    for (const std::size_t idx : layer) {
      const float h = height_of(cfg.blocks[blocks[idx]]);
      y_of[idx] = cursor;
      center_y[idx] = cursor + h * 0.5f;
      cursor += h + options.row_gap;
    }
  }
  layout.nodes.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    const BasicBlock& block = cfg.blocks[blocks[i]];
    GraphNode node;
    node.block_index = blocks[i];
    node.rank = rank[i];
    node.width = options.node_width;
    node.height = height_of(block);
    node.x = static_cast<float>(rank[i]) * (options.node_width + options.column_gap);
    node.y = y_of[i];
    layout.nodes.push_back(node);
  }
  return layout;
}

}  // namespace donkey
