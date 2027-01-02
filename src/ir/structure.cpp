#include "ir_internal.h"
#include "registers.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace donkey::detail {

Graph build_graph(const IrFunction& function) {
  Graph graph;
  const std::size_t count = function.blocks.size();
  graph.successors.resize(count);
  graph.predecessors.resize(count);

  auto add_edge = [&](BlockId from, BlockId to) {
    if (to >= count) {
      graph.valid = false;
      return;
    }
    graph.successors[from].push_back(to);
    graph.predecessors[to].push_back(from);
  };

  for (BlockId index = 0; index < count; ++index) {
    if (function.blocks[index].statements.empty()) {
      graph.valid = false;
      continue;
    }
    const IrStatement& terminator = function.blocks[index].statements.back();
    switch (terminator.op) {
      case IrOp::Return:
        break;
      case IrOp::Branch:
        add_edge(index, terminator.a.block);
        break;
      case IrOp::CondBranch:
        add_edge(index, terminator.b.block);
        if (index + 1 < count) {
          add_edge(index, index + 1);
        } else {
          graph.valid = false;
        }
        break;
      case IrOp::Switch:
        if (terminator.a.kind == IrOperandKind::Block && terminator.a.block < count) {
          add_edge(index, terminator.a.block);
        } else {
          graph.valid = false;
        }
        for (const auto& sc : terminator.switch_cases) {
          if (sc.target_block < count) {
            add_edge(index, sc.target_block);
          } else {
            graph.valid = false;
          }
        }
        break;
      default:
        graph.valid = false;
        break;
    }
  }
  for (auto& successors : graph.successors) {
    std::sort(successors.begin(), successors.end());
    successors.erase(std::unique(successors.begin(), successors.end()), successors.end());
  }
  return graph;
}

bool has_unreachable_block(const Graph& graph) {
  const std::size_t count = graph.successors.size();
  if (count == 0) {
    return false;
  }
  std::vector<bool> seen(count, false);
  std::vector<BlockId> stack{0};
  seen[0] = true;
  std::size_t reached = 1;
  while (!stack.empty()) {
    const BlockId block = stack.back();
    stack.pop_back();
    for (const BlockId successor : graph.successors[block]) {
      if (successor < count && !seen[successor]) {
        seen[successor] = true;
        ++reached;
        stack.push_back(successor);
      }
    }
  }
  return reached != count;
}

BlockId choose_loop_follow(const Graph& graph, const std::vector<bool>& body,
                           const std::vector<std::size_t>& rank) {
  const std::size_t count = graph.successors.size();
  std::vector<BlockId> exits;
  for (BlockId block = 0; block < count; ++block) {
    if (!body[block]) {
      continue;
    }
    for (const BlockId successor : graph.successors[block]) {
      if (!body[successor]) {
        exits.push_back(successor);
      }
    }
  }
  std::sort(exits.begin(), exits.end());
  exits.erase(std::unique(exits.begin(), exits.end()), exits.end());
  // A body block counts for an exit when every path from it reaches that exit before it leaves the
  // loop by any other non-return exit (a return block is an exit that needs no follow). That
  // depends only on the non-return exits the block can reach inside the loop: none, exactly one
  // (which), or several. Each block is labelled once, backwards from the exits, so each candidate's
  // count is a lookup (a search per exit and block was cubic). Labels only grow: none, one exit,
  // several, so each block changes at most twice.
  constexpr BlockId kNone = kNoBlock;
  constexpr BlockId kSeveral = kNoBlock - 1;
  const auto merge = [](BlockId current, BlockId incoming) {
    if (incoming == kNone || current == incoming) {
      return current;
    }
    if (current == kNone) {
      return incoming;
    }
    return kSeveral;
  };
  std::vector<BlockId> label(count, kNone);
  std::vector<BlockId> worklist;
  for (BlockId block = 0; block < count; ++block) {
    if (!body[block]) {
      continue;
    }
    for (const BlockId successor : graph.successors[block]) {
      if (!body[successor] && !graph.successors[successor].empty()) {
        label[block] = merge(label[block], successor);
      }
    }
    if (label[block] != kNone) {
      worklist.push_back(block);
    }
  }
  while (!worklist.empty()) {
    const BlockId block = worklist.back();
    worklist.pop_back();
    for (const BlockId predecessor : graph.predecessors[block]) {
      if (!body[predecessor]) {
        continue;
      }
      const BlockId merged = merge(label[predecessor], label[block]);
      if (merged != label[predecessor]) {
        label[predecessor] = merged;
        worklist.push_back(predecessor);
      }
    }
  }
  std::size_t reach_none = 0;
  std::vector<std::size_t> reach_only(count, 0);
  for (BlockId block = 0; block < count; ++block) {
    if (!body[block]) {
      continue;
    }
    if (label[block] == kNone) {
      ++reach_none;
    } else if (label[block] != kSeveral) {
      ++reach_only[label[block]];
    }
  }
  BlockId best = kNoBlock;
  std::size_t best_count = 0;
  for (const BlockId exit : exits) {
    const std::size_t reach = reach_none + (graph.successors[exit].empty() ? 0 : reach_only[exit]);
    if (reach > best_count ||
        (reach == best_count && best != kNoBlock && rank[exit] < rank[best])) {
      best_count = reach;
      best = exit;
    }
  }
  return best_count > 0 ? best : kNoBlock;
}

Dominators::Dominators(const Graph& graph) {
  const std::size_t count = graph.successors.size();
  idom_.assign(count, kNoBlock);
  reachable_.assign(count, false);
  enter_.assign(count, 0);
  leave_.assign(count, 0);
  if (count == 0) {
    return;
  }
  // Reverse postorder from the entry, iteratively (no recursion on a deep graph).
  std::vector<BlockId> postorder;
  postorder.reserve(count);
  std::vector<std::pair<BlockId, std::size_t>> path{{0, 0}};
  reachable_[0] = true;
  while (!path.empty()) {
    auto& [block, next] = path.back();
    if (next < graph.successors[block].size()) {
      const BlockId successor = graph.successors[block][next++];
      if (successor < count && !reachable_[successor]) {
        reachable_[successor] = true;
        path.emplace_back(successor, 0);
      }
      continue;
    }
    postorder.push_back(block);
    path.pop_back();
  }
  std::vector<std::size_t> order_of(count, 0);  // postorder number
  for (std::size_t i = 0; i < postorder.size(); ++i) {
    order_of[postorder[i]] = i;
  }
  // Cooper, Harvey and Kennedy, "A Simple, Fast Dominance Algorithm": iterate in reverse postorder
  // until no immediate dominator changes.
  const auto intersect = [&](BlockId a, BlockId b) {
    while (a != b) {
      while (order_of[a] < order_of[b]) {
        a = idom_[a];
      }
      while (order_of[b] < order_of[a]) {
        b = idom_[b];
      }
    }
    return a;
  };
  idom_[0] = 0;
  bool changed = true;
  while (changed) {
    changed = false;
    for (auto it = postorder.rbegin(); it != postorder.rend(); ++it) {
      const BlockId block = *it;
      if (block == 0) {
        continue;
      }
      BlockId chosen = kNoBlock;
      for (const BlockId predecessor : graph.predecessors[block]) {
        if (predecessor >= count || !reachable_[predecessor] || idom_[predecessor] == kNoBlock) {
          continue;
        }
        chosen = chosen == kNoBlock ? predecessor : intersect(predecessor, chosen);
      }
      if (chosen != kNoBlock && idom_[block] != chosen) {
        idom_[block] = chosen;
        changed = true;
      }
    }
  }
  // Number the dominator tree in preorder: `a` dominates `b` when b's number lies in a's range.
  std::vector<std::vector<BlockId>> children(count);
  for (BlockId block = 1; block < count; ++block) {
    if (reachable_[block] && idom_[block] != kNoBlock) {
      children[idom_[block]].push_back(block);
    }
  }
  std::uint32_t number = 0;
  std::vector<std::pair<BlockId, std::size_t>> walk{{0, 0}};
  enter_[0] = number++;
  while (!walk.empty()) {
    auto& [block, next] = walk.back();
    if (next < children[block].size()) {
      const BlockId child = children[block][next++];
      enter_[child] = number++;
      walk.emplace_back(child, 0);
      continue;
    }
    leave_[block] = number - 1;
    walk.pop_back();
  }
  idom_[0] = kNoBlock;
}

bool Dominators::dominates(BlockId dominator, BlockId block) const {
  if (block >= idom_.size() || dominator >= idom_.size()) {
    return false;
  }
  if (!reachable_[block]) {
    return true;  // a block the entry does not reach: every block, as its full bit set said
  }
  return reachable_[dominator] && enter_[dominator] <= enter_[block] &&
         enter_[block] <= leave_[dominator];
}

BlockId Dominators::immediate(BlockId block) const {
  return block < idom_.size() ? idom_[block] : kNoBlock;
}

Dominators compute_dominators(const Graph& graph) {
  return Dominators(graph);
}

namespace {

/// Immediate post-dominator of every block: the block that every path from it to the exit passes
/// first, with the exit (`count`) for a block that only the exit post-dominates. Computed with the
/// iterative dominator algorithm of Cooper, Harvey and Kennedy on the reversed graph, rooted at a
/// virtual exit that every return block feeds. A block that cannot reach the exit gets the exit.
/// Linear in the graph size per pass (no bit sets), so the cost does not grow with the square of
/// the block count.
std::vector<BlockId> immediate_post_dominators_of(const Graph& graph) {
  const std::size_t count = graph.successors.size();
  const BlockId exit = count;
  // In the reversed graph the predecessors of a block are its successors, and a block with no
  // successors is preceded by the exit.
  const std::vector<BlockId> preceded_by_exit{exit};
  // Postorder over the reversed graph from the exit (its successors are the return blocks).
  std::vector<BlockId> postorder;
  std::vector<bool> seen(count + 1, false);
  std::vector<std::pair<BlockId, std::size_t>> path{{exit, 0}};
  seen[exit] = true;
  const auto reversed_successors = [&](BlockId node) -> std::vector<BlockId> {
    if (node == exit) {
      std::vector<BlockId> returns;
      for (BlockId block = 0; block < count; ++block) {
        if (graph.successors[block].empty()) {
          returns.push_back(block);
        }
      }
      return returns;
    }
    return graph.predecessors[node];
  };
  std::vector<std::vector<BlockId>> reversed_succ_cache(count + 1);
  reversed_succ_cache[exit] = reversed_successors(exit);
  while (!path.empty()) {
    const BlockId node = path.back().first;
    const std::size_t next = path.back().second;
    if (next == reversed_succ_cache[node].size()) {
      postorder.push_back(node);
      path.pop_back();
      continue;
    }
    path.back().second = next + 1;
    const BlockId successor = reversed_succ_cache[node][next];
    if (!seen[successor]) {
      seen[successor] = true;
      reversed_succ_cache[successor] = reversed_successors(successor);
      path.emplace_back(successor, 0);
    }
  }
  std::vector<std::size_t> rank(count + 1, 0);
  std::vector<BlockId> order(postorder.rbegin(), postorder.rend());  // reverse postorder
  for (std::size_t index = 0; index < order.size(); ++index) {
    rank[order[index]] = index;
  }
  std::vector<BlockId> idom(count + 1, kNoBlock);
  idom[exit] = exit;
  const auto intersect = [&](BlockId a, BlockId b) {
    while (a != b) {
      while (rank[a] > rank[b]) {
        a = idom[a];
      }
      while (rank[b] > rank[a]) {
        b = idom[b];
      }
    }
    return a;
  };
  bool changed = true;
  while (changed) {
    changed = false;
    for (const BlockId node : order) {
      if (node == exit) {
        continue;
      }
      BlockId next = kNoBlock;
      const std::vector<BlockId>& predecessors =
          graph.successors[node].empty() ? preceded_by_exit : graph.successors[node];
      for (const BlockId predecessor : predecessors) {
        if (idom[predecessor] == kNoBlock) {
          continue;  // not processed yet
        }
        next = next == kNoBlock ? predecessor : intersect(predecessor, next);
      }
      if (next != idom[node]) {
        idom[node] = next;
        changed = true;
      }
    }
  }
  std::vector<BlockId> immediate(count, exit);
  for (BlockId block = 0; block < count; ++block) {
    if (idom[block] != kNoBlock && idom[block] != exit) {
      immediate[block] = idom[block];
    }
  }
  return immediate;
}

struct Loop {
  BlockId header = 0;
  BlockId exit = 0;
  bool is_do_while = false;
  bool negate_condition = false;
};

/// A loop that prints as `for (init; test; step)`: either a while loop whose init is in the
/// block before the header (step is one statement for a register or three for a counter in memory),
/// or a guarded do-while loop (G04-T3) whose entry guard proves the latch condition holds on entry
/// (`guard != kNoBlock`). When `guard_folded` is true, the `if (guard)` itself is replaced by the
/// `for` header; otherwise the `if (guard)` stays outside.
struct ForPlan {
  bool is_guarded_do_while = false;
  bool has_init = true;
  bool init_is_zero_idiom = false;
  BlockId preheader = 0;
  std::size_t init_index = 0;
  BlockId latch = 0;
  std::size_t step_first = 0;
  std::size_t step_last = 0;
  BlockId guard = kNoBlock;
  BlockId guard_preheader = kNoBlock;
  bool guard_negated = false;
  bool guard_folded = false;
};

// ---- Guarded do-while -> for helpers (G04-T3) ------------------------------------------------

std::uint64_t width_mask_u64(std::uint8_t width) {
  return width >= 8 ? ~std::uint64_t{0} : ((std::uint64_t{1} << (8U * width)) - 1U);
}

std::uint64_t signed_max_u64(std::uint8_t width) {
  return width_mask_u64(width) >> 1U;
}

bool is_64bit_gpr(const std::string& name) {
  static const char* const kNamed[] = {"rax", "rbx", "rcx", "rdx", "rsi",
                                       "rdi", "rbp", "rsp", "sp"};
  for (const char* gpr : kNamed) {
    if (name == gpr) {
      return true;
    }
  }
  if (name.size() >= 2 && (name[0] == 'r' || name[0] == 'x')) {
    unsigned index = 0;
    for (std::size_t i = 1; i < name.size(); ++i) {
      if (name[i] < '0' || name[i] > '9') {
        return false;
      }
      index = index * 10U + static_cast<unsigned>(name[i] - '0');
    }
    return name[0] == 'r' ? (index >= 8U && index <= 15U) : (index <= 30U);
  }
  return false;
}

bool is_counter_register_family(const std::string& fam) {
  return !fam.empty() && fam.rfind("var_", 0) != 0 && fam != "rsp" && fam != "sp" && fam != "rbp" &&
         fam != "xzr";
}

bool is_zeroing_self(const IrStatement& statement) {
  return (statement.op == IrOp::Xor || statement.op == IrOp::Sub) &&
         (statement.width == 4 || statement.width == 8) &&
         statement.dest.kind == IrOperandKind::Register &&
         statement.a.kind == IrOperandKind::Register &&
         statement.b.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
         statement.dest.reg == statement.a.reg && statement.a.reg == statement.b.reg &&
         statement.dest.width == statement.width && statement.a.width == statement.width &&
         statement.b.width == statement.width;
}

bool is_pure_non_flag_reading_reg_stmt(const IrStatement& statement) {
  if (statement.condition != IrCondition::None || statement.width == 0 || statement.width > 8 ||
      statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
    return false;
  }
  switch (statement.op) {
    case IrOp::Lea:
      return statement.a.kind == IrOperandKind::Memory && statement.b.kind == IrOperandKind::None &&
             statement.c.kind == IrOperandKind::None;
    case IrOp::Assign:
    case IrOp::Add:
    case IrOp::Sub:
    case IrOp::Mul:
    case IrOp::And:
    case IrOp::Or:
    case IrOp::Xor:
    case IrOp::Shl:
    case IrOp::Shr:
    case IrOp::Sar:
    case IrOp::ZeroExtend:
    case IrOp::SignExtend:
      for (const IrOperand* operand : {&statement.a, &statement.b, &statement.c}) {
        if (operand->kind != IrOperandKind::None && operand->kind != IrOperandKind::Register &&
            operand->kind != IrOperandKind::Constant) {
          return false;
        }
      }
      return true;
    default:
      return false;
  }
}

bool operand_reads_family(const IrOperand& operand, const std::string& fam) {
  if (operand.kind == IrOperandKind::Register) {
    return !operand.reg.empty() && internal::register_family(operand.reg) == fam;
  }
  if (operand.kind == IrOperandKind::Memory) {
    return (!operand.reg.empty() && internal::register_family(operand.reg) == fam) ||
           (!operand.index.empty() && internal::register_family(operand.index) == fam);
  }
  return false;
}

bool stmt_reads_family(const IrStatement& statement, const std::string& fam) {
  if (statement.op == IrOp::Unsupported) {
    return true;
  }
  if (statement.op == IrOp::Call) {
    if (!statement.signature_inferred || !statement.call_model.empty()) {
      return true;
    }
    for (const IrOperand& argument : statement.call_arguments) {
      if (operand_reads_family(argument, fam)) {
        return true;
      }
    }
    return operand_reads_family(statement.a, fam);
  }
  if (operand_reads_family(statement.a, fam) || operand_reads_family(statement.b, fam) ||
      operand_reads_family(statement.c, fam)) {
    return true;
  }
  if (statement.dest.kind == IrOperandKind::Memory && operand_reads_family(statement.dest, fam)) {
    return true;
  }
  if ((statement.op == IrOp::CondAssign || statement.op == IrOp::Switch) &&
      operand_reads_family(statement.dest, fam)) {
    return true;
  }
  return false;
}

bool stmt_writes_family(const IrStatement& statement, const std::string& fam) {
  if (statement.op == IrOp::Unsupported) {
    return true;
  }
  if (statement.op == IrOp::Call) {
    if (statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
        internal::register_family(statement.dest.reg) == fam) {
      return true;
    }
    if (!statement.signature_inferred || !statement.call_model.empty()) {
      return true;
    }
    return std::find(statement.call_writes.begin(), statement.call_writes.end(), fam) !=
           statement.call_writes.end();
  }
  return statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
         internal::register_family(statement.dest.reg) == fam;
}

std::optional<IrCondition> complement_ir_condition(IrCondition condition) {
  switch (condition) {
    case IrCondition::Equal:
      return IrCondition::NotEqual;
    case IrCondition::NotEqual:
      return IrCondition::Equal;
    case IrCondition::UnsignedLess:
      return IrCondition::UnsignedGreaterEqual;
    case IrCondition::UnsignedGreaterEqual:
      return IrCondition::UnsignedLess;
    case IrCondition::UnsignedGreater:
      return IrCondition::UnsignedLessEqual;
    case IrCondition::UnsignedLessEqual:
      return IrCondition::UnsignedGreater;
    case IrCondition::SignedLess:
      return IrCondition::SignedGreaterEqual;
    case IrCondition::SignedGreaterEqual:
      return IrCondition::SignedLess;
    case IrCondition::SignedGreater:
      return IrCondition::SignedLessEqual;
    case IrCondition::SignedLessEqual:
      return IrCondition::SignedGreater;
    case IrCondition::Zero:
      return IrCondition::NonZero;
    case IrCondition::NonZero:
      return IrCondition::Zero;
    case IrCondition::Carry:
      return IrCondition::NoCarry;
    case IrCondition::NoCarry:
      return IrCondition::Carry;
    case IrCondition::Parity:
      return IrCondition::NoParity;
    case IrCondition::NoParity:
      return IrCondition::Parity;
    case IrCondition::Overflow:
      return IrCondition::NoOverflow;
    case IrCondition::NoOverflow:
      return IrCondition::Overflow;
    default:
      return std::nullopt;
  }
}

std::optional<IrCondition> flip_ir_condition(IrCondition condition) {
  switch (condition) {
    case IrCondition::Equal:
    case IrCondition::NotEqual:
      return condition;
    case IrCondition::SignedLess:
      return IrCondition::SignedGreater;
    case IrCondition::SignedGreater:
      return IrCondition::SignedLess;
    case IrCondition::SignedLessEqual:
      return IrCondition::SignedGreaterEqual;
    case IrCondition::SignedGreaterEqual:
      return IrCondition::SignedLessEqual;
    case IrCondition::UnsignedLess:
      return IrCondition::UnsignedGreater;
    case IrCondition::UnsignedGreater:
      return IrCondition::UnsignedLess;
    case IrCondition::UnsignedLessEqual:
      return IrCondition::UnsignedGreaterEqual;
    case IrCondition::UnsignedGreaterEqual:
      return IrCondition::UnsignedLessEqual;
    default:
      return std::nullopt;
  }
}

IrCondition normalize_compare_condition(IrOp op, IrCondition condition) {
  if (op == IrOp::Compare || op == IrOp::Test) {
    if (condition == IrCondition::Zero) {
      return IrCondition::Equal;
    }
    if (condition == IrCondition::NonZero) {
      return IrCondition::NotEqual;
    }
  }
  return condition;
}

struct BranchTest {
  const IrStatement* producer = nullptr;
  std::size_t producer_index = 0;
  IrCondition cond = IrCondition::None;
};

std::optional<BranchTest> extract_branch_test(const IrBlock& block, bool negate) {
  if (block.statements.size() < 2) {
    return std::nullopt;
  }
  const IrStatement& branch = block.statements.back();
  if (branch.op != IrOp::CondBranch || branch.condition == IrCondition::None) {
    return std::nullopt;
  }
  const std::size_t producer_index = block.statements.size() - 2;
  const IrStatement& producer = block.statements[producer_index];
  if (producer.op != IrOp::Compare && producer.op != IrOp::Test) {
    return std::nullopt;
  }
  if (producer.width != 1 && producer.width != 2 && producer.width != 4 && producer.width != 8) {
    return std::nullopt;
  }
  IrCondition cond = branch.condition;
  if (negate) {
    const auto complement = complement_ir_condition(cond);
    if (!complement) {
      return std::nullopt;
    }
    cond = *complement;
  }
  return BranchTest{&producer, producer_index, normalize_compare_condition(producer.op, cond)};
}

bool same_operand_exact(const IrOperand& a, const IrOperand& b, bool allow_memory) {
  if (a.kind != b.kind || a.width != b.width) {
    return false;
  }
  switch (a.kind) {
    case IrOperandKind::Register:
      return !a.reg.empty() && a.reg == b.reg;
    case IrOperandKind::Constant: {
      const std::uint64_t mask = width_mask_u64(a.width);
      return (a.constant & mask) == (b.constant & mask);
    }
    case IrOperandKind::Memory:
      return allow_memory && a.reg == b.reg && a.index == b.index && a.scale == b.scale &&
             a.constant == b.constant;
    default:
      return false;
  }
}

bool same_branch_test(const BranchTest& g, const BranchTest& l, bool allow_memory) {
  if (g.producer->op != l.producer->op || g.producer->width != l.producer->width) {
    return false;
  }
  if (same_operand_exact(g.producer->a, l.producer->a, allow_memory) &&
      same_operand_exact(g.producer->b, l.producer->b, allow_memory) && g.cond == l.cond) {
    return true;
  }
  if (g.producer->op == IrOp::Test) {
    // Test computes bitwise `a & b` (commutative): swapping operands never reverses the condition.
    return same_operand_exact(g.producer->a, l.producer->b, allow_memory) &&
           same_operand_exact(g.producer->b, l.producer->a, allow_memory) && g.cond == l.cond;
  }
  if (g.producer->op == IrOp::Compare) {
    if (const auto flipped = flip_ir_condition(l.cond);
        flipped && same_operand_exact(g.producer->a, l.producer->b, allow_memory) &&
        same_operand_exact(g.producer->b, l.producer->a, allow_memory) && g.cond == *flipped) {
      return true;
    }
  }
  return false;
}

bool is_branch_only_preheader(const IrBlock& block, BlockId target) {
  if (block.statements.size() != 1) {
    return false;
  }
  const IrStatement& back = block.statements.back();
  return back.op == IrOp::Branch && back.a.kind == IrOperandKind::Block && back.a.block == target;
}

struct ValueFact {
  std::uint8_t width = 0;
  bool zero_ext_8 = false;  // true when a 4-byte write zero-extends to 8 bytes on this 64-bit fn
  bool is_const = false;
  std::uint64_t const_val = 0;
  bool known_nonzero = false;
  bool has_bounds = false;
  std::uint64_t min_unsigned = 0;
  std::uint64_t max_unsigned = 0;
  std::string base_reg;
  std::uint8_t base_width = 0;
  bool offset_nonzero = false;

