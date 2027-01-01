#include "donkey/ir/deobfuscate.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "registers.h"

namespace donkey {
namespace {

bool is_flag_reader(IrOp op) noexcept {
  return op == IrOp::CondBranch || op == IrOp::CondAssign || op == IrOp::AddCarry ||
         op == IrOp::SubBorrow || op == IrOp::AddCarryFlags || op == IrOp::CondCompare ||
         op == IrOp::CondCompareAdd;
}

bool is_scalar_width(std::uint8_t w) noexcept {
  return w == 1 || w == 2 || w == 4 || w == 8;
}

bool flags_safe_to_rewrite(const IrBlock& block, std::size_t idx) {
  if (!block.statements[idx].writes_flags) {
    return true;
  }
  for (std::size_t j = idx + 1; j < block.statements.size(); ++j) {
    const IrStatement& s = block.statements[j];
    if (is_flag_reader(s.op)) {
      return false;
    }
    if (s.op == IrOp::Return) {
      return true;
    }
    if (s.op == IrOp::Branch || s.op == IrOp::Switch) {
      return true;
    }
    if (s.writes_flags && s.op != IrOp::Nop && s.op != IrOp::Unsupported) {
      return true;
    }
  }
  // Conservatively assume fallthrough could read flags when no writer or return follows.
  return false;
}

bool same_reg(const IrOperand& a, const IrOperand& b) {
  return a.kind == IrOperandKind::Register && b.kind == IrOperandKind::Register &&
         a.width == b.width && a.reg == b.reg;
}

bool same_operand(const IrOperand& a, const IrOperand& b) {
  if (a.kind != b.kind || a.width != b.width) {
    return false;
  }
  if (a.kind == IrOperandKind::Register) {
    return a.reg == b.reg;
  }
  if (a.kind == IrOperandKind::Constant) {
    return a.constant == b.constant;
  }
  return false;
}

bool is_const_value(const IrOperand& op, std::uint64_t val) {
  return op.kind == IrOperandKind::Constant && op.constant == val;
}

struct LocalDef {
  std::size_t stmt_index = 0;
  IrOp op = IrOp::Nop;
  std::uint8_t width = 0;
  IrOperand a;
  IrOperand b;
};

bool is_simple_def(const IrStatement& s) {
  return s.lane_width == 0 && s.merged_width == 0 && is_scalar_width(s.width) &&
         s.dest.kind == IrOperandKind::Register && !s.dest.reg.empty() &&
         (s.op == IrOp::Add || s.op == IrOp::Sub || s.op == IrOp::Mul || s.op == IrOp::And ||
          s.op == IrOp::Or || s.op == IrOp::Xor || s.op == IrOp::Shl);
}

void invalidate_dependents(std::map<std::string, LocalDef>& defs, std::string_view written_reg) {
  // `edi` and `rdi` are one register: a write to either stales what was read from the other.
  const std::string written = internal::register_family(std::string(written_reg));
  const auto same = [&written](const std::string& name) {
    return internal::register_family(name) == written;
  };
  for (auto it = defs.begin(); it != defs.end();) {
    const LocalDef& d = it->second;
    const bool uses_reg = (d.a.kind == IrOperandKind::Register && same(d.a.reg)) ||
                          (d.b.kind == IrOperandKind::Register && same(d.b.reg));
    if (same(it->first) || uses_reg) {
      it = defs.erase(it);
    } else {
      ++it;
    }
  }
}

bool matches_pair_op(const std::map<std::string, LocalDef>& defs, const IrOperand& op, IrOp kind,
                     std::uint8_t width, IrOperand& x, IrOperand& y) {
  if (op.kind != IrOperandKind::Register) {
    return false;
  }
  const auto it = defs.find(op.reg);
  if (it == defs.end() || it->second.op != kind || it->second.width != width) {
    return false;
  }
  x = it->second.a;
  y = it->second.b;
  return (x.kind == IrOperandKind::Register || x.kind == IrOperandKind::Constant) &&
         (y.kind == IrOperandKind::Register || y.kind == IrOperandKind::Constant);
}

bool same_unordered_pair(const IrOperand& x1, const IrOperand& y1, const IrOperand& x2,
                         const IrOperand& y2) {
  return (same_operand(x1, x2) && same_operand(y1, y2)) ||
         (same_operand(x1, y2) && same_operand(y1, x2));
}

bool matches_twice_and(const std::map<std::string, LocalDef>& defs, const IrOperand& op,
                       std::uint8_t width, IrOperand& x, IrOperand& y) {
  if (op.kind != IrOperandKind::Register) {
    return false;
  }
  const auto it = defs.find(op.reg);
  if (it == defs.end() || it->second.width != width) {
    return false;
  }
  if (it->second.op == IrOp::Shl && is_const_value(it->second.b, 1)) {
    return matches_pair_op(defs, it->second.a, IrOp::And, width, x, y);
  }
  if (it->second.op == IrOp::Mul) {
    if (is_const_value(it->second.b, 2)) {
      return matches_pair_op(defs, it->second.a, IrOp::And, width, x, y);
    }
    if (is_const_value(it->second.a, 2)) {
      return matches_pair_op(defs, it->second.b, IrOp::And, width, x, y);
    }
  }
  return false;
}

bool try_rewrite_identity(IrStatement& s) {
  if (s.lane_width != 0 || s.merged_width != 0 || !is_scalar_width(s.width) ||
      s.dest.kind != IrOperandKind::Register) {
    return false;
  }
  const IrOperand zero = IrOperand::constant_value(0, s.width);
  auto assign_to = [&](IrOperand rhs) {
    s.op = IrOp::Assign;
    s.a = std::move(rhs);
    s.b = IrOperand::none();
    s.c = IrOperand::none();
    return true;
  };

  switch (s.op) {
    case IrOp::Xor:
    case IrOp::Sub:
      if (same_reg(s.a, s.b)) {
        return assign_to(zero);
      }
      if (is_const_value(s.b, 0)) {
        return assign_to(s.a);
      }
      if (s.op == IrOp::Xor && is_const_value(s.a, 0)) {
        return assign_to(s.b);
      }
      return false;
    case IrOp::And:
      if (same_reg(s.a, s.b)) {
        return assign_to(s.a);
      }
      // The dropped operand must not be a memory read, which can fault.
      if ((is_const_value(s.a, 0) && s.b.kind != IrOperandKind::Memory) ||
          (is_const_value(s.b, 0) && s.a.kind != IrOperandKind::Memory)) {
        return assign_to(zero);
      }
      return false;
    case IrOp::Or:
      if (same_reg(s.a, s.b)) {
        return assign_to(s.a);
      }
      if (is_const_value(s.b, 0)) {
        return assign_to(s.a);
      }
      if (is_const_value(s.a, 0)) {
        return assign_to(s.b);
      }
      return false;
    case IrOp::Add:
      if (is_const_value(s.b, 0)) {
        return assign_to(s.a);
      }
      if (is_const_value(s.a, 0)) {
        return assign_to(s.b);
      }
      return false;
    case IrOp::Mul:
      if ((is_const_value(s.a, 0) && s.b.kind != IrOperandKind::Memory) ||
          (is_const_value(s.b, 0) && s.a.kind != IrOperandKind::Memory)) {
        return assign_to(zero);
      }
      if (is_const_value(s.b, 1)) {
        return assign_to(s.a);
      }
      if (is_const_value(s.a, 1)) {
        return assign_to(s.b);
      }
      return false;
    default:
      return false;
  }
}

bool try_rewrite_mba(IrStatement& s, const std::map<std::string, LocalDef>& defs) {
  if (s.lane_width != 0 || s.merged_width != 0 || !is_scalar_width(s.width) ||
      s.dest.kind != IrOperandKind::Register) {
    return false;
  }
  IrOperand x1, y1, x2, y2;
  if (s.op == IrOp::Add) {
    // (x ^ y) + 2*(x & y) -> x + y  (and commuted)
    if ((matches_pair_op(defs, s.a, IrOp::Xor, s.width, x1, y1) &&
         matches_twice_and(defs, s.b, s.width, x2, y2) && same_unordered_pair(x1, y1, x2, y2)) ||
        (matches_pair_op(defs, s.b, IrOp::Xor, s.width, x1, y1) &&
         matches_twice_and(defs, s.a, s.width, x2, y2) && same_unordered_pair(x1, y1, x2, y2))) {
      s.op = IrOp::Add;
      s.a = x1;
      s.b = y1;
      return true;
    }
    // (x | y) + (x & y) -> x + y  (and commuted)
    if ((matches_pair_op(defs, s.a, IrOp::Or, s.width, x1, y1) &&
         matches_pair_op(defs, s.b, IrOp::And, s.width, x2, y2) &&
         same_unordered_pair(x1, y1, x2, y2)) ||
        (matches_pair_op(defs, s.b, IrOp::Or, s.width, x1, y1) &&
         matches_pair_op(defs, s.a, IrOp::And, s.width, x2, y2) &&
         same_unordered_pair(x1, y1, x2, y2))) {
      s.op = IrOp::Add;
      s.a = x1;
      s.b = y1;
      return true;
    }
  } else if (s.op == IrOp::Sub) {
    // (x | y) - (x & y) -> x ^ y
    if (matches_pair_op(defs, s.a, IrOp::Or, s.width, x1, y1) &&
        matches_pair_op(defs, s.b, IrOp::And, s.width, x2, y2) &&
        same_unordered_pair(x1, y1, x2, y2)) {
      s.op = IrOp::Xor;
      s.a = x1;
      s.b = y1;
      return true;
    }
    // (x | y) - (x ^ y) -> x & y
    if (matches_pair_op(defs, s.a, IrOp::Or, s.width, x1, y1) &&
        matches_pair_op(defs, s.b, IrOp::Xor, s.width, x2, y2) &&
        same_unordered_pair(x1, y1, x2, y2)) {
      s.op = IrOp::And;
      s.a = x1;
      s.b = y1;
      return true;
    }
    // (x + y) - (x | y) -> x & y
    if (matches_pair_op(defs, s.a, IrOp::Add, s.width, x1, y1) &&
        matches_pair_op(defs, s.b, IrOp::Or, s.width, x2, y2) &&
        same_unordered_pair(x1, y1, x2, y2)) {
      s.op = IrOp::And;
      s.a = x1;
      s.b = y1;
      return true;
    }
    // (x + y) - (x & y) -> x | y
    if (matches_pair_op(defs, s.a, IrOp::Add, s.width, x1, y1) &&
        matches_pair_op(defs, s.b, IrOp::And, s.width, x2, y2) &&
        same_unordered_pair(x1, y1, x2, y2)) {
      s.op = IrOp::Or;
      s.a = x1;
      s.b = y1;
      return true;
    }
  }
  return false;
}

}  // namespace

MbaSimplifyStats simplify_mba_ir(IrFunction& fn, const MbaSimplifyOptions& options) {
  MbaSimplifyStats stats;
  for (std::size_t pass = 0; pass < options.max_passes; ++pass) {
    const std::size_t before = stats.rewrites;
    for (IrBlock& block : fn.blocks) {
      std::map<std::string, LocalDef> defs;
      for (std::size_t i = 0; i < block.statements.size(); ++i) {
        if (stats.rewrites >= options.max_rewrites) {
          return stats;
        }
        IrStatement& s = block.statements[i];
        // Note: check MBA against defs BEFORE invalidating s.dest.
        if (flags_safe_to_rewrite(block, i)) {
          if (try_rewrite_mba(s, defs)) {
            ++stats.rewrites;
            ++stats.mba_rewrites;
          } else if (try_rewrite_identity(s)) {
            ++stats.rewrites;
            ++stats.identity_rewrites;
          }
        }
        if (s.op == IrOp::Call || s.op == IrOp::Unsupported) {
          // Either can write registers that its destination does not name.
          defs.clear();
        } else if (s.dest.kind == IrOperandKind::Register && !s.dest.reg.empty()) {
          invalidate_dependents(defs, s.dest.reg);
          if (is_simple_def(s)) {
            // Do not record self-referential defs as stable expressions over their old inputs.
            const bool self_ref = (s.a.kind == IrOperandKind::Register && s.a.reg == s.dest.reg) ||
                                  (s.b.kind == IrOperandKind::Register && s.b.reg == s.dest.reg);
            if (!self_ref) {
              defs[s.dest.reg] = LocalDef{i, s.op, s.width, s.a, s.b};
            }
          }
        }
      }
    }
    if (stats.rewrites == before) {
      break;
    }
  }
  return stats;
}

}  // namespace donkey
