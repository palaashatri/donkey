#include "donkey/ir/slice.h"

#include <algorithm>
#include <deque>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace donkey {
namespace {

void collect_operand_reads(const IrOperand& op, bool include_memory_deps,
                           std::set<std::string>& out) {
  if (op.kind == IrOperandKind::Register) {
    if (!op.reg.empty()) {
      out.insert(op.reg);
    }
  } else if (include_memory_deps && op.kind == IrOperandKind::Memory) {
    if (!op.reg.empty()) {
      out.insert(op.reg);
    }
    if (!op.index.empty()) {
      out.insert(op.index);
    }
  }
}

std::set<std::string> collect_stmt_reads(const IrStatement& stmt, bool include_memory_deps) {
  std::set<std::string> reads;
  collect_operand_reads(stmt.a, include_memory_deps, reads);
  collect_operand_reads(stmt.b, include_memory_deps, reads);
  collect_operand_reads(stmt.c, include_memory_deps, reads);
  for (const IrOperand& arg : stmt.call_arguments) {
    collect_operand_reads(arg, include_memory_deps, reads);
  }
  if (stmt.op == IrOp::Switch) {
    collect_operand_reads(stmt.dest, include_memory_deps, reads);
  } else if (include_memory_deps && stmt.dest.kind == IrOperandKind::Memory) {
    collect_operand_reads(stmt.dest, true, reads);
  }
  return reads;
}

std::string defined_register(const IrStatement& stmt) {
  if (stmt.op == IrOp::Switch) {
    return {};
  }
  if (stmt.dest.kind == IrOperandKind::Register && !stmt.dest.reg.empty()) {
    return stmt.dest.reg;
  }
  return {};
}

bool valid_seed(const IrFunction& fn, IrStmtRef seed) {
  if (seed.block >= fn.blocks.size()) {
    return false;
  }
  return seed.stmt < fn.blocks[seed.block].statements.size();
}

void build_cfg(const IrFunction& fn, std::vector<std::vector<std::uint32_t>>& succs,
               std::vector<std::vector<std::uint32_t>>& preds) {
  const std::size_t n = fn.blocks.size();
  succs.assign(n, {});
  preds.assign(n, {});

  auto add_edge = [&](std::uint32_t from, std::uint32_t to) {
    if (to >= n) {
      return;
    }
    auto& s = succs[from];
    if (std::find(s.begin(), s.end(), to) == s.end()) {
      s.push_back(to);
      preds[to].push_back(from);
    }
  };

  for (std::uint32_t bi = 0; bi < static_cast<std::uint32_t>(n); ++bi) {
    const auto& stmts = fn.blocks[bi].statements;
    bool has_uncond = false;
    for (const IrStatement& stmt : stmts) {
      if (stmt.op == IrOp::Branch && stmt.a.kind == IrOperandKind::Block) {
        add_edge(bi, stmt.a.block);
        has_uncond = true;
      } else if (stmt.op == IrOp::CondBranch && stmt.b.kind == IrOperandKind::Block) {
        add_edge(bi, stmt.b.block);
      } else if (stmt.op == IrOp::Switch) {
        if (stmt.a.kind == IrOperandKind::Block) {
          add_edge(bi, stmt.a.block);
        }
        for (const IrSwitchCase& sc : stmt.switch_cases) {
          add_edge(bi, sc.target_block);
        }
        has_uncond = true;
      } else if (stmt.op == IrOp::Return) {
        has_uncond = true;
      }
    }
    if (!has_uncond && static_cast<std::size_t>(bi) + 1 < n) {
      add_edge(bi, bi + 1);
    }
  }
}

struct WorkItem {
  std::uint32_t block = 0;
  std::uint32_t start_stmt = 0;
  std::string reg;
};

}  // namespace