  [[nodiscard]] bool matches_width(std::uint8_t w) const {
    return width == w || (width == 4 && w == 8 && zero_ext_8);
  }
};

void invalidate_fact_reg(std::unordered_map<std::string, ValueFact>& facts,
                         const std::string& fam) {
  facts.erase(fam);
  for (auto& [key, fact] : facts) {
    if (fact.base_reg == fam) {
      fact.base_reg.clear();
      fact.base_width = 0;
      fact.offset_nonzero = false;
    }
  }
}

void seed_guard_facts(const IrBlock& guard_block, const BranchTest& guard_test,
                      std::unordered_map<std::string, ValueFact>& facts) {
  // Track simple register-to-register aliases inside the guard block (e.g. `r8 = (u32)rcx` before
  // `test rcx, rcx`).
  std::unordered_map<std::string, std::pair<std::string, std::uint8_t>> aliases;
  for (std::size_t i = 0; i < guard_test.producer_index; ++i) {
    const IrStatement& s = guard_block.statements[i];
    if (s.op == IrOp::Call || s.op == IrOp::Unsupported) {
      aliases.clear();
      continue;
    }
    if (s.dest.kind != IrOperandKind::Register || s.dest.reg.empty()) {
      continue;
    }
    const std::string dst = internal::register_family(s.dest.reg);
    for (auto it = aliases.begin(); it != aliases.end();) {
      if (it->first == dst || it->second.first == dst) {
        it = aliases.erase(it);
      } else {
        ++it;
      }
    }
    if (s.op == IrOp::Assign && (s.width == 4 || s.width == 8) &&
        s.a.kind == IrOperandKind::Register && !s.a.reg.empty() && s.dest.width == s.width &&
        s.a.width == s.width) {
      const std::string src = internal::register_family(s.a.reg);
      if (src != dst) {
        aliases[dst] = {src, s.width};
      }
    }
  }

  const IrStatement& p = *guard_test.producer;
  const std::uint8_t w = p.width;
  if (w != 4 && w != 8) {
    return;
  }
  const std::uint64_t mask = width_mask_u64(w);
  const std::uint64_t smax = signed_max_u64(w);
  std::string reg;
  ValueFact fact;
  fact.width = w;
  bool have_fact = false;

  if (p.op == IrOp::Test && p.a.kind == IrOperandKind::Register &&
      p.b.kind == IrOperandKind::Register && same_operand_exact(p.a, p.b, false)) {
    reg = internal::register_family(p.a.reg);
    switch (guard_test.cond) {
      case IrCondition::NotEqual:
        fact.known_nonzero = true;
        fact.has_bounds = true;
        fact.min_unsigned = 1;
        fact.max_unsigned = mask;
        have_fact = true;
        break;
      case IrCondition::SignedGreater:
        fact.known_nonzero = true;
        fact.has_bounds = true;
        fact.min_unsigned = 1;
        fact.max_unsigned = smax;
        have_fact = true;
        break;
      case IrCondition::SignedGreaterEqual:
        fact.has_bounds = true;
        fact.min_unsigned = 0;
        fact.max_unsigned = smax;
        have_fact = true;
        break;
      default:
        break;
    }
  } else if (p.op == IrOp::Compare &&
             ((p.a.kind == IrOperandKind::Register && p.b.kind == IrOperandKind::Constant) ||
              (p.a.kind == IrOperandKind::Constant && p.b.kind == IrOperandKind::Register)) &&
             p.a.width == w && p.b.width == w) {
    const bool reg_lhs = p.a.kind == IrOperandKind::Register;
    IrCondition cond = guard_test.cond;
    if (!reg_lhs) {
      const auto flipped = flip_ir_condition(cond);
      if (!flipped) {
        return;
      }
      cond = *flipped;
    }
    reg = internal::register_family((reg_lhs ? p.a : p.b).reg);
    const std::uint64_t c = (reg_lhs ? p.b : p.a).constant & mask;
    switch (cond) {
      case IrCondition::NotEqual:
        if (c == 0) {
          fact.known_nonzero = true;
          fact.has_bounds = true;
          fact.min_unsigned = 1;
          fact.max_unsigned = mask;
          have_fact = true;
        }
        break;
      case IrCondition::SignedGreater:
        if (c < smax) {  // non-negative and won't overflow c + 1
          fact.known_nonzero = true;
          fact.has_bounds = true;
          fact.min_unsigned = c + 1;
          fact.max_unsigned = smax;
          have_fact = true;
        }
        break;
      case IrCondition::SignedGreaterEqual:
        if (c <= smax) {
          fact.known_nonzero = c >= 1;
          fact.has_bounds = true;
          fact.min_unsigned = c;
          fact.max_unsigned = smax;
          have_fact = true;
        }
        break;
      case IrCondition::UnsignedGreater:
        if (c < mask) {
          fact.known_nonzero = true;
          fact.has_bounds = true;
          fact.min_unsigned = c + 1;
          fact.max_unsigned = mask;
          have_fact = true;
        }
        break;
      case IrCondition::UnsignedGreaterEqual:
        fact.known_nonzero = c >= 1;
        fact.has_bounds = true;
        fact.min_unsigned = c;
        fact.max_unsigned = mask;
        have_fact = true;
        break;
      default:
        break;
    }
  }

  if (!have_fact || reg.empty()) {
    return;
  }
  facts[reg] = fact;
  for (const auto& [alias, target] : aliases) {
    if (target.first == reg && target.second == w) {
      facts[alias] = fact;
    }
  }
}

void apply_stmt_to_facts(std::unordered_map<std::string, ValueFact>& facts,
                         const IrStatement& statement, bool is_64bit) {
  if (statement.op == IrOp::Compare || statement.op == IrOp::Test ||
      statement.op == IrOp::FCompare || statement.op == IrOp::Nop || statement.op == IrOp::Store ||
      statement.op == IrOp::Branch) {
    return;
  }
  if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
    facts.clear();
    return;
  }
  if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
    return;
  }
  const std::string dst = internal::register_family(statement.dest.reg);
  std::optional<ValueFact> next;

  if (is_zeroing_self(statement)) {
    ValueFact fact;
    fact.width = statement.width;
    fact.zero_ext_8 = is_64bit && statement.width == 4;
    fact.is_const = true;
    fact.const_val = 0;
    fact.has_bounds = true;
    fact.min_unsigned = 0;
    fact.max_unsigned = 0;
    next = fact;
  } else if (statement.op == IrOp::Assign && (statement.width == 4 || statement.width == 8) &&
             statement.dest.width == statement.width && statement.a.width == statement.width) {
    if (statement.a.kind == IrOperandKind::Constant) {
      const std::uint64_t c = statement.a.constant & width_mask_u64(statement.width);
      ValueFact fact;
      fact.width = statement.width;
      fact.zero_ext_8 = is_64bit && statement.width == 4;
      fact.is_const = true;
      fact.const_val = c;
      fact.known_nonzero = c != 0;
      fact.has_bounds = true;
      fact.min_unsigned = c;
      fact.max_unsigned = c;
      next = fact;
    } else if (statement.a.kind == IrOperandKind::Register && !statement.a.reg.empty()) {
      const std::string src = internal::register_family(statement.a.reg);
      if (const auto found = facts.find(src);
          found != facts.end() && found->second.matches_width(statement.width)) {
        ValueFact fact = found->second;
        fact.width = statement.width;
        fact.zero_ext_8 = is_64bit && statement.width == 4;
        if (fact.base_reg == dst) {
          fact.base_reg.clear();
          fact.base_width = 0;
          fact.offset_nonzero = false;
        }
        next = fact;
      }
    }
  } else if (statement.op == IrOp::ZeroExtend && statement.width == 8 &&
             statement.dest.width == 8 && statement.a.kind == IrOperandKind::Register &&
             statement.a.width == 4 && !statement.a.reg.empty()) {
    const std::string src = internal::register_family(statement.a.reg);
    if (const auto found = facts.find(src); found != facts.end() && found->second.width == 4) {
      ValueFact fact = found->second;
      fact.width = 8;
      fact.zero_ext_8 = false;
      fact.base_reg.clear();
      fact.base_width = 0;
      fact.offset_nonzero = false;
      next = fact;
    }
  } else if (statement.op == IrOp::Shl && (statement.width == 4 || statement.width == 8) &&
             statement.dest.width == statement.width &&
             statement.a.kind == IrOperandKind::Register && statement.a.width == statement.width &&
             !statement.a.reg.empty() && statement.b.kind == IrOperandKind::Constant) {
    const std::uint64_t shift = statement.b.constant;
    const std::string src = internal::register_family(statement.a.reg);
    if (shift >= 1 && shift < static_cast<std::uint64_t>(statement.width) * 8U) {
      if (const auto found = facts.find(src); found != facts.end() &&
                                              found->second.matches_width(statement.width) &&
                                              found->second.has_bounds) {
        const std::uint64_t mask = width_mask_u64(statement.width);
        if (found->second.max_unsigned <= (mask >> shift)) {
          ValueFact fact;
          fact.width = statement.width;
          fact.zero_ext_8 = is_64bit && statement.width == 4;
          fact.has_bounds = true;
          fact.min_unsigned = found->second.min_unsigned << shift;
          fact.max_unsigned = found->second.max_unsigned << shift;
          fact.known_nonzero = fact.min_unsigned >= 1;
          next = fact;
        }
      }
    }
  } else if (statement.op == IrOp::Lea && statement.width == 8 && statement.dest.width == 8 &&
             statement.a.kind == IrOperandKind::Memory && !statement.a.reg.empty() &&
             !statement.a.index.empty() && statement.a.constant == 0 &&
             (statement.a.scale == 1 || statement.a.scale == 2 || statement.a.scale == 4 ||
              statement.a.scale == 8)) {
    const std::string base = internal::register_family(statement.a.reg);
    const std::string index = internal::register_family(statement.a.index);
    if (base != index && dst != base) {
      if (const auto found = facts.find(index);
          found != facts.end() && found->second.matches_width(8) && found->second.has_bounds &&
          found->second.min_unsigned >= 1 &&
          found->second.max_unsigned <= (~std::uint64_t{0} / statement.a.scale)) {
        ValueFact fact;
        fact.width = 8;
        fact.base_reg = base;
        fact.base_width = 8;
        fact.offset_nonzero = true;
        next = fact;
      }
    }
  } else if (statement.op == IrOp::Add && (statement.width == 4 || statement.width == 8) &&
             statement.dest.width == statement.width &&
             statement.a.kind == IrOperandKind::Register &&
             statement.b.kind == IrOperandKind::Register && statement.a.width == statement.width &&
             statement.b.width == statement.width && !statement.a.reg.empty() &&
             !statement.b.reg.empty()) {
    const std::string lhs = internal::register_family(statement.a.reg);
    const std::string rhs = internal::register_family(statement.b.reg);
    if (lhs != rhs) {
      const auto lf = facts.find(lhs);
      const auto rf = facts.find(rhs);
      if (lf != facts.end() && lf->second.matches_width(statement.width) &&
          lf->second.known_nonzero && dst != rhs) {
        ValueFact fact;
        fact.width = statement.width;
        fact.zero_ext_8 = is_64bit && statement.width == 4;
        fact.base_reg = rhs;
        fact.base_width = statement.width;
        fact.offset_nonzero = true;
        next = fact;
      } else if (rf != facts.end() && rf->second.matches_width(statement.width) &&
                 rf->second.known_nonzero && dst != lhs) {
        ValueFact fact;
        fact.width = statement.width;
        fact.zero_ext_8 = is_64bit && statement.width == 4;
        fact.base_reg = lhs;
        fact.base_width = statement.width;
        fact.offset_nonzero = true;
        next = fact;
      }
    }
  }

  invalidate_fact_reg(facts, dst);
  if (next) {
    facts[dst] = std::move(*next);
  }
}

