#include "donkey/ir/slice.h"

#include "registers.h"

#include <algorithm>
#include <deque>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace donkey {
namespace {

/// The pseudo-register that stands for the flags.
constexpr const char* kFlags = "flags";

/// The name a register is tracked under, so that overlapping views meet: eax, ax and al are
/// rax, and xmm0, xmm0_hi and ymm0 are one vector register.
std::string tracked_name(const std::string& name) {
  if (name.rfind("xmm", 0) == 0 || name.rfind("ymm", 0) == 0) {
    std::size_t end = 3;
    while (end < name.size() && name[end] >= '0' && name[end] <= '9') {
      ++end;
    }
    return "v" + name.substr(3, end - 3);
  }
  if (name.rfind("var_", 0) == 0) {
    return name;
  }
  return internal::register_family(name);
}

bool is_vector(const std::string& name) {
  return name.rfind("xmm", 0) == 0 || name.rfind("ymm", 0) == 0;
}

void collect_operand_reads(const IrOperand& op, bool include_memory_deps,
                           std::set<std::string>& out) {
  if (op.kind == IrOperandKind::Register) {
    if (!op.reg.empty()) {
      out.insert(tracked_name(op.reg));
    }
  } else if (include_memory_deps && op.kind == IrOperandKind::Memory) {
    if (!op.reg.empty()) {
      out.insert(tracked_name(op.reg));
    }
    if (!op.index.empty()) {
      out.insert(tracked_name(op.index));
    }
  }
}

bool reads_flags(const IrStatement& stmt) {
  switch (stmt.op) {
    case IrOp::AddCarry:
    case IrOp::SubBorrow:
    case IrOp::AddCarryFlags:
    case IrOp::CondCompare:
    case IrOp::CondCompareAdd:
      return true;
    case IrOp::CondBranch:
    case IrOp::CondAssign:
      return stmt.condition != IrCondition::None;
    default:
      return false;
  }
}

bool writes_flags(const IrStatement& stmt) {
  switch (stmt.op) {
    case IrOp::Compare:
    case IrOp::Test:
    case IrOp::CondCompare:
    case IrOp::CondCompareAdd:
    case IrOp::AddCarryFlags:
    case IrOp::FCompare:
      return true;
    default:
      return false;
  }
}

/// Whether the statement keeps part or all of its destination's old value.
bool keeps_old_value(const IrStatement& stmt) {
  if (stmt.op == IrOp::CondAssign || stmt.preserve_upper_lane) {
    return true;
  }
  if (stmt.dest.kind != IrOperandKind::Register) {
    return false;
  }
  // x86 8- and 16-bit writes keep the rest of the register; a vector write narrower than 16
  // bytes keeps the other lanes.
  return stmt.dest.width != 0 && stmt.dest.width < (is_vector(stmt.dest.reg) ? 16 : 4);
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
  if (reads_flags(stmt)) {
    reads.insert(kFlags);
  }
  if (keeps_old_value(stmt) && stmt.dest.kind == IrOperandKind::Register &&
      !stmt.dest.reg.empty()) {
    reads.insert(tracked_name(stmt.dest.reg));
  }
  return reads;
}

/// What a statement may write.
std::set<std::string> defined_names(const IrStatement& stmt) {
  std::set<std::string> names;
  if (stmt.op != IrOp::Switch && stmt.dest.kind == IrOperandKind::Register &&
      !stmt.dest.reg.empty()) {
    names.insert(tracked_name(stmt.dest.reg));
  }
  for (const std::string& name : stmt.call_writes) {
    names.insert(tracked_name(name));
  }
  if (writes_flags(stmt)) {
    names.insert(kFlags);
  }
  return names;
}

/// Whether the statement certainly replaces all of `name`. A call's `call_writes` are only
/// what it may write.
bool kills(const IrStatement& stmt, const std::string& name) {
  if (name == kFlags) {
    return writes_flags(stmt);
  }
  return stmt.op != IrOp::Switch && stmt.dest.kind == IrOperandKind::Register &&
         tracked_name(stmt.dest.reg) == name && !keeps_old_value(stmt);
}

/// A call or unmodelled statement whose effect on `name` the IR does not say.
bool hides_effect(const IrStatement& stmt, const std::string& name) {
  if (stmt.op == IrOp::Unsupported) {
    return true;
  }
  return stmt.op == IrOp::Call && stmt.call_writes.empty() && !defined_names(stmt).count(name);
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
  if (options.max_results == 0) {
    result.truncated = true;
    return result;
  }
  included.insert(seed);
  result.partial = seed_stmt.op == IrOp::Unsupported;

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
    enqueue_from_stmt(seed.block, seed.stmt, tracked_name(std::string(reg)));
  } else {
    auto names = collect_stmt_reads(seed_stmt, options.include_memory_deps);
    if (names.empty()) {
      names = defined_names(seed_stmt);
    }
    for (const std::string& name : names) {
      enqueue_from_stmt(seed.block, seed.stmt, name);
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
      if (hides_effect(stmt, item.reg)) {
        result.partial = true;
      }
      if (defined_names(stmt).count(item.reg) > 0) {
        included.insert({item.block, si});
        const bool last = kills(stmt, item.reg);
        for (const std::string& r : collect_stmt_reads(stmt, options.include_memory_deps)) {
          // When the scan goes on, it follows this register itself: queueing it again would
          // double the work at every partial write.
          if (last || r != item.reg) {
            enqueue_from_stmt(item.block, si, r);
          }
        }
        if (last) {
          killed = true;
          break;
        }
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
  result.target_register = std::string(reg);
  std::set<std::string> initial;
  if (!reg.empty()) {
    initial.insert(tracked_name(std::string(reg)));
  } else {
    initial = defined_names(seed_stmt);
    if (seed_stmt.dest.kind == IrOperandKind::Register) {
      result.target_register = seed_stmt.dest.reg;
    }
  }

  std::set<IrStmtRef> included;
  included.insert(seed);
  result.partial = seed_stmt.op == IrOp::Unsupported;
  if (options.max_results == 0) {
    result.truncated = true;
    return result;
  }
  if (initial.empty()) {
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

  for (const std::string& name : initial) {
    enqueue_after_stmt(seed.block, seed.stmt, name);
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
    for (std::size_t si = item.start_stmt; si < stmts.size(); ++si) {
      if (steps >= options.max_steps || included.size() >= options.max_results) {
        result.truncated = true;
        break;
      }
      ++steps;
      const auto idx = static_cast<std::uint32_t>(si);
      const IrStatement& stmt = stmts[si];
      const auto reads = collect_stmt_reads(stmt, options.include_memory_deps);
      if (hides_effect(stmt, item.reg)) {
        result.partial = true;
      }
      const bool uses = reads.count(item.reg) > 0;
      if (uses) {
        included.insert({item.block, idx});
        for (const std::string& def : defined_names(stmt)) {
          if (def != item.reg) {
            enqueue_after_stmt(item.block, idx, def);
          }
        }
      }
      // A statement that reads the value and writes the same register passes it on.
      if (kills(stmt, item.reg) && !uses) {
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