Result<IrSliceResult> backward_slice(const IrFunction& fn, IrStmtRef seed, std::string_view reg,
                                     const IrSliceOptions& options) {
  if (!valid_seed(fn, seed)) {
    return Diagnostic::make(Status::InvalidInput, "slice.invalid_seed",
                            "seed statement is out of range");
  }

  IrSliceResult result;
  result.target_register = std::string(reg);

  std::vector<std::vector<std::uint32_t>> succs;
  std::vector<std::vector<std::uint32_t>> preds;
  build_cfg(fn, succs, preds);

  std::set<IrStmtRef> included;
  std::set<std::pair<std::uint32_t, std::string>> visited_entry;
  std::deque<WorkItem> queue;

  const IrStatement& seed_stmt = fn.blocks[seed.block].statements[seed.stmt];
  included.insert(seed);

  auto enqueue_from_stmt = [&](std::uint32_t block, std::uint32_t stmt_idx,
                               const std::string& target_reg) {
    if (target_reg.empty()) {
      return;
    }
    if (stmt_idx == 0) {
      for (std::uint32_t p : preds[block]) {
        const auto& ps = fn.blocks[p].statements;
        if (ps.empty()) {
          continue;
        }
        if (visited_entry.insert({p, target_reg}).second) {
          queue.push_back({p, static_cast<std::uint32_t>(ps.size() - 1), target_reg});
        }
      }
    } else {
      queue.push_back({block, stmt_idx - 1, target_reg});
    }
  };

  if (!reg.empty()) {
    enqueue_from_stmt(seed.block, seed.stmt, std::string(reg));
  } else {
    const auto reads = collect_stmt_reads(seed_stmt, options.include_memory_deps);
    if (!reads.empty()) {
      for (const std::string& r : reads) {
        enqueue_from_stmt(seed.block, seed.stmt, r);
      }
    } else {
      const std::string def = defined_register(seed_stmt);
      if (!def.empty()) {
        enqueue_from_stmt(seed.block, seed.stmt, def);
      }
    }
  }

  std::size_t steps = 0;
  while (!queue.empty()) {
    if (steps >= options.max_steps || included.size() >= options.max_results) {
      result.truncated = true;
      break;
    }
    WorkItem item = std::move(queue.front());
    queue.pop_front();

    const auto& stmts = fn.blocks[item.block].statements;
    bool killed = false;
    for (std::size_t i = static_cast<std::size_t>(item.start_stmt) + 1; i > 0; --i) {
      if (steps >= options.max_steps || included.size() >= options.max_results) {
        result.truncated = true;
        break;
      }
      ++steps;
      const auto si = static_cast<std::uint32_t>(i - 1);
      const IrStatement& stmt = stmts[si];
      const std::string def = defined_register(stmt);
      if (def == item.reg) {
        included.insert({item.block, si});
        const auto reads = collect_stmt_reads(stmt, options.include_memory_deps);
        for (const std::string& r : reads) {
          enqueue_from_stmt(item.block, si, r);
        }
        killed = true;
        break;
      }
    }
    if (!killed && !result.truncated) {
      for (std::uint32_t p : preds[item.block]) {
        const auto& ps = fn.blocks[p].statements;
        if (ps.empty()) {
          continue;
        }
        if (visited_entry.insert({p, item.reg}).second) {
          queue.push_back({p, static_cast<std::uint32_t>(ps.size() - 1), item.reg});
        }
      }
    }
  }

  result.statements.assign(included.begin(), included.end());
  return result;
}

Result<IrSliceResult> forward_slice(const IrFunction& fn, IrStmtRef seed, std::string_view reg,
                                    const IrSliceOptions& options) {
  if (!valid_seed(fn, seed)) {
    return Diagnostic::make(Status::InvalidInput, "slice.invalid_seed",
                            "seed statement is out of range");
  }

  IrSliceResult result;
  const IrStatement& seed_stmt = fn.blocks[seed.block].statements[seed.stmt];
  std::string initial_reg = std::string(reg);
  if (initial_reg.empty()) {
    initial_reg = defined_register(seed_stmt);
  }
  result.target_register = initial_reg;

  std::set<IrStmtRef> included;
  included.insert(seed);
  if (initial_reg.empty()) {
    result.statements.assign(included.begin(), included.end());
    return result;
  }

  std::vector<std::vector<std::uint32_t>> succs;
  std::vector<std::vector<std::uint32_t>> preds;
  build_cfg(fn, succs, preds);

  std::set<std::pair<std::uint32_t, std::string>> visited_entry;
  std::deque<WorkItem> queue;

  auto enqueue_after_stmt = [&](std::uint32_t block, std::uint32_t stmt_idx,
                                const std::string& target_reg) {
    if (target_reg.empty()) {
      return;
    }
    const auto& stmts = fn.blocks[block].statements;
    if (static_cast<std::size_t>(stmt_idx) + 1 < stmts.size()) {
      queue.push_back({block, stmt_idx + 1, target_reg});
    } else {
      for (std::uint32_t s : succs[block]) {
        if (fn.blocks[s].statements.empty()) {
          continue;
        }
        if (visited_entry.insert({s, target_reg}).second) {
          queue.push_back({s, 0, target_reg});
        }
      }
    }
  };

  enqueue_after_stmt(seed.block, seed.stmt, initial_reg);

  std::size_t steps = 0;
  while (!queue.empty()) {
    if (steps >= options.max_steps || included.size() >= options.max_results) {
      result.truncated = true;
      break;
    }
    WorkItem item = std::move(queue.front());
    queue.pop_front();

    const auto& stmts = fn.blocks[item.block].statements;
    bool killed = false;
    for (std::size_t si = item.start_stmt; si < stmts.size(); ++si) {
      if (steps >= options.max_steps || included.size() >= options.max_results) {
        result.truncated = true;
        break;
      }
      ++steps;
      const auto idx = static_cast<std::uint32_t>(si);
      const IrStatement& stmt = stmts[si];
      const auto reads = collect_stmt_reads(stmt, options.include_memory_deps);
      const std::string def = defined_register(stmt);
      if (reads.count(item.reg) > 0) {
        included.insert({item.block, idx});
        if (!def.empty() && def != item.reg) {
          enqueue_after_stmt(item.block, idx, def);
        }
      }
      if (def == item.reg) {
        killed = true;
        break;
      }
    }
    if (!killed && !result.truncated) {
      for (std::uint32_t s : succs[item.block]) {
        if (fn.blocks[s].statements.empty()) {
          continue;
        }
        if (visited_entry.insert({s, item.reg}).second) {
          queue.push_back({s, 0, item.reg});
        }
      }
    }
  }

  result.statements.assign(included.begin(), included.end());
  return result;
}

}  // namespace donkey