bool facts_imply_latch(const std::unordered_map<std::string, ValueFact>& facts,
                       const BranchTest& latch_test) {
  const IrStatement& p = *latch_test.producer;
  const std::uint8_t w = p.width;
  if (p.op != IrOp::Compare || (w != 4 && w != 8) || p.a.width != w || p.b.width != w) {
    return false;
  }
  const std::uint64_t mask = width_mask_u64(w);
  const std::uint64_t smax = signed_max_u64(w);

  const auto check_order = [&](IrCondition cond, const IrOperand& lhs, const IrOperand& rhs) {
    if (cond == IrCondition::NotEqual && lhs.kind == IrOperandKind::Register &&
        rhs.kind == IrOperandKind::Register && !lhs.reg.empty() && !rhs.reg.empty()) {
      const std::string lf = internal::register_family(lhs.reg);
      const std::string rf = internal::register_family(rhs.reg);
      const auto lit = facts.find(lf);
      const auto rit = facts.find(rf);
      if (lit != facts.end() && lit->second.matches_width(w) && lit->second.offset_nonzero &&
          lit->second.base_reg == rf && lit->second.base_width == w) {
        return true;
      }
      if (rit != facts.end() && rit->second.matches_width(w) && rit->second.offset_nonzero &&
          rit->second.base_reg == lf && rit->second.base_width == w) {
        return true;
      }
      if (lit != facts.end() && rit != facts.end() && lit->second.matches_width(w) &&
          rit->second.matches_width(w)) {
        if (lit->second.is_const && lit->second.const_val == 0 && rit->second.known_nonzero) {
          return true;
        }
        if (rit->second.is_const && rit->second.const_val == 0 && lit->second.known_nonzero) {
          return true;
        }
        if (lit->second.is_const && rit->second.has_bounds &&
            (lit->second.const_val < rit->second.min_unsigned ||
             lit->second.const_val > rit->second.max_unsigned)) {
          return true;
        }
        if (rit->second.is_const && lit->second.has_bounds &&
            (rit->second.const_val < lit->second.min_unsigned ||
             rit->second.const_val > lit->second.max_unsigned)) {
          return true;
        }
      }
      return false;
    }
    if (cond == IrCondition::NotEqual && lhs.kind == IrOperandKind::Register &&
        rhs.kind == IrOperandKind::Constant && !lhs.reg.empty()) {
      const auto lit = facts.find(internal::register_family(lhs.reg));
      const std::uint64_t c = rhs.constant & mask;
      if (lit != facts.end() && lit->second.matches_width(w)) {
        if (c == 0 && lit->second.known_nonzero) {
          return true;
        }
        if (lit->second.has_bounds &&
            (c < lit->second.min_unsigned || c > lit->second.max_unsigned)) {
          return true;
        }
      }
      return false;
    }
    if ((cond == IrCondition::SignedLess || cond == IrCondition::SignedLessEqual) &&
        lhs.kind == IrOperandKind::Register && rhs.kind == IrOperandKind::Register &&
        !lhs.reg.empty() && !rhs.reg.empty()) {
      const auto lit = facts.find(internal::register_family(lhs.reg));
      const auto rit = facts.find(internal::register_family(rhs.reg));
      if (lit != facts.end() && rit != facts.end() && lit->second.matches_width(w) &&
          rit->second.matches_width(w) && lit->second.is_const && lit->second.const_val <= smax &&
          rit->second.has_bounds && rit->second.max_unsigned <= smax) {
        return cond == IrCondition::SignedLess ? lit->second.const_val < rit->second.min_unsigned
                                               : lit->second.const_val <= rit->second.min_unsigned;
      }
      return false;
    }
    if ((cond == IrCondition::UnsignedLess || cond == IrCondition::UnsignedLessEqual) &&
        lhs.kind == IrOperandKind::Register && rhs.kind == IrOperandKind::Register &&
        !lhs.reg.empty() && !rhs.reg.empty()) {
      const auto lit = facts.find(internal::register_family(lhs.reg));
      const auto rit = facts.find(internal::register_family(rhs.reg));
      if (lit != facts.end() && rit != facts.end() && lit->second.matches_width(w) &&
          rit->second.matches_width(w) && lit->second.is_const && rit->second.has_bounds) {
        return cond == IrCondition::UnsignedLess
                   ? lit->second.const_val < rit->second.min_unsigned
                   : lit->second.const_val <= rit->second.min_unsigned;
      }
      return false;
    }
    return false;
  };

  if (check_order(latch_test.cond, p.a, p.b)) {
    return true;
  }
  if (const auto flipped = flip_ir_condition(latch_test.cond);
      flipped && check_order(*flipped, p.b, p.a)) {
    return true;
  }
  return false;
}

/// True when the depth-first search from block 0 finds a retreating edge (one into a block on the
/// current path) whose target does not dominate its source. Such a graph is irreducible: no loop
/// structure can name the target as a header. A reducible graph has only back edges, whose targets
/// dominate their sources.
bool has_irreducible_retreat(const Graph& graph, const Dominators& dominators) {
  const std::size_t count = graph.successors.size();
  if (count == 0) {
    return false;
  }
  std::vector<std::uint8_t> state(count, 0);  // 0 unvisited, 1 on the path, 2 done
  std::vector<std::pair<BlockId, std::size_t>> path{{0, 0}};
  state[0] = 1;
  while (!path.empty()) {
    auto& [block, next] = path.back();
    if (next == graph.successors[block].size()) {
      state[block] = 2;
      path.pop_back();
      continue;
    }
    const BlockId successor = graph.successors[block][next++];
    if (successor >= count) {
      continue;
    }
    if (state[successor] == 1) {
      if (!dominators[block].test(successor)) {
        return true;
      }
    } else if (state[successor] == 0) {
      state[successor] = 1;
      path.emplace_back(successor, 0);
    }
  }
  return false;
}

/// A copy of the function in reverse postorder from the entry, for structuring when the original
/// layout fails (printing only; the IR is not changed). Reverse postorder puts a loop's header
/// before its body and a join after the branches into it, so the structurer's index ranges describe
/// the regions. Only the copy is reordered: a conditional branch falls through to the next block by
/// position, so when its fall-through block is no longer next, a block that only branches to it is
/// inserted right after the conditional branch. The entry block (block 0) is first. Blocks the
/// entry cannot reach are left out (the structurer rejects a function with them anyway).
// Node splitting (goal 8, step 2). An irreducible function has a retreating edge whose target
// does not dominate its source. Splitting that target into one copy per incoming edge removes the
// extra entry; the copies keep the source addresses. The splitter works on an explicit successor
// model (a fall-through is an edge like any other), repeats until no retreating edge is
// irreducible, and then lays the blocks out again with explicit branches. Two bounds keep the code
// size honest: a split may duplicate at most kSplitNodeBound statements, and a function at most
// kSplitFunctionBound in all. Past either bound the function stays labelled.
constexpr std::size_t kSplitNodeBound = 16;
constexpr std::size_t kSplitFunctionBound = 64;
constexpr std::size_t kSplitIterationBound = 64;

struct SplitNode {
  std::vector<IrStatement> body;
  IrStatement terminator;
  std::vector<BlockId>
      successors;  // Branch: one; CondBranch: taken, then fall-through; Return: none
  std::uint64_t address = 0;
  bool live = true;
};

std::string to_hex(std::uint64_t value) {
  char buffer[24];
  std::snprintf(buffer, sizeof buffer, "%llx", static_cast<unsigned long long>(value));
  return buffer;
}

std::optional<IrFunction> split_irreducible(const IrFunction& function, std::string& note) {
  const std::size_t count = function.blocks.size();
  std::vector<SplitNode> nodes;
  nodes.reserve(count);
  for (BlockId index = 0; index < count; ++index) {
    const IrBlock& block = function.blocks[index];
    if (block.statements.empty()) {
      note = "empty block";
      return std::nullopt;
    }
    SplitNode node;
    node.body.assign(block.statements.begin(), block.statements.end() - 1);
    node.terminator = block.statements.back();
    node.address = block.address;
    switch (node.terminator.op) {
      case IrOp::Return:
        break;
      case IrOp::Branch:
        node.successors.push_back(node.terminator.a.block);
        break;
      case IrOp::CondBranch:
        if (index + 1 >= count) {
          note = "a conditional branch falls off the function";
          return std::nullopt;
        }
        node.successors.push_back(node.terminator.b.block);
        node.successors.push_back(index + 1);
        break;
      default:
        note = "a terminator the splitter does not model";
        return std::nullopt;
    }
    for (const BlockId successor : node.successors) {
      if (successor >= count) {
        note = "a branch leaves the function";
        return std::nullopt;
      }
    }
    nodes.push_back(std::move(node));
  }

  std::size_t duplicated = 0;
  for (std::size_t iteration = 0; iteration < kSplitIterationBound; ++iteration) {
    // The graph of the live nodes, and its dominators.
    Graph graph;
    graph.successors.assign(nodes.size(), {});
    graph.predecessors.assign(nodes.size(), {});
    for (BlockId index = 0; index < nodes.size(); ++index) {
      if (!nodes[index].live) {
        continue;
      }
      for (const BlockId successor : nodes[index].successors) {
        graph.successors[index].push_back(successor);
        graph.predecessors[successor].push_back(index);
      }
    }
    const Dominators dominators = compute_dominators(graph);
    // The first retreating edge (by depth-first search from the entry) whose target does not
    // dominate its source names the node to split.
    std::optional<BlockId> target;
    {
      std::vector<std::uint8_t> state(nodes.size(), 0);  // 0 new, 1 on the path, 2 done
      std::vector<std::pair<BlockId, std::size_t>> path{{0, 0}};
      state[0] = 1;
      while (!path.empty() && !target) {
        const BlockId block = path.back().first;
        const std::size_t next = path.back().second;
        if (next == graph.successors[block].size()) {
          state[block] = 2;
          path.pop_back();
          continue;
        }
        path.back().second = next + 1;
        const BlockId successor = graph.successors[block][next];
        if (state[successor] == 1) {
          if (!dominators[block].test(successor)) {
            target = successor;
          }
        } else if (state[successor] == 0) {
          state[successor] = 1;
          path.emplace_back(successor, 0);
        }
      }
    }
    if (!target) {
      // Reducible: lay the live nodes out in reverse postorder, with explicit branches.
      std::vector<BlockId> postorder;
      {
        std::vector<std::uint8_t> seen(nodes.size(), 0);
        std::vector<std::pair<BlockId, std::size_t>> path{{0, 0}};
        seen[0] = 1;
        while (!path.empty()) {
          const BlockId block = path.back().first;
          const std::size_t next = path.back().second;
          if (next == graph.successors[block].size()) {
            postorder.push_back(block);
            path.pop_back();
            continue;
          }
          path.back().second = next + 1;
          const BlockId successor = graph.successors[block][next];
          if (seen[successor] == 0) {
            seen[successor] = 1;
            path.emplace_back(successor, 0);
          }
        }
      }
      std::vector<BlockId> order(postorder.rbegin(), postorder.rend());
      struct Entry {
        BlockId node;
        bool trampoline;
      };
      std::vector<Entry> entries;
      for (std::size_t k = 0; k < order.size(); ++k) {
        entries.push_back({order[k], false});
        const SplitNode& node = nodes[order[k]];
        if (node.terminator.op == IrOp::CondBranch) {
          const BlockId fall = node.successors[1];
          if (k + 1 >= order.size() || order[k + 1] != fall) {
            entries.push_back({fall, true});
          }
        }
      }
      std::vector<BlockId> position(nodes.size(), kNoBlock);
      for (std::size_t i = 0; i < entries.size(); ++i) {
        if (!entries[i].trampoline) {
          position[entries[i].node] = i;
        }
      }
      // Every field of the function except its blocks, which are rebuilt below. The blocks are not
      // copied first: a copy of every statement is the largest allocation of the split.
      IrFunction out;
      out.address = function.address;
      out.name = function.name;
      out.partial = function.partial;
      out.notes = function.notes;
      out.structured_notes = function.structured_notes;
      out.parameters = function.parameters;
      out.return_width = function.return_width;
      out.return_floating_point = function.return_floating_point;
      out.signature_inferred = function.signature_inferred;
      out.local_variables = function.local_variables;
      out.pointer_structs = function.pointer_structs;
      out.blocks.reserve(entries.size());
      for (const Entry& entry : entries) {
        IrBlock block;
        if (entry.trampoline) {
          IrStatement branch;
          branch.op = IrOp::Branch;
          branch.a = IrOperand::block_ref(static_cast<std::uint32_t>(position[entry.node]));
          branch.width = 8;
          block.address = 0;
          block.statements.push_back(branch);
        } else {
          const SplitNode& node = nodes[entry.node];
          block.address = node.address;
          block.statements = node.body;
          IrStatement terminator = node.terminator;
          if (terminator.op == IrOp::Branch) {
            terminator.a =
                IrOperand::block_ref(static_cast<std::uint32_t>(position[node.successors[0]]));
          } else if (terminator.op == IrOp::CondBranch) {
            terminator.b =
                IrOperand::block_ref(static_cast<std::uint32_t>(position[node.successors[0]]));
          }
          block.statements.push_back(terminator);
        }
        out.blocks.push_back(std::move(block));
      }
      return out;
    }

    // Split the target: one copy per incoming edge, each copy with the target's statements and
    // successors. The original loses its predecessors and leaves the function.
    const BlockId split = *target;
    std::size_t edges = 0;  // incoming edges: a branch with both arms to the target counts twice
    for (BlockId index = 0; index < nodes.size(); ++index) {
      if (!nodes[index].live) {
        continue;
      }
      for (const BlockId successor : nodes[index].successors) {
        edges += successor == split ? 1 : 0;
      }
    }
    const std::size_t cost = edges < 2 ? 0 : (edges - 1) * (nodes[split].body.size() + 1);
    if (edges < 2) {
      note = "an irreducible region at 0x" + to_hex(nodes[split].address) +
             " has a single entry edge: it cannot be split";
      return std::nullopt;
    }
    if (cost > kSplitNodeBound || duplicated + cost > kSplitFunctionBound) {
      note = "an irreducible region at 0x" + to_hex(nodes[split].address) +
             ": the node-splitting bound is reached";
      return std::nullopt;
    }
    const SplitNode original = nodes[split];
    std::vector<BlockId> holders;
    for (BlockId index = 0; index < nodes.size(); ++index) {
      if (nodes[index].live) {
        holders.push_back(index);
      }
    }
    for (const BlockId holder : holders) {
      if (holder == split) {
        continue;  // the original is removed below, and its own edges with it
      }
      for (std::size_t slot = 0; slot < nodes[holder].successors.size(); ++slot) {
        if (nodes[holder].successors[slot] != split) {
          continue;
        }
        // One copy per edge into the target. A self-edge of the target becomes a self-edge of
        // each copy, so no copy keeps an edge to the original.
        SplitNode copy = original;
        copy.live = true;
        const BlockId copy_id = nodes.size();
        for (BlockId& successor : copy.successors) {
          if (successor == split) {
            successor = copy_id;
          }
        }
        nodes.push_back(std::move(copy));
        nodes[holder].successors[slot] = copy_id;
      }
    }
    nodes[split].live = false;
    duplicated += cost;
  }
  note = "the node-splitting iteration bound is reached";
  return std::nullopt;
}

// The split of an irreducible function, or nullopt (with the reason in `note`) when the function is
// reducible or the split is over its bounds.
std::optional<IrFunction> split_if_irreducible(const IrFunction& function, std::string& note) {
  const Graph graph = build_graph(function);
  if (!graph.valid) {
    note = "invalid graph";
    return std::nullopt;
  }
  const Dominators dominators = compute_dominators(graph);
  if (!has_irreducible_retreat(graph, dominators)) {
    note = "reducible";
    return std::nullopt;
  }
  return split_irreducible(function, note);
}

std::optional<IrFunction> reverse_postorder_copy(const IrFunction& function) {
  const std::size_t count = function.blocks.size();
  if (count == 0) {
    return std::nullopt;
  }
  const Graph graph = build_graph(function);
  if (!graph.valid) {
    return std::nullopt;
  }
  // Entry: block 0. A trampoline at block 0 is laid out like any other block; measured on the
  // 1,986-function list, skipping it changed no output (AUDIT, goal 8).
  const BlockId entry = 0;
  // Depth-first postorder from the entry; the reverse of it is the layout.
  std::vector<std::uint8_t> seen(count, 0);
  std::vector<BlockId> postorder;
  std::vector<std::pair<BlockId, std::size_t>> path{{entry, 0}};
  seen[entry] = 1;
  while (!path.empty()) {
    auto& [block, next] = path.back();
    if (next == graph.successors[block].size()) {
      postorder.push_back(block);
      path.pop_back();
      continue;
    }
    const BlockId successor = graph.successors[block][next++];
    if (successor < count && seen[successor] == 0) {
      seen[successor] = 1;
      path.emplace_back(successor, 0);
    }
  }
  for (BlockId block = 0; block < count; ++block) {
    if (seen[block] == 0 && block != 0) {
      return std::nullopt;  // unreachable: do not guess a layout
    }
  }
  std::vector<BlockId> order(postorder.rbegin(), postorder.rend());
  // Lay out: each block, then (for a conditional branch whose fall-through is not next) a block
  // that branches to that fall-through.
  struct Slot {
    BlockId original;  // the block copied, or the fall-through it branches to when trampoline
    bool trampoline;
  };
  std::vector<Slot> slots;
  for (std::size_t k = 0; k < order.size(); ++k) {
    const BlockId block = order[k];
    slots.push_back({block, false});
    const IrStatement& terminator = function.blocks[block].statements.back();
    if (terminator.op == IrOp::CondBranch) {
      const BlockId fallthrough = block + 1;
      const BlockId next_block = k + 1 < order.size() ? order[k + 1] : kNoBlock;
      if (fallthrough >= count) {
        return std::nullopt;
      }
      if (next_block != fallthrough) {
        slots.push_back({fallthrough, true});
      }
    }
  }
  std::vector<std::uint32_t> position(count, 0);
  std::vector<bool> placed(count, false);
  for (std::size_t i = 0; i < slots.size(); ++i) {
    if (!slots[i].trampoline) {
      position[slots[i].original] = static_cast<std::uint32_t>(i);
      placed[slots[i].original] = true;
    }
  }
  IrFunction out = function;
  out.blocks.clear();
  for (std::size_t i = 0; i < slots.size(); ++i) {
    IrBlock block;
    if (slots[i].trampoline) {
      block.address = function.blocks[slots[i].original].address;
      IrStatement branch;
      branch.op = IrOp::Branch;
      branch.width = function.blocks[slots[i].original].statements.empty()
                         ? 8
                         : function.blocks[slots[i].original].statements.back().width;
      branch.a = IrOperand::block_ref(static_cast<std::uint32_t>(i));  // patched below
      block.statements.push_back(branch);
    } else {
      block = function.blocks[slots[i].original];
    }
    out.blocks.push_back(std::move(block));
  }
  // Now point every reference at its new position. A trampoline's target is its fall-through block.
  for (std::size_t i = 0; i < slots.size(); ++i) {
    IrBlock& block = out.blocks[i];
    if (slots[i].trampoline) {
      block.statements.back().a.block = position[slots[i].original];
      continue;
    }
    for (IrStatement& statement : block.statements) {
      for (IrOperand* operand : {&statement.a, &statement.b, &statement.c}) {
        if (operand->kind == IrOperandKind::Block) {
          if (!placed[operand->block]) {
            return std::nullopt;
          }
          operand->block = position[operand->block];
        }
      }
      for (IrSwitchCase& sc : statement.switch_cases) {
        if (!placed[sc.target_block]) {
          return std::nullopt;
        }
        sc.target_block = position[sc.target_block];
      }
    }
    // A conditional branch's fall-through is the block after it: the trampoline placed there, or
    // the block itself when it is next.
  }
  return out;
}

LineTag case_tag(std::uint64_t value) {
  LineTag tag = make_tag(LineKind::Case);
  tag.value = value;
  return tag;
}

/// The tag of `if (C) <jump>;`: `block` is the tested block, `follow` the block the jump names.
LineTag ifjump_tag(BlockId test, LineKind jump, BlockId target) {
  LineTag tag = make_tag(LineKind::IfJump, test, target);
  tag.jump = jump;
  return tag;
}

/// Counts one level of recursion for its lifetime.
struct NestScope {
  explicit NestScope(int& depth) : depth_(depth) { ++depth_; }
  ~NestScope() { --depth_; }
  NestScope(const NestScope&) = delete;
  NestScope& operator=(const NestScope&) = delete;

 private:
  int& depth_;
};

struct Structurer {
  Structurer(const IrFunction& function,
             const std::map<std::uint64_t, std::string>* string_literals)
      : function_(function), string_literals_(string_literals) {}

  std::optional<std::string> run() {
    const std::size_t count = function_.blocks.size();
    if (count == 0) {
      {
        note("empty function");
        return std::nullopt;
      }
    }
    graph_ = build_graph(function_);
    if (!graph_.valid) {
      {
        note("invalid graph");
        return std::nullopt;
      }
    }
    dominators_ = compute_dominators(graph_);
    if (has_irreducible_retreat(graph_, dominators_)) {
      note("irreducible control flow");
      return std::nullopt;
    }
    if (has_unreachable_block(graph_)) {
      note("unreachable block");
      return std::nullopt;  // unreachable block: do not guess a layout
    }
    immediate_post_dominator_ = immediate_post_dominators_of(graph_);
    if (!find_loops()) {
      return std::nullopt;
    }
    plan_for_loops();
    if (!region_closed(0, count)) {
      {
        note("top-level region not closed");
        return std::nullopt;
      }
    }
    emit_range(0, count);
    if (!ok_) {
      {
        note("emission rejected");
        return std::nullopt;
      }
    }
    return out_;
  }

  [[nodiscard]] const std::vector<StructuredLine>& lines() const noexcept { return lines_; }
  [[nodiscard]] const std::string& reason() const noexcept { return reason_; }

  // ---- Fallback structuring (goal 8, step 1) -----------------------------------------------
  // Used only when the layout-based structurer and its reverse-postorder copy both reject a
  // function. An if joins at the branch block's immediate post-dominator, and its arms are the
  // blocks the branch dominates that reach the join without passing it. A loop is the natural
  // loop of its back edges; its follow block is the exit that post-dominates most of the body,
  // ties going to the earlier block in reverse postorder. Other exits print as break (to the
  // follow) or as the return block they reach. Blocks are emitted in control-flow order from each
  // region's entry, which is the reverse postorder of an acyclic region. Every block must be
  // emitted exactly once, or the attempt is rejected, so no statement is dropped.

  struct FbLoop {
    BlockId header = kNoBlock;
    std::vector<bool> body;
    bool has_follow = false;
    BlockId follow = kNoBlock;
    /// The statements of the body blocks (with their terminators): the cost of a copy.
    std::size_t statements = 0;
  };

  /// Structures the function with the fallback emitter. `allow_loop_copy` lets a loop entered a
  /// second time be printed again (bounded): the split of an irreducible function can leave a loop
  /// header with two entries, and the fallback is the only emitter that can repair it.
  std::optional<std::string> run_fallback(bool allow_loop_copy = false) {
    const std::size_t count = function_.blocks.size();
    allow_loop_copy_ = allow_loop_copy;
    if (count == 0) {
      note("empty function");
      return std::nullopt;
    }
    graph_ = build_graph(function_);
    if (!graph_.valid) {
      note("invalid graph");
      return std::nullopt;
    }
    dominators_ = compute_dominators(graph_);
    if (has_irreducible_retreat(graph_, dominators_)) {
      note("irreducible control flow");
      return std::nullopt;
    }
    if (has_unreachable_block(graph_)) {
      note("unreachable block");
      return std::nullopt;
    }
    immediate_post_dominator_ = immediate_post_dominators_of(graph_);
    fb_find_loops();
    fb_emitted_.assign(count, false);
    fb_failed_ = false;
    fb_duplicated_ = 0;
    fb_loop_copied_ = 0;
    fb_copying_.clear();
    fb_region(0, count, 0);
    if (fb_failed_) {
      return std::nullopt;
    }
    for (BlockId block = 0; block < count; ++block) {
      if (!fb_emitted_[block]) {
        note("a block is not reached by the fallback structurer");
        return std::nullopt;
      }
    }
    return out_;
  }

 private:
  enum class FbEdge : std::uint8_t { Continue, End, Reject };

  std::vector<bool> fb_emitted_;
  bool fb_failed_ = false;
  // Return blocks are copied rather than rejected when reached twice: at most this many statements
  // per copied block, and this many duplicated statements per function.
  static constexpr std::size_t kReturnCopyMaxStatements = 8;
  static constexpr std::size_t kReturnCopyBudget = 64;
  std::size_t fb_duplicated_ = 0;
  // A loop entered a second time (a loop header with two entries, which the split of an
  // irreducible function can leave) is printed again when its body is small. Bounded like the
  // return copies: at most this many statements per copied loop, and this many per function.
  static constexpr std::size_t kLoopCopyMaxStatements = 16;
  static constexpr std::size_t kLoopCopyBudget = 64;
  std::size_t fb_loop_copied_ = 0;
  /// The loops whose bodies are being printed again (a copy): their blocks may be emitted twice.
  std::vector<const FbLoop*> fb_copying_;
  /// Whether a loop entered a second time may be copied (only in the fallback on a split).
  bool allow_loop_copy_ = false;

  [[nodiscard]] bool fb_is_return_block(BlockId block) const {
    return block < function_.blocks.size() && graph_.successors[block].empty() &&
           !function_.blocks[block].statements.empty() &&
           function_.blocks[block].statements.back().op == IrOp::Return;
  }
  std::vector<FbLoop> fb_loops_;
  std::vector<const FbLoop*> fb_active_;

  void fb_fail(const char* why) {
    fb_failed_ = true;
    note(why);
  }

  [[nodiscard]] std::vector<BlockId> fb_reverse_postorder() const {
    const std::size_t count = function_.blocks.size();
    std::vector<BlockId> postorder;
    std::vector<bool> seen(count, false);
    std::vector<std::pair<BlockId, std::size_t>> path{{0, 0}};
    seen[0] = true;
    while (!path.empty()) {
      const BlockId block = path.back().first;
      const std::size_t next = path.back().second;
      if (next == graph_.successors[block].size()) {
        postorder.push_back(block);
        path.pop_back();
        continue;
      }
      path.back().second = next + 1;
      const BlockId successor = graph_.successors[block][next];
      if (!seen[successor]) {
        seen[successor] = true;
        path.emplace_back(successor, 0);
      }
    }
    std::reverse(postorder.begin(), postorder.end());
    return postorder;
  }

  // Whether every path from `start` inside the loop reaches `follow`, or leaves the loop only by a
  // return block (a block with no successors).
  /// For each block of a loop body: the non-return exit (a block outside the body that has
  /// successors) that its paths inside the body reach, kNoBlock when they reach none, and
  /// kNoBlock - 1 when they reach several. Labels only grow (none, one, several), so the backward
  /// propagation changes each block at most twice: linear in the loop.
  void fb_find_loops() {
    const std::size_t count = function_.blocks.size();
    std::vector<std::vector<BlockId>> latches(count);
    for (BlockId from = 0; from < count; ++from) {
      for (const BlockId to : graph_.successors[from]) {
        if (dominators_[from].test(to)) {
          latches[to].push_back(from);
        }
      }
    }
    std::vector<std::size_t> rank(count, count);
    const std::vector<BlockId> order = fb_reverse_postorder();
    for (std::size_t index = 0; index < order.size(); ++index) {
      rank[order[index]] = index;
    }
    fb_loops_.clear();
    for (BlockId header = 0; header < count; ++header) {
      if (latches[header].empty()) {
        continue;
      }
      FbLoop loop;
      loop.header = header;
      loop.body.assign(count, false);
      loop.body[header] = true;
      std::vector<BlockId> stack;
      for (const BlockId latch : latches[header]) {
        if (!loop.body[latch]) {
          loop.body[latch] = true;
          stack.push_back(latch);
        }
      }
      while (!stack.empty()) {
        const BlockId block = stack.back();
        stack.pop_back();
        for (const BlockId predecessor : graph_.predecessors[block]) {
          if (!loop.body[predecessor]) {
            loop.body[predecessor] = true;
            stack.push_back(predecessor);
          }
        }
      }
      // The follow: the exit most of the body reaches (ties: the earlier one in reverse postorder).
      for (BlockId block = 0; block < count; ++block) {
        if (loop.body[block]) {
          loop.statements += function_.blocks[block].statements.size();
        }
      }
      if (const BlockId follow = choose_loop_follow(graph_, loop.body, rank); follow != kNoBlock) {
        loop.has_follow = true;
        loop.follow = follow;
      }
      fb_loops_.push_back(std::move(loop));
    }
  }

  [[nodiscard]] FbLoop* fb_loop_headed_by(BlockId block) {
    for (FbLoop& loop : fb_loops_) {
      if (loop.header == block) {
        return &loop;
      }
    }
    return nullptr;
  }

  [[nodiscard]] bool fb_active(BlockId block) const {
    for (const FbLoop* loop : fb_active_) {
      if (loop->header == block) {
        return true;
      }
    }
    return false;
  }

  /// Whether `block` belongs to a loop body that is being printed again (a copy).
  [[nodiscard]] bool fb_in_copied_body(BlockId block) const {
    for (const FbLoop* loop : fb_copying_) {
      if (block < loop->body.size() && loop->body[block]) {
        return true;
      }
    }
    return false;
  }

  /// Whether a second entry to `loop` may print a copy of it: small enough for the bounds, and it
  /// leaves to a return block, so the follow printed after the copy is the code a break reaches.
  [[nodiscard]] bool fb_can_copy_loop(const FbLoop& loop) const {
    if (!allow_loop_copy_ || !loop.has_follow || !fb_is_return_block(loop.follow)) {
      return false;
    }
    return loop.statements <= kLoopCopyMaxStatements &&
           fb_loop_copied_ + loop.statements <= kLoopCopyBudget;
  }

  void fb_emit_loop_copy(FbLoop& loop) {
    fb_loop_copied_ += loop.statements;
    fb_copying_.push_back(&loop);
    fb_emit_loop(loop);
    fb_copying_.pop_back();
  }

  // Where control goes after a block. Prints continue or break when the target is the header or
  // the follow of the innermost loop; the other exits of a loop are only a return block.
  FbEdge fb_edge(BlockId target, BlockId stop, BlockId root) {
    const std::size_t count = function_.blocks.size();
    if (target == stop) {
      return FbEdge::End;
    }
    if (target >= count) {
      return FbEdge::Reject;
    }
    if (!fb_active_.empty()) {
      const FbLoop& inner = *fb_active_.back();
      if (target == inner.header) {
        line("continue;", 0, make_tag(LineKind::Continue, inner.header));
        return FbEdge::End;
      }
      if (inner.has_follow && target == inner.follow) {
        line("break;", 0, make_tag(LineKind::Break, inner.follow));
        return FbEdge::End;
      }
      for (std::size_t outer = 0; outer + 1 < fb_active_.size(); ++outer) {
        const FbLoop& loop = *fb_active_[outer];
        if (target == loop.header || (loop.has_follow && target == loop.follow)) {
          return FbEdge::Reject;  // a jump out of two loops is not structured here
        }
      }
      if (!inner.body[target] && !fb_is_return_block(target)) {
        return FbEdge::Reject;  // the loop leaves to a block that is not its follow and not a
                                // return
      }
    }
    // A return block has no successors, so it cannot escape the region, and it may be printed
    // again as a copy (see fb_region).
    if (fb_is_return_block(target)) {
      return FbEdge::Continue;
    }
    if (fb_emitted_[target] || !dominators_[target].test(root)) {
      if (fb_emitted_[target] && dominators_[target].test(root)) {
        if (fb_in_copied_body(target)) {
          return FbEdge::Continue;  // part of the loop being copied: it is printed again
        }
        if (FbLoop* loop = fb_loop_headed_by(target);
            loop != nullptr && !fb_active(target) && fb_can_copy_loop(*loop)) {
          return FbEdge::Continue;  // a second entry to a small loop: it is printed again
        }
      }
      return FbEdge::Reject;
    }
    return FbEdge::Continue;
  }

  void fb_emit_loop(FbLoop& loop) {
    line("while (1) {", 0,
         make_tag(LineKind::WhileOpen, loop.header, loop.has_follow ? loop.follow : kNoBlock));
    ++indent_;
    fb_active_.push_back(&loop);
    fb_region(loop.header, kNoBlock, loop.header);
    fb_active_.pop_back();
    --indent_;
    line("}", 0, make_tag(LineKind::Close));
  }

  // Emits the blocks from `start` until `stop`, in control-flow order. `root` is the block the
  // region is dominated by: every block it emits must be dominated by it.
  void fb_region(BlockId start, BlockId stop, BlockId root) {
    // Nesting is bounded: recursion and indentation both grow with it, so a deeper candidate is
    // rejected and the next stage (or the labelled form) prints the function.
    NestScope scope(nest_);
    if (nest_ > static_cast<int>(kMaxStructureNesting)) {
      fb_fail("nesting deeper than 128 levels");
      return;
    }
    const std::size_t count = function_.blocks.size();
    BlockId block = start;
    for (;;) {
      if (fb_failed_ || block == stop) {
        return;
      }
      if (block >= count) {
        fb_fail("a branch leaves the function");
        return;
      }
      if (fb_emitted_[block] && !fb_in_copied_body(block)) {
        if (FbLoop* loop = fb_loop_headed_by(block);
            loop != nullptr && !fb_active(block) && fb_can_copy_loop(*loop)) {
          // A loop entered a second time (two entries to its header): print a copy of it, then
          // continue at its follow, which the code after the copy prints (a return block copy).
          fb_emit_loop_copy(*loop);
          if (fb_failed_ || !loop->has_follow) {
            return;
          }
          const FbEdge after = fb_edge(loop->follow, stop, root);
          if (after == FbEdge::Reject) {
            fb_fail("a loop leaves to a block that is not its follow");
            return;
          }
          if (after == FbEdge::End) {
            return;
          }
          block = loop->follow;
          continue;
        }
        // A return block reached again is printed as a copy, within the duplication bound.
        if (!fb_is_return_block(block)) {
          fb_fail("a block is reached twice");
          return;
        }
        const std::size_t size = function_.blocks[block].statements.size();
        if (size > kReturnCopyMaxStatements || fb_duplicated_ + size > kReturnCopyBudget) {
          fb_fail("the return duplication bound is reached");
          return;
        }
        fb_duplicated_ += size;
        emit_statements(block, true);
        return;
      }
      if (FbLoop* loop = fb_loop_headed_by(block); loop != nullptr && !fb_active(block)) {
        fb_emit_loop(*loop);
        if (fb_failed_ || !loop->has_follow) {
          return;
        }
        const FbEdge after = fb_edge(loop->follow, stop, root);
        if (after == FbEdge::Reject) {
          fb_fail("a loop leaves to a block that is not its follow");
          return;
        }
        if (after == FbEdge::End) {
          return;
        }
        block = loop->follow;
        continue;
      }
      fb_emitted_[block] = true;
      const IrStatement& terminator = function_.blocks[block].statements.back();
      if (terminator.op == IrOp::Return) {
        emit_statements(block, true);
        return;
      }
      if (terminator.op == IrOp::Branch) {
        emit_statements(block, false);
        const BlockId target = terminator.a.block;
        const FbEdge next = fb_edge(target, stop, root);
        if (next == FbEdge::Reject) {
          fb_fail("a branch leaves its region");
          return;
        }
        if (next == FbEdge::End) {
          return;
        }
        block = target;
        continue;
      }
      if (terminator.op == IrOp::CondBranch) {
        emit_statements(block, false, /*fold_flags=*/true);
        const BlockId taken = terminator.b.block;
        const BlockId fallthrough = block + 1;
        const BlockId join = immediate_post_dominator_[block];
        if (join == kNoBlock || taken >= count || fallthrough >= count) {
          fb_fail("an if without a join");
          return;
        }
        // An arm that is the innermost loop's header or follow is an edge, printed as continue or
        // break; any other arm is a region up to the join.
        const auto emit_arm = [&](BlockId target, BlockId arm_stop) {
          if (!fb_active_.empty() &&
              (target == fb_active_.back()->header ||
               (fb_active_.back()->has_follow && target == fb_active_.back()->follow))) {
            if (target != arm_stop) {
              fb_edge(target, kNoBlock, block);
            }
            return;
          }
          fb_region(target, arm_stop, block);
        };
        // The flat form only when the fall-through is an ordinary next block of this region: not
        // the stop, not a block already printed (a return block printed again is a copy, which the
        // nested form makes), and not the innermost loop's header or follow (edges: continue,
        // break).
        const bool fallthrough_is_edge =
            fallthrough == stop || fb_emitted_[fallthrough] ||
            (!fb_active_.empty() &&
             (fallthrough == fb_active_.back()->header ||
              (fb_active_.back()->has_follow && fallthrough == fb_active_.back()->follow)));
        const auto branch_addr = branch_address_of(block);
        const auto cond_addrs = condition_addresses_of(block);
        if (join == count && taken != join && fallthrough != join && !fallthrough_is_edge) {
          // Both arms leave by return (or an edge): the taken arm is an `if` of its own and the
          // fall-through arm continues at this nesting level, so a chain of such tests stays flat.
          // Tagged as an `if` without an else: the taken arm never falls out, and the code after
          // the `}` is the fall-through.
          line("if (" + condition_of(block, false) + ") {", branch_addr.value_or(0),
               make_tag(LineKind::IfOpen, block), {}, branch_addr.has_value(), cond_addrs);
          ++indent_;
          emit_arm(taken, join);
          --indent_;
          line("}", 0, make_tag(LineKind::Close));
          if (fb_failed_) {
            return;
          }
          block = fallthrough;
          continue;
        }
        if (taken == join) {
          line("if (" + condition_of(block, true) + ") {", branch_addr.value_or(0),
               make_tag(LineKind::IfOpen, block, kNoBlock, true), {}, branch_addr.has_value(),
               cond_addrs);
          ++indent_;
          emit_arm(fallthrough, join);
          --indent_;
          line("}", 0, make_tag(LineKind::Close));
        } else if (fallthrough == join) {
          line("if (" + condition_of(block, false) + ") {", branch_addr.value_or(0),
               make_tag(LineKind::IfOpen, block), {}, branch_addr.has_value(), cond_addrs);
          ++indent_;
          emit_arm(taken, join);
          --indent_;
          line("}", 0, make_tag(LineKind::Close));
        } else {
          line("if (" + condition_of(block, false) + ") {", branch_addr.value_or(0),
               make_tag(LineKind::IfOpen, block), {}, branch_addr.has_value(), cond_addrs);
          ++indent_;
          emit_arm(taken, join);
          --indent_;
          line("} else {", 0, make_tag(LineKind::Else));
          ++indent_;
          emit_arm(fallthrough, join);
          --indent_;
          line("}", 0, make_tag(LineKind::Close));
        }
        if (fb_failed_ || join == count) {
          return;  // both arms leave by return
        }
        const FbEdge next = fb_edge(join, stop, root);
        if (next == FbEdge::Reject) {
          fb_fail("an if joins outside its region");
          return;
        }
        if (next == FbEdge::End) {
          return;
        }
        block = join;
        continue;
      }
      fb_fail("a terminator the fallback does not structure");
      return;
    }
  }

 private:
  [[nodiscard]] std::optional<std::uint64_t> branch_address_of(BlockId block) const {
    if (block >= function_.blocks.size() || function_.blocks[block].statements.empty()) {
      return std::nullopt;
    }
    const IrStatement& term = function_.blocks[block].statements.back();
    if (term.source_address != 0 || function_.blocks[block].address == 0) {
      return term.source_address;
    }
    return std::nullopt;
  }

  /// Address(es) of folded flag-producing comparison statements rendered inside `block`'s
  /// branch condition (so notes like `post_call_read` / `sign_only_result_used` attach inline).
  [[nodiscard]] std::vector<std::uint64_t> condition_addresses_of(BlockId block) const {
    std::vector<std::uint64_t> out;
    if (block >= function_.blocks.size() || function_.blocks[block].statements.size() < 2) {
      return out;
    }
    const IrBlock& ir_block = function_.blocks[block];
    const IrStatement* producer = flags_producer(ir_block, ir_block.statements.size() - 1);
    if (producer != nullptr && (producer->source_address != 0 || ir_block.address == 0)) {
      out.push_back(producer->source_address);
    }
    return out;
  }

  void line(const std::string& text, std::uint64_t source_address = 0, LineTag tag = {},
            std::vector<std::uint64_t> folded_addresses = {},
            std::optional<bool> explicit_has_address = std::nullopt,
            std::vector<std::uint64_t> condition_addresses = {}) {
    const bool has_addr = explicit_has_address.value_or(source_address != 0);
    if (text.empty()) {  // a marker: zero width, printed nowhere
      lines_.push_back(StructuredLine{std::string(), source_address, tag,
                                      std::move(folded_addresses), has_addr,
                                      std::move(condition_addresses)});
      return;
    }
    std::string indented(static_cast<std::size_t>(indent_) * 2, ' ');
    indented += text;
    out_ += indented;
    out_ += '\n';
    lines_.push_back(StructuredLine{std::move(indented), source_address, tag,
                                    std::move(folded_addresses), has_addr,
                                    std::move(condition_addresses)});
  }

  static std::uint64_t statement_key(BlockId block, std::size_t index) {
    return (static_cast<std::uint64_t>(block) << 32U) | static_cast<std::uint64_t>(index);
  }

  void emit_statements(BlockId block, bool include_terminator, bool fold_flags = false) {
    const IrBlock& body = function_.blocks[block];
    const std::size_t limit = include_terminator || body.statements.empty()
                                  ? body.statements.size()
                                  : body.statements.size() - 1;
    // With fold_flags, the compare that sets the block's branch flags is not printed: the branch
    // condition already says it.
    // The flag setter is the statement right before the branch (an integer or a scalar float
    // compare).
    const IrStatement* folded = nullptr;
    if (fold_flags && body.statements.size() >= 2) {
      const IrStatement& setter = body.statements[body.statements.size() - 2];
      if (setter.op == IrOp::Compare || setter.op == IrOp::Test || setter.op == IrOp::FCompare ||
          ((setter.op == IrOp::CondCompare || setter.op == IrOp::CondCompareAdd) &&
           setter.condition == IrCondition::None)) {
        folded = &setter;
      }
    }
    line("", 0, make_tag(LineKind::Marker, block));
    for (std::size_t index = 0; index < limit; ++index) {
      if (in_header_.count(statement_key(block, index)) != 0) {
        continue;  // printed in the header of the `for` loop it steps
      }
      if (folded != nullptr && &body.statements[index] == folded) {
        continue;
      }
      const IrStatement* previous = flags_producer(body, index);
      const std::string text = render_statement(function_, body.statements[index], previous,
                                                string_literals_, &body, index);
      if (body.statements[index].op == IrOp::Return && body.statements[index].unreachable) {
        // After a call that does not return (G24-T3): no text, but the block's end is tagged.
        line("", body.statements[index].source_address, make_tag(LineKind::Return, block), {},
             body.statements[index].source_address != 0 || body.address == 0);
        line_of_[statement_key(block, index)] = lines_.size() - 1;
      } else if (!text.empty()) {
        const LineKind kind =
            body.statements[index].op == IrOp::Return ? LineKind::Return : LineKind::Plain;
        line(text, body.statements[index].source_address, make_tag(kind, block), {},
             body.statements[index].source_address != 0 || body.address == 0);
        line_of_[statement_key(block, index)] = lines_.size() - 1;
      }
    }
  }

  /// Finds the while loops that can print as `for`: the header's only predecessors are the
  /// block before it and the latch (the loop's last block, which branches back to the
  /// header), the block before the header ends by entering the header and last assigns the
  /// counter, and the latch's last statement before its branch steps the same counter by a
  /// constant. Then no path skips the step and no path runs the init twice, so the step
  /// may be printed in the header. Nothing is changed here; emit_counted_loop does that.
  void plan_for_loops() {
    for (const auto& [header, loop] : loops_) {
      if (loop.is_do_while || header == 0 || loop.exit < header + 2) {
        continue;
      }
      const BlockId latch = loop.exit - 1;
      const IrBlock& preheader = function_.blocks[header - 1];
      const IrBlock& latch_block = function_.blocks[latch];
      const IrBlock& header_block = function_.blocks[header];
      if (preheader.statements.size() < 2 || latch_block.statements.size() < 2 ||
          header_block.statements.empty()) {
        continue;
      }
      const auto& entries = graph_.predecessors[header];
      if (entries.size() != 2 ||
          std::find(entries.begin(), entries.end(), header - 1) == entries.end() ||
          std::find(entries.begin(), entries.end(), latch) == entries.end()) {
        continue;
      }
      const IrStatement& enter = preheader.statements.back();
      const IrStatement& back = latch_block.statements.back();
      if (enter.op != IrOp::Branch || enter.a.block != header || back.op != IrOp::Branch ||
          back.a.block != header) {
        continue;
      }
      const std::size_t init_index = preheader.statements.size() - 2;
      const std::size_t step_last = latch_block.statements.size() - 2;
      const IrStatement& init = preheader.statements[init_index];
      if (!((init.op == IrOp::Assign && init.dest.kind == IrOperandKind::Register) ||
            (init.op == IrOp::Store && init.a.kind == IrOperandKind::Memory))) {
        continue;
      }
      const auto step_first = counter_step_first(latch_block, step_last, init);
      if (!step_first) {
        continue;
      }
      // The header's test must read flags set in the header, so the step's flags do not
      // reach it.
      if (flags_producer(header_block, header_block.statements.size() - 1) == nullptr) {
        continue;
      }
      for_plans_.emplace(header, ForPlan{false, true, false, header - 1, init_index, latch,
                                         *step_first, step_last, kNoBlock, kNoBlock, false, false});
    }
    plan_guarded_for_loops();
  }

  /// Finds the guarded `do-while` loops that can print as `for (init; cond; step)` (G04-T3).
  /// Mode 1 (`guard_folded = true`): the entry guard's false edge goes straight to `loop.exit` and
  /// its condition is identical to the latch's loop-back condition (with at most a branch-only
  /// preheader between them), so the `if (guard)` itself folds into the `for` header.
  /// Mode 2 (`guard_folded = false`): the entry guard stays outside (preserving early returns and
  /// preheader setup), and `ValueFact` proves the latch condition holds on the first iteration.
  void plan_guarded_for_loops() {
    const bool is_64bit = is_64bit_gpr_function(function_);
    for (const auto& [header, loop] : loops_) {
      if (!loop.is_do_while || for_plans_.count(header) != 0 || loop.exit <= header ||
          loop.exit > function_.blocks.size()) {
        continue;
      }
      const BlockId latch = loop.exit - 1;
      if (!has_no_continue_edge(loop)) {
        continue;
      }
      const IrBlock& latch_block = function_.blocks[latch];
      const auto latch_test = extract_branch_test(latch_block, loop.negate_condition);
      if (!latch_test) {
        continue;
      }
      const auto step_idx = find_guarded_step(latch_block, latch_test->producer_index, *latch_test);
      if (!step_idx) {
        continue;
      }
      const IrStatement& step = latch_block.statements[*step_idx];
      const std::string counter_family = internal::register_family(step.dest.reg);
      if (!has_no_body_write_to_counter(loop, latch, *step_idx, counter_family)) {
        continue;
      }

      // The unique external predecessor of `header` is either the guard itself (`P == kNoBlock`)
      // or a single-entry preheader `P` whose only predecessor is the guard `G`.
      BlockId entry_pred = kNoBlock;
      for (const BlockId pred : graph_.predecessors[header]) {
        if (pred != latch) {
          entry_pred = pred;
          break;
        }
      }
      if (entry_pred == kNoBlock || entry_pred >= function_.blocks.size()) {
        continue;
      }
      const IrBlock& entry_block = function_.blocks[entry_pred];
      BlockId guard = kNoBlock;
      BlockId preheader = kNoBlock;
      bool guard_negated = false;
      const auto match_guard_edge = [&](BlockId candidate_guard, BlockId true_target) {
        if (candidate_guard >= function_.blocks.size() || loops_.count(candidate_guard) != 0) {
          return false;
        }
        const IrBlock& gblock = function_.blocks[candidate_guard];
        if (gblock.statements.size() < 2 || gblock.statements.back().op != IrOp::CondBranch) {
          return false;
        }
        const BlockId taken = gblock.statements.back().b.block;
        const BlockId fall = candidate_guard + 1;
        if (taken == true_target && fall != true_target) {
          guard = candidate_guard;
          guard_negated = false;
          return true;
        }
        if (fall == true_target && taken != true_target) {
          guard = candidate_guard;
          guard_negated = true;
          return true;
        }
        return false;
      };

      if (match_guard_edge(entry_pred, header)) {
        preheader = kNoBlock;
      } else if (entry_block.statements.size() >= 1 &&
                 entry_block.statements.back().op == IrOp::Branch &&
                 entry_block.statements.back().a.kind == IrOperandKind::Block &&
                 entry_block.statements.back().a.block == header &&
                 graph_.predecessors[entry_pred].size() == 1 &&
                 match_guard_edge(graph_.predecessors[entry_pred].front(), entry_pred)) {
        preheader = entry_pred;
      } else {
        continue;
      }

      const IrBlock& guard_block = function_.blocks[guard];
      const auto guard_test = extract_branch_test(guard_block, guard_negated);
      if (!guard_test) {
        continue;
      }
      const BlockId guard_false = guard_negated ? guard_block.statements.back().b.block : guard + 1;

      // Mode 1: fold the outer `if (guard)` directly into `for (init; cond; step)`.
      const bool layout_for_fold =
          guard_negated && guard_false == loop.exit &&
          immediate_post_dominator_[guard] == loop.exit && guard_for_plans_.count(guard) == 0 &&
          ((preheader == kNoBlock && guard + 1 == header) ||
           (preheader == guard + 1 && preheader + 1 == header &&
            is_branch_only_preheader(function_.blocks[preheader], header)));
      if (layout_for_fold &&
          same_branch_test(*guard_test, *latch_test, /*allow_memory=*/preheader == kNoBlock)) {
        const auto init_idx = find_init_in_block(guard_block, guard_test->producer_index,
                                                 counter_family, step.width, is_64bit,
                                                 /*allow_reg_source=*/true, /*allow_sink=*/false);
        ForPlan plan;
        plan.is_guarded_do_while = true;
        plan.has_init = init_idx.has_value();
        plan.preheader = guard;
        plan.init_index = init_idx.value_or(0);
        plan.init_is_zero_idiom =
            init_idx.has_value() && is_zeroing_self(guard_block.statements[*init_idx]);
        plan.latch = latch;
        plan.step_first = *step_idx;
        plan.step_last = *step_idx;
        plan.guard = guard;
        plan.guard_preheader = preheader;
        plan.guard_negated = guard_negated;
        plan.guard_folded = true;
        for_plans_.emplace(header, plan);
        guard_for_plans_.emplace(guard, header);
        continue;
      }

      // Mode 2: keep the outer `if (guard)` and prove the latch test holds on entry to `header`.
      std::unordered_map<std::string, ValueFact> facts;
      seed_guard_facts(guard_block, *guard_test, facts);
      if (preheader != kNoBlock) {
        const IrBlock& pblock = function_.blocks[preheader];
        for (std::size_t i = 0; i + 1 < pblock.statements.size(); ++i) {
          apply_stmt_to_facts(facts, pblock.statements[i], is_64bit);
        }
      }
      if (!facts_imply_latch(facts, *latch_test)) {
        continue;
      }
      std::optional<std::size_t> init_idx;
      if (preheader != kNoBlock) {
        const IrBlock& pblock = function_.blocks[preheader];
        init_idx = find_init_in_block(pblock, pblock.statements.size() - 1, counter_family,
                                      step.width, is_64bit, /*allow_reg_source=*/false,
                                      /*allow_sink=*/true);
      }
      ForPlan plan;
      plan.is_guarded_do_while = true;
      plan.has_init = init_idx.has_value();
      plan.preheader = preheader;
      plan.init_index = init_idx.value_or(0);
      plan.init_is_zero_idiom = init_idx.has_value() &&
                                is_zeroing_self(function_.blocks[preheader].statements[*init_idx]);
      plan.latch = latch;
      plan.step_first = *step_idx;
      plan.step_last = *step_idx;
      plan.guard = guard;
      plan.guard_preheader = kNoBlock;
      plan.guard_negated = guard_negated;
      plan.guard_folded = false;
      for_plans_.emplace(header, plan);
    }
  }

  /// True when the loop header has exactly one external entry and no block inside the body jumps
  /// back to the header (a `continue` in a do-while skips the latch's step, whereas a `for`'s
  /// `continue` runs the step).
  [[nodiscard]] bool has_no_continue_edge(const Loop& loop) const {
    const BlockId latch = loop.exit - 1;
    const auto& preds = graph_.predecessors[loop.header];
    if (preds.size() != 2 || std::find(preds.begin(), preds.end(), latch) == preds.end()) {
      return false;
    }
    for (BlockId block = loop.header; block < latch; ++block) {
      const auto& succs = graph_.successors[block];
      if (std::find(succs.begin(), succs.end(), loop.header) != succs.end()) {
        return false;
      }
    }
    return true;
  }

  /// Finds a constant `add`/`sub` step statement in `latch` before `cmp_idx` whose counter
  /// register appears in `latch_test`, such that every statement between the step and `cmp_idx`
  /// is a pure register op that neither reads nor writes the counter register or flags.
  [[nodiscard]] static std::optional<std::size_t> find_guarded_step(const IrBlock& latch,
                                                                    std::size_t cmp_idx,
                                                                    const BranchTest& latch_test) {
    if (cmp_idx == 0) {
      return std::nullopt;
    }
    constexpr std::size_t kMaxLookback = 8;
    const std::size_t floor = cmp_idx > kMaxLookback ? cmp_idx - kMaxLookback : 0;
    for (std::size_t i = cmp_idx; i-- > floor;) {
      const IrStatement& candidate = latch.statements[i];
      if ((candidate.op == IrOp::Add || candidate.op == IrOp::Sub) &&
          (candidate.width == 1 || candidate.width == 2 || candidate.width == 4 ||
           candidate.width == 8) &&
          candidate.width == latch_test.producer->width &&
          candidate.dest.kind == IrOperandKind::Register &&
          candidate.a.kind == IrOperandKind::Register &&
          candidate.b.kind == IrOperandKind::Constant && candidate.dest.reg == candidate.a.reg &&
          candidate.dest.width == candidate.width && candidate.a.width == candidate.width &&
          candidate.b.width == candidate.width &&
          (candidate.b.constant & width_mask_u64(candidate.width)) != 0) {
        const std::string fam = internal::register_family(candidate.dest.reg);
        if (!is_counter_register_family(fam)) {
          return std::nullopt;
        }
        const bool in_test = operand_reads_family(latch_test.producer->a, fam) ||
                             operand_reads_family(latch_test.producer->b, fam);
        if (in_test) {
          for (std::size_t j = i + 1; j < cmp_idx; ++j) {
            const IrStatement& later = latch.statements[j];
            if (!is_pure_non_flag_reading_reg_stmt(later) || stmt_reads_family(later, fam) ||
                stmt_writes_family(later, fam)) {
              return std::nullopt;
            }
          }
          return i;
        }
      }
      if (!is_pure_non_flag_reading_reg_stmt(candidate)) {
        return std::nullopt;
      }
    }
    return std::nullopt;
  }

  /// True when no statement in the loop body outside the step itself writes the counter family.
  [[nodiscard]] bool has_no_body_write_to_counter(const Loop& loop, BlockId latch,
                                                  std::size_t step_idx,
                                                  const std::string& counter_family) const {
    for (BlockId block = loop.header; block < latch; ++block) {
      for (const IrStatement& statement : function_.blocks[block].statements) {
        if (stmt_writes_family(statement, counter_family)) {
          return false;
        }
      }
    }
    const IrBlock& latch_block = function_.blocks[latch];
    for (std::size_t i = 0; i < step_idx; ++i) {
      if (stmt_writes_family(latch_block.statements[i], counter_family)) {
        return false;
      }
    }
    return true;
  }

  /// Finds a pure init for `counter_family` in `block[0, end_index)`. When `allow_sink` is false,
  /// only `end_index - 1` qualifies; when true, pure non-interfering register statements may sit
  /// between the init and `end_index`.
  [[nodiscard]] static std::optional<std::size_t> find_init_in_block(
      const IrBlock& block, std::size_t end_index, const std::string& counter_family,
      std::uint8_t step_width, bool is_64bit, bool allow_reg_source, bool allow_sink) {
    if (end_index == 0) {
      return std::nullopt;
    }
    const std::size_t first = allow_sink ? 0 : end_index - 1;
    for (std::size_t i = end_index; i-- > first;) {
      const IrStatement& s = block.statements[i];
      if (!stmt_writes_family(s, counter_family)) {
        if (allow_sink &&
            (!is_pure_non_flag_reading_reg_stmt(s) || stmt_reads_family(s, counter_family))) {
          return std::nullopt;
        }
        continue;
      }
      const bool width_ok =
          s.dest.width == step_width || (is_64bit && s.dest.width == 4 && step_width == 8);
      if (!width_ok) {
        return std::nullopt;
      }
      if (is_zeroing_self(s)) {
        return i;
      }
      if (s.op == IrOp::Assign && s.dest.kind == IrOperandKind::Register &&
          internal::register_family(s.dest.reg) == counter_family && s.dest.width == s.width &&
          s.a.width == s.width &&
          (s.a.kind == IrOperandKind::Constant ||
           (allow_reg_source && s.a.kind == IrOperandKind::Register && !s.a.reg.empty()))) {
        if (allow_sink && s.a.kind == IrOperandKind::Register) {
          const std::string src = internal::register_family(s.a.reg);
          for (std::size_t j = i + 1; j < end_index; ++j) {
            if (stmt_writes_family(block.statements[j], src)) {
              return std::nullopt;
            }
          }
        }
        return i;
      }
      return std::nullopt;
    }
    return std::nullopt;
  }

  /// The first statement of the step of a `for` loop whose step ends at statement `last` of
  /// `latch`, or nothing. Two shapes qualify. A register counter: `r = r + c;` (or `- c`), where
  /// r is the register that `init` assigns. A counter in memory, which is what a compiler without
  /// optimisation produces: `t = M; t = t + c; M = t;`, where M is a memory operand and t is a
  /// register that no other statement of the function names. The three statements are moved
  /// into the header together, as `M = M + c`.
  std::optional<std::size_t> counter_step_first(const IrBlock& latch, std::size_t last,
                                                const IrStatement& init) const {
    const IrStatement& step = latch.statements[last];
    if (init.op == IrOp::Assign && init.dest.kind == IrOperandKind::Register &&
        (step.op == IrOp::Add || step.op == IrOp::Sub) &&
        step.dest.kind == IrOperandKind::Register && step.dest.reg == init.dest.reg &&
        step.a.kind == IrOperandKind::Register && step.a.reg == step.dest.reg &&
        step.b.kind == IrOperandKind::Constant) {
      return last;
    }
    if (last < 2) {
      return std::nullopt;
    }
    const IrStatement& load = latch.statements[last - 2];
    const IrStatement& add = latch.statements[last - 1];
    if ((load.op != IrOp::Assign && load.op != IrOp::Load) ||
        load.dest.kind != IrOperandKind::Register || load.a.kind != IrOperandKind::Memory ||
        load.dest.width != load.a.width) {
      return std::nullopt;
    }
    const std::string& temp = load.dest.reg;
    if (add.op != IrOp::Add || add.dest.kind != IrOperandKind::Register || add.dest.reg != temp ||
        add.a.kind != IrOperandKind::Register || add.a.reg != temp ||
        add.b.kind != IrOperandKind::Constant || add.width != load.a.width) {
      return std::nullopt;
    }
    if (step.op != IrOp::Store || step.a.kind != IrOperandKind::Memory ||
        !same_memory(step.a, load.a) || step.b.kind != IrOperandKind::Register ||
        step.b.reg != temp || step.b.width != load.a.width) {
      return std::nullopt;
    }
    // The temporary's four uses are the load, the add (written and read) and the store. Any
    // other use would need the value the moved statements leave behind.
    if (count_register_uses(temp) != 4) {
      return std::nullopt;
    }
    return last - 2;
  }

  static bool same_memory(const IrOperand& a, const IrOperand& b) {
    return a.kind == b.kind && a.reg == b.reg && a.index == b.index && a.scale == b.scale &&
           a.constant == b.constant && a.width == b.width;
  }

  /// How many operands of the function name register `name`: as the operand itself, as the base or
  /// index of a memory operand, or as a call's argument.
  [[nodiscard]] std::size_t count_register_uses(const std::string& name) const {
    std::size_t uses = 0;
    const auto count = [&](const IrOperand& operand) {
      if (operand.kind == IrOperandKind::Register && operand.reg == name) {
        ++uses;
      } else if (operand.kind == IrOperandKind::Memory) {
        uses += (operand.reg == name ? 1U : 0U) + (operand.index == name ? 1U : 0U);
      }
    };
    for (const IrBlock& block : function_.blocks) {
      for (const IrStatement& statement : block.statements) {
        for (const IrOperand* operand :
             {&statement.dest, &statement.a, &statement.b, &statement.c}) {
          count(*operand);
        }
        for (const IrOperand& argument : statement.call_arguments) {
          count(argument);
        }
      }
    }
    return uses;
  }

  std::string init_text_of(const IrBlock& preheader, const ForPlan& plan) const {
    if (!plan.has_init) {
      return std::string();
    }
    const IrStatement& init = preheader.statements[plan.init_index];
    if (plan.init_is_zero_idiom) {
      IrStatement assign;
      assign.op = IrOp::Assign;
      assign.dest = init.dest;
      assign.a = IrOperand::constant_value(0, init.width);
      assign.width = init.width;
      assign.source_address = init.source_address;
      return render_statement(function_, assign, nullptr, string_literals_);
    }
    return render_statement(function_, init, flags_producer(preheader, plan.init_index),
                            string_literals_, &preheader, plan.init_index);
  }

  LineTag guarded_for_tag(const Loop& loop, const ForPlan& plan) const {
    LineTag tag = make_tag(LineKind::ForOpen, plan.latch, loop.exit, loop.negate_condition, true);
    tag.guard = plan.guard;
    tag.guard_preheader = plan.guard_preheader;
    tag.guard_negated = plan.guard_negated;
    tag.guard_folded = plan.guard_folded;
    return tag;
  }

  /// Emits a guarded do-while loop whose entry guard itself folds into `for (init; cond; step)`.
  bool try_emit_guarded_for(BlockId& index, BlockId last) {
    const auto guarded = guard_for_plans_.find(index);
    if (guarded == guard_for_plans_.end()) {
      return false;
    }
    const BlockId header = guarded->second;
    const auto loop_it = loops_.find(header);
    const auto plan_it = for_plans_.find(header);
    if (loop_it == loops_.end() || plan_it == for_plans_.end()) {
      return false;
    }
    const Loop& loop = loop_it->second;
    const ForPlan& plan = plan_it->second;
    if (!plan.guard_folded || loop.exit > last || !region_closed(loop.header, loop.exit)) {
      return false;
    }
    if (!frames_.empty() && loop.exit == frames_.back().exit) {
      return false;
    }
    const IrBlock& guard_block = function_.blocks[index];
    const IrBlock& latch_block = function_.blocks[plan.latch];
    std::string init_text;
    std::uint64_t init_address = 0;
    if (plan.has_init) {
      init_text = init_text_of(guard_block, plan);
      if (init_text.size() < 2 || init_text.back() != ';') {
        return false;
      }
      init_text.pop_back();
      init_address = guard_block.statements[plan.init_index].source_address;
    }
    std::string step_text = step_text_of(latch_block, plan);
    if (step_text.size() < 2 || step_text.back() != ';') {
      return false;
    }
    step_text.pop_back();

    if (plan.has_init) {
      in_header_.insert(statement_key(index, plan.init_index));
    }
    emit_statements(index, false, /*fold_flags=*/true);
    if (plan.has_init) {
      in_header_.erase(statement_key(index, plan.init_index));
    }
    const std::string condition = condition_of(plan.latch, loop.negate_condition);
    std::vector<std::uint64_t> step_addresses;
    for (std::size_t i = plan.step_first; i <= plan.step_last; ++i) {
      in_header_.insert(statement_key(plan.latch, i));
      step_addresses.push_back(latch_block.statements[i].source_address);
    }
    std::vector<std::uint64_t> cond_addrs;
    if (const auto guard_addr = branch_address_of(index); guard_addr.has_value()) {
      cond_addrs.push_back(*guard_addr);
    }
    for (const std::uint64_t addr : condition_addresses_of(index)) {
      cond_addrs.push_back(addr);
    }
    if (const auto latch_addr = branch_address_of(plan.latch); latch_addr.has_value()) {
      cond_addrs.push_back(*latch_addr);
    }
    for (const std::uint64_t addr : condition_addresses_of(plan.latch)) {
      cond_addrs.push_back(addr);
    }
    line("for (" + init_text + "; " + condition + "; " + step_text + ") {", init_address,
         guarded_for_tag(loop, plan), std::move(step_addresses),
         plan.has_init && (init_address != 0 || guard_block.address == 0), std::move(cond_addrs));
    ++indent_;
    frames_.push_back(LoopFrame{loop.exit, 0});
    if (plan.latch == loop.header) {
      emit_statements(loop.header, false);
    } else {
      emit_statements(loop.header, false);
      emit_range(loop.header + 1, plan.latch, loop.header);
      emit_statements(plan.latch, false);
    }
    frames_.pop_back();
    --indent_;
    line("}", 0, make_tag(LineKind::Close));
    for (std::size_t i = plan.step_first; i <= plan.step_last; ++i) {
      in_header_.erase(statement_key(plan.latch, i));
    }
    index = loop.exit;
    return true;
  }

  /// Emits a guarded do-while loop as `for (init; cond; step)` while keeping the outer `if` guard.
  bool emit_guarded_dowhile_as_for(const Loop& loop, const ForPlan& plan) {
    const IrBlock& latch_block = function_.blocks[plan.latch];
    std::string init_text;
    std::uint64_t init_address = 0;
    std::optional<std::size_t> erase_pos;
    if (plan.has_init) {
      const auto init_line = line_of_.find(statement_key(plan.preheader, plan.init_index));
      if (init_line == line_of_.end() || !lines_[init_line->second].folded_addresses.empty()) {
        return false;
      }
      for (std::size_t pos = init_line->second + 1; pos < lines_.size(); ++pos) {
        const LineTag& tag = lines_[pos].tag;
        if ((tag.kind != LineKind::Plain && tag.kind != LineKind::Marker) ||
            tag.block != plan.preheader) {
          return false;
        }
      }
      const IrBlock& preheader = function_.blocks[plan.preheader];
      init_text = init_text_of(preheader, plan);
      if (init_text.size() < 2 || init_text.back() != ';') {
        return false;
      }
      init_text.pop_back();
      init_address = preheader.statements[plan.init_index].source_address;
      erase_pos = init_line->second;
    }
    std::string step_text = step_text_of(latch_block, plan);
    if (step_text.size() < 2 || step_text.back() != ';') {
      return false;
    }
    step_text.pop_back();
    const std::string condition = condition_of(plan.latch, loop.negate_condition);

    if (erase_pos) {
      lines_.erase(lines_.begin() + static_cast<std::ptrdiff_t>(*erase_pos));
      for (auto it = line_of_.begin(); it != line_of_.end();) {
        if (it->second == *erase_pos) {
          it = line_of_.erase(it);
        } else {
          if (it->second > *erase_pos) {
            --it->second;
          }
          ++it;
        }
      }
      out_.clear();
      for (const StructuredLine& emitted : lines_) {
        if (!emitted.text.empty()) {
          out_ += emitted.text;
          out_ += '\n';
        }
      }
    }
    std::vector<std::uint64_t> step_addresses;
    for (std::size_t i = plan.step_first; i <= plan.step_last; ++i) {
      in_header_.insert(statement_key(plan.latch, i));
      step_addresses.push_back(latch_block.statements[i].source_address);
    }
    std::vector<std::uint64_t> cond_addrs;
    if (const auto latch_addr = branch_address_of(plan.latch); latch_addr.has_value()) {
      cond_addrs.push_back(*latch_addr);
    }
    for (const std::uint64_t addr : condition_addresses_of(plan.latch)) {
      cond_addrs.push_back(addr);
    }
    line("for (" + init_text + "; " + condition + "; " + step_text + ") {", init_address,
         guarded_for_tag(loop, plan), std::move(step_addresses),
         plan.has_init && (init_address != 0 || function_.blocks[plan.preheader].address == 0),
         std::move(cond_addrs));
    ++indent_;
    frames_.push_back(LoopFrame{loop.exit, 0});
    if (plan.latch == loop.header) {
      emit_statements(loop.header, false);
    } else {
      emit_statements(loop.header, false);
      emit_range(loop.header + 1, plan.latch, loop.header);
      emit_statements(plan.latch, false);
    }
    frames_.pop_back();
    --indent_;
    line("}", 0, make_tag(LineKind::Close));
    for (std::size_t i = plan.step_first; i <= plan.step_last; ++i) {
      in_header_.erase(statement_key(plan.latch, i));
    }
    return true;
  }

  /// Prints a planned `for` loop, or returns false when the init is not the last line
  /// emitted before the loop (so the rendering cannot move it). Nothing is changed unless
  /// it returns true.
  bool emit_counted_loop(const Loop& loop, const ForPlan& plan) {
    const auto init_line = line_of_.find(statement_key(plan.preheader, plan.init_index));
    if (init_line == line_of_.end() || init_line->second + 1 != lines_.size()) {
      return false;
    }
    const IrBlock& preheader = function_.blocks[plan.preheader];
    const IrBlock& latch_block = function_.blocks[plan.latch];
    const IrStatement& init = preheader.statements[plan.init_index];
    std::string init_text =
        render_statement(function_, init, flags_producer(preheader, plan.init_index),
                         string_literals_, &preheader, plan.init_index);
    std::string step_text = step_text_of(latch_block, plan);
    if (init_text.size() < 2 || step_text.size() < 2 || init_text.back() != ';' ||
        step_text.back() != ';') {
      return false;
    }
    init_text.pop_back();
    step_text.pop_back();
    const std::string condition = condition_of(loop.header, loop.negate_condition);

    // The init line comes out of the body above; the header prints the init instead.
    lines_.pop_back();
    out_.clear();
    for (const StructuredLine& emitted : lines_) {
      if (!emitted.text.empty()) {
        out_ += emitted.text;
        out_ += '\n';
      }
    }
    std::vector<std::uint64_t> step_addresses;
    for (std::size_t index = plan.step_first; index <= plan.step_last; ++index) {
      in_header_.insert(statement_key(plan.latch, index));
      step_addresses.push_back(latch_block.statements[index].source_address);
    }
    std::vector<std::uint64_t> cond_addrs;
    if (const auto header_addr = branch_address_of(loop.header); header_addr.has_value()) {
      cond_addrs.push_back(*header_addr);
    }
    for (const std::uint64_t addr : condition_addresses_of(loop.header)) {
      cond_addrs.push_back(addr);
    }
    line("for (" + init_text + "; " + condition + "; " + step_text + ") {", init.source_address,
         make_tag(LineKind::ForOpen, loop.header, loop.exit, loop.negate_condition, true),
         std::move(step_addresses), init.source_address != 0 || preheader.address == 0,
         std::move(cond_addrs));
    ++indent_;
    frames_.push_back(LoopFrame{loop.exit, 0});
    emit_range(loop.header + 1, loop.exit, loop.header);
    frames_.pop_back();
    --indent_;
    line("}", 0, make_tag(LineKind::Close));
    for (std::size_t index = plan.step_first; index <= plan.step_last; ++index) {
      in_header_.erase(statement_key(plan.latch, index));
    }
    return true;
  }

  /// The text of a planned loop's step, without its `;`. A register step is rendered as it
  /// is. A memory counter is rendered as one update of the counter's memory, `M = M + c`,
  /// built from the store and the add of the moved statements.
  std::string step_text_of(const IrBlock& latch, const ForPlan& plan) const {
    if (plan.step_first == plan.step_last) {
      return render_statement(function_, latch.statements[plan.step_last],
                              flags_producer(latch, plan.step_last), string_literals_, &latch,
                              plan.step_last);
    }
    const IrStatement& add = latch.statements[plan.step_last - 1];
    const IrStatement& store = latch.statements[plan.step_last];
    IrStatement update;
    update.op = IrOp::Add;
    update.dest = store.a;
    update.a = store.a;
    update.b = add.b;
    update.width = store.a.width;
    update.source_address = store.source_address;
    return render_statement(function_, update, nullptr, string_literals_);
  }

  bool find_loops() {
    const std::size_t count = graph_.successors.size();
    std::unordered_map<BlockId, BitSet> bodies;
    for (BlockId from = 0; from < count; ++from) {
      for (const BlockId to : graph_.successors[from]) {
        // A back edge is an edge whose target dominates its source (a natural loop). A graph with
        // a retreating edge that is not one is rejected in run() as irreducible.
        if (!dominators_[from].test(to)) {
          continue;
        }
        if (to > from) {
          {
            note("loop header placed after its latch");
            return false;
          }
        }
        auto found = bodies.find(to);
        if (found == bodies.end()) {
          found = bodies.emplace(to, BitSet(count)).first;
          found->second.set(to);
        }
        std::vector<BlockId> worklist{from};
        while (!worklist.empty()) {
          const BlockId current = worklist.back();
          worklist.pop_back();
          if (found->second.test(current)) {
            continue;
          }
          found->second.set(current);
          for (const BlockId predecessor : graph_.predecessors[current]) {
            if (predecessor != to) {
              worklist.push_back(predecessor);
            }
          }
        }
      }
    }

    for (auto& [header, body] : bodies) {
      const std::vector<BlockId> exits = outside_successors(body);
      BlockId exit = kNoBlock;
      if (exits.size() == 1) {
        exit = exits.front();
      } else if (exits.size() > 1) {
        // A `break` leaves the loop from a block that no path back to the header passes
        // through, so the natural body misses it. The loop's own test names the exit, and
        // the blocks the header dominates below that exit belong to the body.
        exit = test_exit(header, body, exits);
        if (exit == kNoBlock) {
          {
            note("loop exit not determined");
            return false;
          }
        }
        for (BlockId block = header + 1; block < exit; ++block) {
          if (!body.test(block) && dominators_[block].test(header)) {
            body.set(block);
          }
        }
        if (outside_successors(body) != std::vector<BlockId>{exit}) {
          {
            note("loop leaves through several blocks");
            return false;
          }
        }
      } else {
        {
          note("loop has no exit");
          return false;
        }
      }
      if (exit <= header) {
        {
          note("loop exit not after its header");
          return false;
        }
      }
      if (body.count() != exit - header) {
        {
          note("loop body not contiguous");
          return false;
        }  // non-contiguous loop body: labels/goto are more honest
      }
      for (BlockId block = header; block < exit; ++block) {
        if (!body.test(block)) {
          {
            note("loop body not contiguous");
            return false;
          }
        }
      }

      Loop loop;
      loop.header = header;
      loop.exit = exit;
      if (!describe_loop(loop, body, exit)) {
        {
          note("loop is not a while or do-while");
          return false;
        }
      }
      loops_.emplace(header, loop);
    }
    return true;
  }

  /// The blocks outside `body` that a block inside it branches to, in block order.
  [[nodiscard]] std::vector<BlockId> outside_successors(const BitSet& body) const {
    std::vector<BlockId> exits;
    for (BlockId block = 0; block < graph_.successors.size(); ++block) {
      if (!body.test(block)) {
        continue;
      }
      for (const BlockId successor : graph_.successors[block]) {
        if (!body.test(successor) &&
            std::find(exits.begin(), exits.end(), successor) == exits.end()) {
          exits.push_back(successor);
        }
      }
    }
    return exits;
  }

  /// The exit that a loop's own test leaves to, when it is one of `exits`. The tests
  /// are the header's conditional branch and the one that ends the body's last block.
  /// kNoBlock unless exactly one of them names an exit.
  [[nodiscard]] BlockId test_exit(BlockId header, const BitSet& body,
                                  const std::vector<BlockId>& exits) const {
    std::vector<BlockId> candidates;
    const auto consider = [&](BlockId block) {
      const IrBlock& candidate = function_.blocks[block];
      if (candidate.statements.empty() || candidate.statements.back().op != IrOp::CondBranch) {
        return;
      }
      const IrStatement& test = candidate.statements.back();
      for (const BlockId target :
           {static_cast<BlockId>(test.b.block), static_cast<BlockId>(block + 1)}) {
        const bool is_exit = std::find(exits.begin(), exits.end(), target) != exits.end();
        if (is_exit &&
            std::find(candidates.begin(), candidates.end(), target) == candidates.end()) {
          candidates.push_back(target);
        }
      }
    };
    consider(header);
    BlockId latch = header;
    for (BlockId block = header; block < graph_.successors.size(); ++block) {
      if (body.test(block)) {
        latch = block;
      }
    }
    consider(latch);
    return candidates.size() == 1 ? candidates.front() : kNoBlock;
  }

  bool describe_loop(Loop& loop, const BitSet& body, BlockId exit) {
    const IrBlock& header = function_.blocks[loop.header];
    if (header.statements.empty()) {
      {
        note("loop header empty");
        return false;
      }
    }
    const IrStatement& terminator = header.statements.back();
    if (terminator.op == IrOp::CondBranch) {
      const BlockId target = terminator.b.block;
      const BlockId fallthrough = loop.header + 1;
      if (target == fallthrough && fallthrough < exit) {
        loop.is_do_while = false;
        loop.negate_condition = false;
        return true;
      }
      if (target == exit && fallthrough < exit) {
        loop.is_do_while = false;
        loop.negate_condition = true;
        return true;
      }
    }

    // A loop of one block is its own latch: the block ends in the test that repeats it.
    const BlockId latch = exit - 1;
    if (latch < loop.header) {
      {
        note("loop latch before header");
        return false;
      }
    }
    const IrBlock& latch_block = function_.blocks[latch];
    if (latch_block.statements.empty()) {
      {
        note("loop latch empty");
        return false;
      }
    }
    const IrStatement& latch_terminator = latch_block.statements.back();
    if (latch_terminator.op != IrOp::CondBranch) {
      {
        note("loop latch not a conditional");
        return false;
      }
    }
    if (latch_terminator.b.block == loop.header && latch + 1 == exit) {
      loop.is_do_while = true;
      loop.negate_condition = false;
      return true;
    }
    if (latch_terminator.b.block == exit && latch + 1 == exit) {
      loop.is_do_while = true;
      loop.negate_condition = true;
      return true;
    }
    (void)body;
    {
      note("loop shape not while or do-while");
      return false;
    }
  }

  /// A region is closed when every edge inside it stays inside, leaves to
  /// `last`, returns, or continues to the enclosing loop header. Non-entry
  /// blocks may only be entered from inside it.
  bool region_closed(BlockId first, BlockId last, BlockId loop_header = kNoBlock,
                     BlockId exit_block = kNoBlock) const {
    const std::size_t count = graph_.successors.size();
    if (last > count || first >= last) {
      {
        note("region bounds");
        return false;
      }
    }
    for (BlockId block = first; block < last; ++block) {
      for (const BlockId successor : graph_.successors[block]) {
        if (successor >= first && successor < last) {
          continue;
        }
        if (successor == last || successor == loop_header || successor == exit_block) {
          continue;
        }
        {
          note("region not closed");
          return false;
        }
      }
      if (block != first) {
        for (const BlockId predecessor : graph_.predecessors[block]) {
          if (predecessor >= first && predecessor < last) {
            continue;
          }
          {
            note("region not closed");
            return false;
          }
        }
      }
    }
    return true;
  }

  std::string condition_of(BlockId branch_block, bool negate) const {
    const IrBlock& block = function_.blocks[branch_block];
    const IrStatement& branch = block.statements.back();
    const IrStatement* previous = flags_producer(block, block.statements.size() - 1);
    return render_condition(function_, branch, previous, negate, string_literals_, &block,
                            block.statements.size() - 1);
  }

  // The lines emit_range prints, each built in a frame of its own that is gone before emit_range
  // recurses. emit_range recurses once per nesting level, and in an unoptimised build every
  // temporary string or tag it built inline would take a slot in every level's frame (4 KiB per
  // level under Clang, which put the nesting bound over a 512 KiB stack).
  void if_open_line(BlockId block, bool negate) {
    const auto addr = branch_address_of(block);
    line("if (" + condition_of(block, negate) + ") {", addr.value_or(0),
         make_tag(LineKind::IfOpen, block, kNoBlock, negate), {}, addr.has_value(),
         condition_addresses_of(block));
  }
  void if_jump_line(BlockId block, LineKind jump, BlockId target) {
    const auto addr = branch_address_of(block);
    line("if (" + condition_of(block, false) +
             (jump == LineKind::Break ? ") break;" : ") continue;"),
         addr.value_or(0), ifjump_tag(block, jump, target), {}, addr.has_value(),
         condition_addresses_of(block));
  }
  void switch_line(BlockId block, BlockId join, const IrOperand& selector) {
    const auto addr = branch_address_of(block);
    line("switch (" + render_operand(function_, selector, string_literals_) + ") {",
         addr.value_or(0), make_tag(LineKind::SwitchOpen, block, join), {}, addr.has_value());
  }
  void case_line(std::uint64_t value) {
    char text[32];
    std::snprintf(text, sizeof(text), "0x%llx", static_cast<unsigned long long>(value));
    line("case " + std::string(text) + ":", 0, case_tag(value));
  }
  void close_line() { line("}", 0, make_tag(LineKind::Close)); }
  void else_line() { line("} else {", 0, make_tag(LineKind::Else)); }
  void default_line() { line("default:", 0, make_tag(LineKind::Default)); }
  void break_line(BlockId target) { line("break;", 0, make_tag(LineKind::Break, target)); }
  void continue_line(BlockId header) { line("continue;", 0, make_tag(LineKind::Continue, header)); }

  void emit_range(BlockId first, BlockId last, BlockId loop_header = kNoBlock,
                  BlockId join_exit = kNoBlock) {
    // Nesting is bounded, as in the fallback: a deeper region is refused and the next stage (or
    // the labelled form) prints the function.
    NestScope scope(nest_);
    if (nest_ > static_cast<int>(kMaxStructureNesting)) {
      note("nesting deeper than 128 levels");
      ok_ = false;
      return;
    }
    BlockId index = first;
    while (index < last) {
      if (!ok_) {
        return;
      }
      const auto loop = loops_.find(index);
      if (loop != loops_.end()) {
        if (!emit_loop(loop->second, last)) {
          {
            note("loop emission rejected");
            ok_ = false;
          }
          return;
        }
        index = loop->second.exit;
        continue;
      }
      if (try_emit_guarded_for(index, last)) {
        continue;
      }

      const IrBlock& block = function_.blocks[index];
      const IrStatement& terminator = block.statements.back();
      if (terminator.op == IrOp::Switch) {
        const BlockId join = immediate_post_dominator_[index];
        // Each case's body runs from its target up to the next case target
        // (or the join). It must leave through the join or a return: a case
        // that falls into the next one is not rendered as structured code.
        std::vector<BlockId> starts;
        for (const auto& sc : terminator.switch_cases) {
          starts.push_back(sc.target_block);
        }
        if (terminator.a.kind == IrOperandKind::Block) {
          starts.push_back(terminator.a.block);
        }
        std::sort(starts.begin(), starts.end());
        starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
        auto case_end = [&](BlockId start) {
          BlockId end = join == kNoBlock ? static_cast<BlockId>(function_.blocks.size()) : join;
          for (const BlockId other : starts) {
            if (other > start && other < end) {
              end = other;
            }
          }
          return end;
        };
        for (const BlockId start : starts) {
          const BlockId end = case_end(start);
          if (start >= end || end > function_.blocks.size()) {
            continue;
          }
          const IrStatement& exit = function_.blocks[end - 1].statements.back();
          const bool leaves = exit.op == IrOp::Return ||
                              (exit.op == IrOp::Branch && join != kNoBlock && exit.a.block == join);
          if (!leaves && end != join) {
            {
              note("switch case falls into the next");
              ok_ = false;
            }  // fallthrough between cases: labels/goto are honest
            return;
          }
        }
        emit_statements(index, false);
        if (!frames_.empty()) {
          ++frames_.back().switch_depth;
        }
        switch_line(index, join, terminator.dest);
        ++indent_;
        for (const auto& sc : terminator.switch_cases) {
          case_line(sc.value);
          ++indent_;
          const bool ends_return =
              sc.target_block < function_.blocks.size() &&
              !function_.blocks[sc.target_block].statements.empty() &&
              function_.blocks[sc.target_block].statements.back().op == IrOp::Return;
          if (join != kNoBlock && sc.target_block < join) {
            emit_range(sc.target_block, case_end(sc.target_block), loop_header, join);
          } else if (sc.target_block < function_.blocks.size()) {
            emit_statements(sc.target_block, true);
          }
          if (!ends_return) {
            break_line(join);
          }
          --indent_;
        }
        if (terminator.a.kind == IrOperandKind::Block) {
          default_line();
          ++indent_;
          const bool ends_return =
              terminator.a.block < function_.blocks.size() &&
              !function_.blocks[terminator.a.block].statements.empty() &&
              function_.blocks[terminator.a.block].statements.back().op == IrOp::Return;
          if (join != kNoBlock && terminator.a.block < join) {
            emit_range(terminator.a.block, case_end(terminator.a.block), loop_header, join);
          } else if (terminator.a.block < function_.blocks.size()) {
            emit_statements(terminator.a.block, true);
          }
          if (!ends_return) {
            break_line(join);
          }
          --indent_;
        }
        --indent_;
        close_line();
        if (!frames_.empty()) {
          --frames_.back().switch_depth;
        }
        // The arms leave to the join, so the region continues there. A join outside the region, or
        // none, would make the next block a case block that is already printed.
        if (join == kNoBlock || join > last) {
          {
            note("switch join outside its region");
            ok_ = false;
          }
          return;
        }
        index = join;
        continue;
      }
      if (terminator.op != IrOp::CondBranch) {
        if (terminator.op == IrOp::Branch) {
          emit_statements(index, false);
          if (!frames_.empty() && terminator.a.block == frames_.back().exit) {
            // Leaving the innermost loop from its body. Inside a switch, `break` would
            // leave the switch instead, so that case is left to labels.
            if (frames_.back().switch_depth > 0) {
              {
                note("break inside a switch inside a loop");
                ok_ = false;
              }
              return;
            }
            break_line(frames_.back().exit);
            ++index;
            continue;
          }
          if (terminator.a.block == loop_header) {
            if (index + 1 != last) {
              continue_line(loop_header);
            }
          } else if (terminator.a.block != last && terminator.a.block != join_exit &&
                     terminator.a.block != index + 1) {
            {
              note("branch outside the region");
              ok_ = false;
            }  // branch to a block outside this region: bail out
            return;
          }
        } else {
          emit_statements(index, true);
        }
        ++index;
        continue;
      }

      const BlockId target = terminator.b.block;
      const BlockId fallthrough = index + 1;
      // The block's own statements run before its test: emit them first, or they are dropped.
      emit_statements(index, false, /*fold_flags=*/true);
      // A conditional branch back to the enclosing loop header skips the rest
      // of the iteration, which is exactly `continue`. Branches to the region
      // exit are handled as an if-guard below, never skipped: dropping them
      // would make the following blocks run unconditionally.
      if (loop_header != kNoBlock && target == loop_header) {
        if_jump_line(index, LineKind::Continue, loop_header);
        ++index;
        continue;
      }
      // A conditional branch to the innermost loop's exit is `if (cond) break;`, and the code after
      // it continues on the fall-through. Inside a switch, `break` would leave the switch instead.
      if (!frames_.empty() && target == frames_.back().exit) {
        if (frames_.back().switch_depth > 0) {
          {
            note("break inside a switch inside a loop");
            ok_ = false;
          }
          return;
        }
        if_jump_line(index, LineKind::Break, frames_.back().exit);
        ++index;
        continue;
      }
      const BlockId join = immediate_post_dominator_[index];
      if (join == kNoBlock || join > last) {
        {
          note("if without join");
          ok_ = false;
        }
        return;
      }
      if (join == fallthrough) {
        if (target <= index || target >= join ||
            !region_closed(target, join, loop_header, innermost_loop_exit())) {
          {
            note("if region not closed");
            ok_ = false;
          }
          return;
        }
        if_open_line(index, false);
        ++indent_;
        emit_range(target, join, loop_header);
        --indent_;
        close_line();
        index = join;
        continue;
      }
      if (join == target) {
        if (fallthrough <= index || fallthrough >= join ||
            !region_closed(fallthrough, join, loop_header, innermost_loop_exit())) {
          {
            note("if region not closed");
            ok_ = false;
          }
          return;
        }
        if_open_line(index, true);
        ++indent_;
        emit_range(fallthrough, join, loop_header);
        --indent_;
        close_line();
        index = join;
        continue;
      }
      if (join <= index || join > last) {
        {
          note("if join order");
          ok_ = false;
        }
        return;
      }
      if (fallthrough < target) {
        if (!region_closed(target, join, loop_header, innermost_loop_exit()) ||
            !region_closed(fallthrough, target, loop_header, join)) {
          {
            note("if region not closed");
            ok_ = false;
          }
          return;
        }
        if_open_line(index, false);
        ++indent_;
        emit_range(target, join, loop_header);
        --indent_;
        else_line();
        ++indent_;
        emit_range(fallthrough, target, loop_header, join);
        --indent_;
        close_line();
      } else if (target < fallthrough) {
        if (!region_closed(target, fallthrough, loop_header, innermost_loop_exit()) ||
            !region_closed(fallthrough, join, loop_header, innermost_loop_exit())) {
          {
            note("if region not closed");
            ok_ = false;
          }
          return;
        }
        if_open_line(index, false);
        ++indent_;
        emit_range(target, fallthrough, loop_header);
        --indent_;
        else_line();
        ++indent_;
        emit_range(fallthrough, join, loop_header);
        --indent_;
        close_line();
      } else {
        {
          note("branch order");
          ok_ = false;
        }
        return;
      }
      index = join;
    }
  }

  /// The exit of the innermost loop being emitted: a branch there is a `break`, which a region may
  /// contain (kNoBlock outside a loop).
  [[nodiscard]] BlockId innermost_loop_exit() const {
    return frames_.empty() ? kNoBlock : frames_.back().exit;
  }

  bool emit_loop(const Loop& loop, BlockId last) {
    if (loop.exit > last || !region_closed(loop.header, loop.exit)) {
      {
        note("loop region not closed");
        return false;
      }
    }
    if (!loop.is_do_while) {
      const BlockId first_body = loop.header + 1;
      if (first_body >= loop.exit) {
        {
          note("do-while body");
          return false;
        }
      }
      // The header must consist only of the condition that is rendered inline;
      // dropping statements would misrepresent the program.
      const IrBlock& header = function_.blocks[loop.header];
      if (header.statements.size() > 2) {
        {
          note("loop header with a test");
          return false;
        }
      }
      if (header.statements.size() == 2 && header.statements.front().op != IrOp::Compare &&
          header.statements.front().op != IrOp::Test) {
        {
          note("loop header not a test");
          return false;
        }
      }
      if (const auto plan = for_plans_.find(loop.header);
          plan != for_plans_.end() && emit_counted_loop(loop, plan->second)) {
        return true;
      }
      const auto header_addr = branch_address_of(loop.header);
      line("while (" + condition_of(loop.header, loop.negate_condition) + ") {",
           header_addr.value_or(0),
           make_tag(LineKind::WhileOpen, loop.header, loop.exit, loop.negate_condition, true), {},
           header_addr.has_value(), condition_addresses_of(loop.header));
      ++indent_;
      frames_.push_back(LoopFrame{loop.exit, 0});
      emit_range(first_body, loop.exit, loop.header);
      frames_.pop_back();
      --indent_;
      line("}", 0, make_tag(LineKind::Close));
      return true;
    }

    const BlockId latch = loop.exit - 1;
    const IrBlock& header = function_.blocks[loop.header];
    if (header.statements.empty()) {
      {
        note("loop header empty (do-while)");
        return false;
      }
    }
    if (latch != loop.header) {
      // A multi-block do-while body enters from the header by falling through.
      const IrStatement& terminator = header.statements.back();
      if (terminator.op != IrOp::Branch || terminator.a.block != loop.header + 1) {
        {
          note("loop latch not an exit");
          return false;
        }
      }
    }
    if (const auto plan = for_plans_.find(loop.header);
        plan != for_plans_.end() && plan->second.is_guarded_do_while &&
        !plan->second.guard_folded && emit_guarded_dowhile_as_for(loop, plan->second)) {
      return true;
    }
    line("do {", 0, make_tag(LineKind::DoOpen, loop.header, loop.exit));
    ++indent_;
    frames_.push_back(LoopFrame{loop.exit, 0});
    if (latch == loop.header) {
      emit_statements(loop.header, false);
    } else {
      emit_statements(loop.header, false);
      emit_range(loop.header + 1, latch, loop.header);
      emit_statements(latch, false);
    }
    frames_.pop_back();
    --indent_;
    const auto latch_addr = branch_address_of(latch);
    line("} while (" + condition_of(latch, loop.negate_condition) + ");", latch_addr.value_or(0),
         make_tag(LineKind::DoClose, latch, kNoBlock, loop.negate_condition), {},
         latch_addr.has_value(), condition_addresses_of(latch));
    return true;
  }

  const IrFunction& function_;
  const std::map<std::uint64_t, std::string>* string_literals_ = nullptr;
  Graph graph_;
  Dominators dominators_;
  std::vector<BlockId> immediate_post_dominator_;
  std::unordered_map<BlockId, Loop> loops_;
  /// A while or guarded do-while loop's `for` form, keyed by its header (see plan_for_loops).
  std::unordered_map<BlockId, ForPlan> for_plans_;
  /// Maps a folded entry guard block to the guarded do-while loop header it folds into.
  std::unordered_map<BlockId, BlockId> guard_for_plans_;
  /// Statements printed in a `for` header rather than in the body (statement_key).
  std::unordered_set<std::uint64_t> in_header_;
  /// The index in lines_ of the line each statement was printed on (statement_key).
  std::unordered_map<std::uint64_t, std::size_t> line_of_;
  std::string out_;
  std::vector<StructuredLine> lines_;
  /// The loops being emitted, innermost last. A branch from a loop body to its exit is a
  /// `break`; `switch_depth` counts the switches the body is inside, where `break` means
  /// something else.
  struct LoopFrame {
    BlockId exit = 0;
    int switch_depth = 0;
  };
  std::vector<LoopFrame> frames_;
  int indent_ = 1;
  bool ok_ = true;
  /// The nesting of the regions being emitted (kMaxStructureNesting bounds the recursion).
  int nest_ = 0;
  /// The first reason the structurer rejected this function (empty when it did not).
  mutable std::string reason_;
  void note(const char* why) const {
    if (reason_.empty()) {
      reason_ = why;
    }
  }
};

}  // namespace

std::optional<std::string> format_structured_body(const IrFunction& function) {
  StructureResult result = structure_function(function, nullptr);
  if (result.outcome == StructureOutcome::Labelled) {
    return std::nullopt;
  }
  std::string text;
  for (const StructuredLine& line : result.lines) {
    if (!line.text.empty()) {
      text += line.text + "\n";
    }
  }
  return text;
}

std::optional<std::vector<StructuredLine>> format_structured_body_lines(
    const IrFunction& function, const std::map<std::uint64_t, std::string>* string_literals) {
  StructureResult result = structure_function(function, string_literals);
  if (result.outcome == StructureOutcome::Labelled) {
    return std::nullopt;
  }
  return std::move(result.lines);
}

StructureResult structure_function(const IrFunction& function,
                                   const std::map<std::uint64_t, std::string>* string_literals) {
  StructureResult result;
  // A candidate is accepted only when the control-flow check agrees with the IR. Each candidate is
  // checked against the function it was built from (a reordered copy or a split function has its
  // own blocks).
  const auto accept = [&result](const IrFunction& candidate, const Structurer& structurer) {
    if (auto mismatch = check_structured_control_flow(candidate, structurer.lines())) {
      ++result.oracle_rejections;
      if (result.oracle_detail.empty()) {
        result.oracle_detail = *mismatch;
      }
      return false;
    }
    result.lines = structurer.lines();
    return true;
  };
  // The layout as given first, so a function that structures keeps its output; then the
  // reverse-postorder copy, then the fallback, then the split of an irreducible function.
  {
    Structurer structurer(function, string_literals);
    if (structurer.run().has_value() && accept(function, structurer)) {
      result.outcome = StructureOutcome::Structured;
      return result;
    }
    result.legacy_reason = structurer.reason();
  }
  if (auto copy = reverse_postorder_copy(function)) {
    Structurer structurer(*copy, string_literals);
    if (structurer.run().has_value() && accept(*copy, structurer)) {
      result.outcome = StructureOutcome::Structured;
      result.described = std::make_shared<const IrFunction>(*copy);
      return result;
    }
    result.legacy_reason = structurer.reason();
  }
  {
    Structurer fallback(function, string_literals);
    if (fallback.run_fallback().has_value() && accept(function, fallback)) {
      result.outcome = StructureOutcome::Structured;
      return result;
    }
    result.legacy_reason = fallback.reason();
  }
  std::string note;
  if (auto split = split_if_irreducible(function, note)) {
    // Each attempt is scoped: its dominator and post-dominator sets (quadratic in the block count)
    // are freed before the next attempt builds its own.
    {
      Structurer structurer(*split, string_literals);
      if (structurer.run().has_value() && accept(*split, structurer)) {
        result.outcome = StructureOutcome::Structured;
        result.described = std::make_shared<const IrFunction>(*split);
        return result;
      }
    }
    Structurer split_fallback(*split, string_literals);
    if (split_fallback.run_fallback(/*allow_loop_copy=*/true).has_value() &&
        accept(*split, split_fallback)) {
      result.outcome = StructureOutcome::Structured;
      result.described = std::make_shared<const IrFunction>(*split);
      return result;
    }
    result.legacy_reason = split_fallback.reason();
  }
  // Last, the goto structurer: a valid graph is printed as structured code with gotos for the edges
  // no structure expresses, unless it nests deeper than kMaxStructureNesting. It is checked like
  // the candidates above; a refusal or a mismatch leaves the labelled form.
  // W1b: first with small blocks copied in place of gotos and compound conditions (`a && b`); if
  // the check refuses that candidate, with copies only, then with neither. (Copying small
  // conditional blocks too, and keeping whichever of three candidates had the fewest gotos, removed
  // 71 more of 16,232 but cost 38% more time on openssl: not done.)
  std::string refusal;
  bool have_best = false;
  std::vector<StructuredLine> best_lines;
  std::size_t best_gotos = 0;
  for (const std::uint32_t rules :
       {kGotoRuleDefault,
        kGotoRuleAll | kGotoRuleCopy | kGotoRuleCompound | kGotoRuleSwitchBreak |
            kGotoRuleCopyChain,
        kGotoRuleAll | kGotoRuleCopy | kGotoRuleCompound | kGotoRuleSwitchBreak,
        kGotoRuleAll | kGotoRuleCopy | kGotoRuleCompound, kGotoRuleAll | kGotoRuleCopy,
        kGotoRuleAll}) {
    refusal.clear();
    auto goto_structure = structure_with_gotos(function, string_literals, rules, &refusal);
    if (!goto_structure) {
      result.refusal = refusal;
      continue;
    }
    if (auto mismatch = check_structured_control_flow(function, goto_structure->lines)) {
      ++result.oracle_rejections;
      if (result.oracle_detail.empty()) {
        result.oracle_detail = *mismatch;
      }
      continue;
    }
    have_best = true;
    best_gotos = goto_structure->gotos;
    best_lines = std::move(goto_structure->lines);
    break;  // the first candidate the check accepts
  }
  if (have_best) {
    result.refusal.clear();
    result.lines = std::move(best_lines);
    result.gotos = best_gotos;
    result.outcome = result.gotos == 0 ? StructureOutcome::Structured : StructureOutcome::WithGotos;
    return result;
  }
  result.lines.clear();
  result.outcome = StructureOutcome::Labelled;
  return result;
}

bool is_64bit_gpr_function(const IrFunction& function) {
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      if (statement.op == IrOp::Branch || statement.op == IrOp::CondBranch ||
          statement.op == IrOp::Return || statement.op == IrOp::Switch ||
          statement.op == IrOp::Call) {
        continue;
      }
      for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (operand->kind == IrOperandKind::Register && operand->width == 8 &&
            is_64bit_gpr(operand->reg)) {
          return true;
        }
      }
    }
  }
  return false;
}

std::vector<BlockId> immediate_post_dominators(const IrFunction& function) {
  const Graph graph = build_graph(function);
  if (!graph.valid) {
    return {};
  }
  return immediate_post_dominators_of(graph);
}

}  // namespace donkey::detail

namespace donkey {

namespace {}  // namespace

StructureVerdict classify_structure(const IrFunction& function) {
  StructureVerdict verdict;
  if (function.blocks.empty()) {
    verdict.reason = "empty function";
    return verdict;
  }
  const detail::Graph graph = detail::build_graph(function);
  if (!graph.valid) {
    verdict.reason = "invalid graph";
    return verdict;
  }
  verdict.irreducible = detail::has_irreducible_retreat(graph, detail::compute_dominators(graph));
  const detail::StructureResult result = detail::structure_function(function, nullptr);
  verdict.gotos = result.gotos;
  verdict.oracle_rejections = result.oracle_rejections;
  verdict.oracle_detail = result.oracle_detail;
  switch (result.outcome) {
    case detail::StructureOutcome::Structured:
      verdict.cls = StructureClass::Structured;
      break;
    case detail::StructureOutcome::WithGotos:
      verdict.cls = StructureClass::GotoStructured;
      verdict.reason = result.legacy_reason;
      break;
    case detail::StructureOutcome::Labelled:
      verdict.cls = StructureClass::Other;
      verdict.reason = result.refusal.empty()
                           ? std::string("no structure passes the control-flow check")
                           : result.refusal;
      break;
  }
  if (verdict.irreducible) {
    // A split that is over its bounds is the reason an irreducible function stays unsplit.
    std::string note;
    if (!detail::split_irreducible(function, note)) {
      verdict.reason = note;
    }
  }
  return verdict;
}

}  // namespace donkey
