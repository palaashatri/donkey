#include "optimize.h"

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "registers.h"

namespace donkey::internal {
namespace {

bool is_temporary(const std::string& name) {
  return name.rfind("var_", 0) == 0;
}

/// Whether a statement of this kind writes its destination (CondAssign reads its old
/// value too, so it is not a plain write; see writes_plainly).
bool writes_destination(IrOp op) {
  switch (op) {
    case IrOp::Store:
    case IrOp::Switch:
    case IrOp::Compare:
    case IrOp::Test:
    case IrOp::CondCompare:
    case IrOp::CondCompareAdd:
    case IrOp::FCompare:
    case IrOp::Branch:
    case IrOp::CondBranch:
    case IrOp::Return:
    case IrOp::Call:
    case IrOp::Unsupported:
    case IrOp::Nop:
      return false;
    default:
      return true;
  }
}

/// A write that replaces the whole destination: not a conditional write.
bool writes_plainly(const IrStatement& statement) {
  return writes_destination(statement.op) && statement.op != IrOp::CondAssign;
}

/// Statements with no effect besides their destination, which cannot fault and do not
/// set flags. Only these are removed when nothing reads their destination.
bool is_pure(IrOp op) {
  switch (op) {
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
    case IrOp::Lea:
    case IrOp::CountTrailingZeros:
    case IrOp::CountLeadingZeros:
    case IrOp::PopCount:
    case IrOp::ByteSwap:
    case IrOp::FAdd:
    case IrOp::FSub:
    case IrOp::FMul:
    case IrOp::FDiv:
    case IrOp::FSqrt:
    case IrOp::FNeg:
    case IrOp::FAbs:
    case IrOp::IntToFloat:
    case IrOp::UIntToFloat:
    case IrOp::FloatExtend:
    case IrOp::FloatTruncate:
    case IrOp::FMulAdd:
    case IrOp::FMulSub:
    // Packed saturating arithmetic, the widening dword multiply and
    // compare-to-mask (G08-T2 remainder): like the other packed integer
    // arithmetic, a pure destination-only computation.
    case IrOp::SaturatingAddSigned:
    case IrOp::SaturatingAddUnsigned:
    case IrOp::SaturatingSubSigned:
    case IrOp::SaturatingSubUnsigned:
    case IrOp::MultiplyUnsignedDwords:
    case IrOp::CompareEqualMask:
    // Packed shifts and the pshufb byte shuffle (G08-T2 shifts slice):
    // like the other packed forms, pure destination-only computations.
    case IrOp::PackedShiftLeft:
    case IrOp::PackedShiftRightLogical:
    case IrOp::PackedShiftRightArithmetic:
    case IrOp::PackedByteShiftLeft:
    case IrOp::PackedByteShiftRightLogical:
    case IrOp::PackedShuffleBytes:
    // The high-multiply slice's forms (G08-T2 remainder): the high
    // multiplies, pmaddwd, the horizontal add/subtract pairs and the
    // and-not logical, all pure destination-only computations.
    case IrOp::AndNot:
    case IrOp::MultiplyHighSigned:
    case IrOp::MultiplyHighUnsigned:
    case IrOp::MultiplyAddAdjacent:
    case IrOp::PackedHorizontalAdd:
    case IrOp::PackedHorizontalSub:
    // Legacy SSE2 dword shuffle and low/high unpacks (G08-T2 shuffle slice):
    // pure destination-only computations.
    case IrOp::PackedShuffleDwords:
    case IrOp::PackedUnpackLow:
    case IrOp::PackedUnpackHigh:
    // Word shuffles, two-operand FP shuffles and scalar broadcasts (G08-T2 #102).
    case IrOp::PackedShuffleLowWords:
    case IrOp::PackedShuffleHighWords:
    case IrOp::PackedShuffleTwo:
    case IrOp::PackedBroadcast:
      return true;
    default:
      return false;
  }
}

/// The family a register operand writes or reads: rax for eax, and so on. Temporaries
/// keep their own name.
std::string family(const std::string& name) {
  return is_temporary(name) ? name : register_family(name);
}

/// Whether `name` is the high-half view of a vector register (`xmm0_hi` for
/// `xmm0`): the two 64-bit halves of one 128-bit cell (G08-T3 stage 2). The
/// interpreter's register file holds the cell whole, so the passes below
/// track the halves of a cell separately for width-8 accesses and together
/// for a width-16 access, which reads or writes both.
bool is_high_half_view(const std::string& name) {
  if (name.size() < 5 || name.compare(name.size() - 3, 3, "_hi") != 0 ||
      name.rfind("xmm", 0) != 0) {
    return false;
  }
  for (std::size_t i = 3; i + 3 < name.size(); ++i) {
    if (name[i] < '0' || name[i] > '9') {
      return false;
    }
  }
  return true;
}

/// The cell a register operand names: its low-half view (`xmm0` for both
/// `xmm0` and `xmm0_hi`).
std::string cell_of(const std::string& name) {
  return is_high_half_view(name) ? name.substr(0, name.size() - 3) : family(name);
}

/// The view names a register operand touches. At width 16 or 32 it touches
/// both 8-byte halves of its cell's low 128 bits (no 8-byte view names the
/// upper quarters, and a wide read of them is tracked through those two
/// views); narrower, only the view it spells. Every other width keeps the
/// single family name the passes have always used.
std::vector<std::string> touched_views(const IrOperand& operand) {
  if (operand.width == 16 || operand.width == 32) {
    const std::string cell = cell_of(operand.reg);
    return {cell, cell + "_hi"};
  }
  return {family(operand.reg)};
}

/// Calls every register and memory-base name the operand reads, and the selector and
/// the memory address of a store.
template <typename Visit>
void for_each_read_name(const IrStatement& statement, Visit&& visit) {
  for (const IrOperand* operand : {&statement.a, &statement.b, &statement.c}) {
    if (operand->kind == IrOperandKind::Register && !operand->reg.empty()) {
      for (const std::string& view : touched_views(*operand)) {
        visit(view);
      }
    } else if (operand->kind == IrOperandKind::Memory) {
      if (!operand->reg.empty()) visit(family(operand->reg));
      if (!operand->index.empty()) visit(family(operand->index));
    }
  }
  if (statement.dest.kind == IrOperandKind::Memory) {
    if (!statement.dest.reg.empty()) visit(family(statement.dest.reg));
    if (!statement.dest.index.empty()) visit(family(statement.dest.index));
  }
  if (statement.op == IrOp::Switch && statement.dest.kind == IrOperandKind::Register) {
    visit(family(statement.dest.reg));
  }
  if (statement.op == IrOp::CondAssign && statement.dest.kind == IrOperandKind::Register) {
    for (const std::string& view : touched_views(statement.dest)) {
      visit(view);  // the value kept when the condition fails
    }
  }
}

/// Whether `name` is an x86 high-byte subregister (`ah`, `bh`, `ch`, `dh`), whose reads and writes
/// address bits 8..15 rather than bit 0.
bool is_high_byte_x86_reg(const std::string& name) {
  return name == "ah" || name == "bh" || name == "ch" || name == "dh";
}

struct Copy {
  bool is_constant = false;
  std::string source;  // the register copied, when not a constant
  std::uint64_t constant = 0;
  std::uint8_t width = 8;
};

/// The facts of one block: a register that holds a copy of another or a constant.
using Copies = std::unordered_map<std::string, Copy>;

/// Forgets the copy facts a write to any of `written` views invalidates: a
/// fact held under a written view, or copied from one. A width-16 write
/// passes both halves of its cell, so a fact about either half is forgotten
/// (G08-T3 stage 2); a width-8 write passes only its own view, as before.
void forget(Copies& copies, const std::vector<std::string>& written) {
  for (auto it = copies.begin(); it != copies.end();) {
    const bool key_written = std::find(written.begin(), written.end(), it->first) != written.end();
    const bool source_written =
        !it->second.is_constant &&
        std::find(written.begin(), written.end(), it->second.source) != written.end();
    if (key_written || source_written) {
      it = copies.erase(it);
    } else {
      ++it;
    }
  }
}

void substitute(IrOperand& operand, const Copies& copies, bool allow_constant) {
  if (operand.kind != IrOperandKind::Register || operand.reg.empty() || operand.width == 0 ||
      operand.width > 8 || is_high_byte_x86_reg(operand.reg)) {
    return;  // copy facts are 4- or 8-byte low-half facts; never rewrite wide or high-byte views
  }
  const auto found = copies.find(family(operand.reg));
  if (found == copies.end() || operand.width > found->second.width) {
    return;
  }
  if (found->second.is_constant) {
    if (allow_constant) {
      const std::uint64_t masked =
          operand.width >= 8 ? found->second.constant
                             : (found->second.constant & ((1ULL << (operand.width * 8U)) - 1ULL));
      operand = IrOperand::constant_value(masked, operand.width);
    }
    return;
  }
  operand.reg = found->second.source;
}

/// Replaces the register bases and indexes of a memory operand by copies of them. A
/// constant or a 4-byte copy cannot take the place of a base or an index.
void substitute_address(IrOperand& operand, const Copies& copies) {
  if (operand.kind != IrOperandKind::Memory) {
    return;
  }
  if (!operand.reg.empty()) {
    const auto found = copies.find(family(operand.reg));
    if (found != copies.end() && !found->second.is_constant && found->second.width == 8) {
      operand.reg = found->second.source;
    }
  }
  if (!operand.index.empty()) {
    const auto found = copies.find(family(operand.index));
    if (found != copies.end() && !found->second.is_constant && found->second.width == 8) {
      operand.index = found->second.source;
    }
  }
}

}  // namespace

void propagate_copies(IrFunction& function) {
  for (IrBlock& block : function.blocks) {
    Copies copies;
    for (IrStatement& statement : block.statements) {
      substitute(statement.a, copies, true);
      substitute(statement.b, copies, true);
      substitute(statement.c, copies, true);
      if (statement.op == IrOp::Switch) {
        substitute(statement.dest, copies, false);  // the selector is read
      }
      substitute_address(statement.a, copies);
      substitute_address(statement.b, copies);
      substitute_address(statement.c, copies);
      substitute_address(statement.dest, copies);

      if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
        copies.clear();  // the callee or the unknown statement may write any register
        continue;
      }
      if (!writes_destination(statement.op) || statement.dest.kind != IrOperandKind::Register ||
          statement.dest.reg.empty()) {
        continue;
      }
      const std::string written = family(statement.dest.reg);
      forget(copies, touched_views(statement.dest));
      if (statement.op != IrOp::Assign || (statement.width != 4 && statement.width != 8) ||
          statement.dest.width != statement.width || is_high_byte_x86_reg(statement.dest.reg)) {
        continue;
      }
      if (statement.a.kind == IrOperandKind::Constant && statement.a.width == statement.width) {
        Copy fact;
        fact.is_constant = true;
        fact.constant = statement.a.constant;
        fact.width = statement.width;
        copies[written] = fact;
      } else if (statement.a.kind == IrOperandKind::Register &&
                 statement.a.width == statement.width && !statement.a.reg.empty() &&
                 !is_high_byte_x86_reg(statement.a.reg) && family(statement.a.reg) != written) {
        Copy fact;
        fact.source = family(statement.a.reg);
        fact.width = statement.width;
        copies[written] = fact;
      }
    }
  }
}

void remove_dead_temporaries(IrFunction& function) {
  bool changed = true;
  while (changed) {
    changed = false;
    std::unordered_map<std::string, std::size_t> reads;
    for (const IrBlock& block : function.blocks) {
      for (const IrStatement& statement : block.statements) {
        for_each_read_name(statement, [&reads](const std::string& name) {
          if (is_temporary(name)) ++reads[name];
        });
      }
    }
    for (IrBlock& block : function.blocks) {
      std::vector<IrStatement> kept;
      kept.reserve(block.statements.size());
      for (IrStatement& statement : block.statements) {
        const bool dead = is_pure(statement.op) && statement.dest.kind == IrOperandKind::Register &&
                          is_temporary(statement.dest.reg) && reads[statement.dest.reg] == 0;
        if (dead) {
          changed = true;
          continue;
        }
        kept.push_back(std::move(statement));
      }
      block.statements = std::move(kept);
    }
  }
}

namespace {

/// The register families live at a point: a set of names, or every register, which is
/// the case after a call or an unsupported statement (either may read any of them).
struct Live {
  bool all = false;
  std::set<std::string> names;

  bool contains(const std::string& name) const { return all || names.count(name) != 0; }
  void add(const std::string& name) { names.insert(name); }
  void remove(const std::string& name) { names.erase(name); }
  bool unite(const Live& other) {
    bool changed = false;
    if (other.all && !all) {
      all = true;
      changed = true;
    }
    for (const std::string& name : other.names) {
      changed = names.insert(name).second || changed;
    }
    return changed;
  }
  bool operator==(const Live& other) const { return all == other.all && names == other.names; }
};

/// The blocks a block can continue to, from its terminator and its fall-through.
std::vector<std::size_t> successors_of(const IrFunction& function, std::size_t index) {
  std::vector<std::size_t> out;
  const IrBlock& block = function.blocks[index];
  bool falls_through = true;
  if (!block.statements.empty()) {
    const IrStatement& last = block.statements.back();
    if (last.op == IrOp::Branch) {
      out.push_back(last.a.block);
      falls_through = false;
    } else if (last.op == IrOp::CondBranch) {
      out.push_back(last.b.block);
    } else if (last.op == IrOp::Switch) {
      out.push_back(last.a.block);
      for (const IrSwitchCase& switch_case : last.switch_cases) {
        out.push_back(switch_case.target_block);
      }
      falls_through = false;
    } else if (last.op == IrOp::Return) {
      falls_through = false;
    }
  }
  if (falls_through && index + 1 < function.blocks.size()) {
    out.push_back(index + 1);
  }
  return out;
}

/// Whether a statement writes a whole register family, so that the old value is gone.
bool kills_family(const IrStatement& statement) {
  return writes_plainly(statement) && statement.dest.kind == IrOperandKind::Register &&
         !statement.dest.reg.empty() && !is_temporary(statement.dest.reg) &&
         statement.dest.width >= 4;
}

/// The registers a return must keep: the stack pointer and the callee-saved registers,
/// whose values the caller depends on, as well as the value the return reads itself.
/// Writes to them stay, so an epilogue that restores them is not removed.
void add_return_obligations(Live& live) {
  static const char* const kNames[] = {
      // x86-64 (and x86-32 by family). rsi and rdi are callee-saved under the Windows x64 and
      // x86-32 conventions, and this pass does not know which convention applies, so their
      // writes stay too: keeping a dead write is safe, removing a restore the caller needs is not.
      "rsp",
      "rbp",
      "rbx",
      "rsi",
      "rdi",
      "r12",
      "r13",
      "r14",
      "r15",
      // AArch64: sp, the frame and link registers, and x19 to x28
      "sp",
      "x19",
      "x20",
      "x21",
      "x22",
      "x23",
      "x24",
      "x25",
      "x26",
      "x27",
      "x28",
      "x29",
      "x30",
  };
  for (const char* name : kNames) {
    live.add(name);
  }
}

/// Walks a block backward from its live-out set, and returns the live-in set. When
/// `dead` is given, it marks each pure register write whose family is not live after it.
Live walk_block(const IrBlock& block, Live live, std::vector<bool>* dead) {
  // A memory source can fault, so the statement that reads it stays. Lea only takes the address.
  const auto reads_memory = [](const IrStatement& statement) {
    // The canary register is unset unless the caller supplies it, so reading it can stop a run.
    const auto can_fail = [](const IrOperand& operand) {
      return operand.kind == IrOperandKind::Memory ||
             (operand.kind == IrOperandKind::Register && operand.reg == "__stack_chk_guard");
    };
    return statement.op != IrOp::Lea &&
           (can_fail(statement.a) || can_fail(statement.b) || can_fail(statement.c));
  };
  for (std::size_t i = block.statements.size(); i-- > 0;) {
    const IrStatement& statement = block.statements[i];
    if (statement.op == IrOp::Return && !statement.unreachable) {
      add_return_obligations(live);  // an unreachable return (G24-T3) reads nothing
    }
    if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
      live.all = true;  // the callee or the unknown statement may read any register
      continue;
    }
    if (dead != nullptr && is_pure(statement.op) && !reads_memory(statement) &&
        statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
        !is_temporary(statement.dest.reg)) {
      // Dead only when no view the write touches is live: a width-16 write
      // whose low half is read still provides that half (G08-T3 stage 2).
      bool any_live = false;
      for (const std::string& view : touched_views(statement.dest)) {
        any_live = any_live || live.contains(view);
      }
      if (!any_live) {
        (*dead)[i] = true;
        continue;  // a dead write reads nothing that is needed
      }
    }
    // A write that keeps the upper lane leaves part of the old value, so it kills nothing.
    if (kills_family(statement) && !statement.preserve_upper_lane) {
      // A width-16 write replaces the whole cell, so it kills both halves;
      // a narrower write kills only its own view, as before.
      for (const std::string& view : touched_views(statement.dest)) {
        live.remove(view);
      }
    }
    for_each_read_name(statement, [&live](const std::string& name) { live.add(name); });
  }
  return live;
}

/// One round of liveness and removal. Returns whether anything was removed.
bool remove_dead_register_writes_once(IrFunction& function) {
  const std::size_t count = function.blocks.size();
  std::vector<std::vector<std::size_t>> successors(count);
  for (std::size_t b = 0; b < count; ++b) {
    successors[b] = successors_of(function, b);
  }
  std::vector<Live> live_in(count);
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t b = count; b-- > 0;) {
      Live live_out;
      for (const std::size_t next : successors[b]) {
        live_out.unite(live_in[next]);
      }
      Live updated = walk_block(function.blocks[b], live_out, nullptr);
      if (!(updated == live_in[b])) {
        live_in[b] = updated;
        changed = true;
      }
    }
  }
  bool removed = false;
  for (std::size_t b = 0; b < count; ++b) {
    Live live_out;
    for (const std::size_t next : successors[b]) {
      live_out.unite(live_in[next]);
    }
    std::vector<bool> dead(function.blocks[b].statements.size(), false);
    walk_block(function.blocks[b], live_out, &dead);
    IrBlock& block = function.blocks[b];
    std::vector<IrStatement> kept;
    kept.reserve(block.statements.size());
    for (std::size_t i = 0; i < block.statements.size(); ++i) {
      if (dead[i]) {
        removed = true;
      } else {
        kept.push_back(std::move(block.statements[i]));
      }
    }
    block.statements = std::move(kept);
  }
  return removed;
}

}  // namespace

void remove_dead_register_writes(IrFunction& function) {
  // Removing a dead write can make the writes it read dead too, so repeat until stable.
  while (remove_dead_register_writes_once(function)) {
  }
}

namespace {

/// The live-in set of every block, by iteration to a fixed point over the successors.
std::vector<Live> live_in_sets(const IrFunction& function) {
  const std::size_t count = function.blocks.size();
  std::vector<std::vector<std::size_t>> successors(count);
  for (std::size_t b = 0; b < count; ++b) {
    successors[b] = successors_of(function, b);
  }
  std::vector<Live> live_in(count);
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t b = count; b-- > 0;) {
      Live live_out;
      for (const std::size_t next : successors[b]) {
        live_out.unite(live_in[next]);
      }
      Live updated = walk_block(function.blocks[b], live_out, nullptr);
      if (!(updated == live_in[b])) {
        live_in[b] = updated;
        changed = true;
      }
    }
  }
  return live_in;
}

/// The register family a plain register write names, when it is not a temporary.
bool is_named_register(const IrOperand& operand) {
  return operand.kind == IrOperandKind::Register && !operand.reg.empty() &&
         !is_temporary(operand.reg);
}

}  // namespace

void forward_compare_loads(IrFunction& function) {
  // A compiler without optimisation loads a counter into a register and compares the register:
  //   rax = *(u32 *)(rbp - 8); flags = (u32)rax >= *(u32 *)(rbp - 0x1c); if (...) goto exit;
  // The compare can read the memory itself, because nothing runs between the load and the
  // compare, so the register is not needed when the compare reads it and the register is dead
  // after the compare. The load is then removed. Only that shape is rewritten.
  const std::vector<Live> live_in = live_in_sets(function);
  const std::size_t count = function.blocks.size();
  for (std::size_t b = 0; b < count; ++b) {
    IrBlock& block = function.blocks[b];
    for (std::size_t i = 0; i + 1 < block.statements.size(); ++i) {
      const IrStatement& load = block.statements[i];
      const IrStatement& compare = block.statements[i + 1];
      if ((load.op != IrOp::Assign && load.op != IrOp::Load) || !is_named_register(load.dest) ||
          load.a.kind != IrOperandKind::Memory || load.dest.width != load.a.width ||
          load.dest.width >= 16 || compare.op != IrOp::Compare ||
          compare.a.kind != IrOperandKind::Register ||
          family(compare.a.reg) != family(load.dest.reg) || compare.a.width != load.dest.width) {
        continue;  // a width-16 load is not forwarded into a compare (G08-T3 stage 2)
      }
      const std::string name = family(load.dest.reg);
      if (compare.b.kind == IrOperandKind::Register && family(compare.b.reg) == name) {
        continue;  // the compare reads the register twice
      }
      // The register must be dead after the compare: live_out of the block, through the tail.
      Live live;
      for (const std::size_t next : successors_of(function, b)) {
        live.unite(live_in[next]);
      }
      IrBlock tail;
      tail.statements.assign(block.statements.begin() + static_cast<std::ptrdiff_t>(i + 2),
                             block.statements.end());
      if (walk_block(tail, live, nullptr).contains(name)) {
        continue;
      }
      block.statements[i + 1].a = load.a;
      block.statements.erase(block.statements.begin() + static_cast<std::ptrdiff_t>(i));
    }
  }
}

namespace {

/// Whether two memory operands name the same slot exactly.
bool same_slot(const IrOperand& a, const IrOperand& b) {
  return a.kind == b.kind && a.reg == b.reg && a.index == b.index && a.scale == b.scale &&
         a.constant == b.constant && a.width == b.width;
}

/// A frame slot whose value is the register `source`: stored from it, and neither the slot nor
/// the register has been written since.
struct SlotValue {
  IrOperand slot;
  std::string source;

  bool operator==(const SlotValue& other) const {
    return source == other.source && same_slot(slot, other.slot);
  }
};

/// Whether a write to `written` may change any byte of `slot`. The write is known not to
/// overlap only when both name the same base with no index, and their byte ranges are apart.
bool may_overlap(const IrOperand& written, const IrOperand& slot) {
  if (!written.index.empty() || !slot.index.empty() || written.reg.empty() ||
      family(written.reg) != family(slot.reg)) {
    return true;
  }
  const auto start_written = static_cast<std::int64_t>(written.constant);
  const auto start_slot = static_cast<std::int64_t>(slot.constant);
  return start_written < start_slot + static_cast<std::int64_t>(slot.width) &&
         start_slot < start_written + static_cast<std::int64_t>(written.width);
}

/// The slot values after one statement, given those before it. When `rewrite` is set, a load
/// of a slot that still holds a register becomes a copy of that register.
std::vector<SlotValue> transfer_slots(IrStatement& statement, std::vector<SlotValue> known,
                                      bool rewrite) {
  if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
    return {};  // the callee or the unknown statement may write any slot or register
  }
  if (rewrite && (statement.op == IrOp::Assign || statement.op == IrOp::Load) &&
      statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty() &&
      !is_temporary(statement.dest.reg) && !is_high_byte_x86_reg(statement.dest.reg) &&
      statement.a.kind == IrOperandKind::Memory && (statement.width == 4 || statement.width == 8) &&
      statement.dest.width == statement.width && statement.a.width == statement.width) {
    for (const SlotValue& value : known) {
      if (same_slot(value.slot, statement.a)) {
        if (family(value.source) != family(statement.dest.reg)) {
          statement.op = IrOp::Assign;
          statement.a = IrOperand::register_ref(value.source, statement.width);
        }
        break;
      }
    }
  }
  if (statement.op == IrOp::Store || statement.dest.kind == IrOperandKind::Memory) {
    const IrOperand& written = statement.op == IrOp::Store ? statement.a : statement.dest;
    known.erase(std::remove_if(known.begin(), known.end(),
                               [&written](const SlotValue& value) {
                                 return may_overlap(written, value.slot);
                               }),
                known.end());
  }
  if (writes_destination(statement.op) && statement.dest.kind == IrOperandKind::Register &&
      !statement.dest.reg.empty()) {
    // A width-16 write replaces both halves of its cell, so it forgets a
    // slot fact sourced from either half (G08-T3 stage 2); narrower writes
    // forget only their own view, as before.
    const std::vector<std::string> written = touched_views(statement.dest);
    const auto in_written = [&written](const std::string& name) {
      return std::find(written.begin(), written.end(), name) != written.end();
    };
    known.erase(
        std::remove_if(known.begin(), known.end(),
                       [&in_written](const SlotValue& value) {
                         return in_written(value.source) || in_written(family(value.slot.reg)) ||
                                (!value.slot.index.empty() && in_written(family(value.slot.index)));
                       }),
        known.end());
  }
  if (statement.op == IrOp::Store && statement.a.kind == IrOperandKind::Memory &&
      (statement.a.width == 4 || statement.a.width == 8) && statement.width == statement.a.width &&
      statement.b.kind == IrOperandKind::Register && statement.b.width == statement.a.width &&
      !statement.b.reg.empty() && !is_temporary(statement.b.reg) &&
      !is_high_byte_x86_reg(statement.b.reg)) {
    known.push_back(SlotValue{statement.a, family(statement.b.reg)});
  }
  return known;
}

/// The values held at a join: only those both sides agree on. No value means every value may
/// hold (top), so it constrains nothing.
std::optional<std::vector<SlotValue>> meet_values(const std::optional<std::vector<SlotValue>>& a,
                                                  const std::optional<std::vector<SlotValue>>& b) {
  if (!a) {
    return b;
  }
  if (!b) {
    return a;
  }
  std::vector<SlotValue> out;
  for (const SlotValue& value : *a) {
    if (std::find_if(b->begin(), b->end(),
                     [&value](const SlotValue& other) { return value == other; }) != b->end()) {
      out.push_back(value);
    }
  }
  return out;
}

}  // namespace

void forward_slot_copies(IrFunction& function) {
  // A value stored to a frame slot and loaded back before either changes is a copy of the
  // register it was stored from. The load becomes a register copy, which copy propagation then
  // carries into the accesses that follow, so an access through a spilled parameter reads that
  // parameter. Only an 8-byte store and an 8-byte load are forwarded.
  //
  // The store and the load may be in different blocks: the facts at a block's entry are the
  // intersection of those at its predecessors' exits, so a value is forwarded across a block
  // boundary only when every path to the load has the same slot value. A block not reached
  // from the entry has no facts.
  const std::size_t count = function.blocks.size();
  if (count == 0) {
    return;
  }
  std::vector<std::vector<std::size_t>> successors(count);
  std::vector<std::vector<std::size_t>> predecessors(count);
  for (std::size_t b = 0; b < count; ++b) {
    successors[b] = successors_of(function, b);
    for (const std::size_t next : successors[b]) {
      predecessors[next].push_back(b);
    }
  }

  using Values = std::optional<std::vector<SlotValue>>;  // no value: top
  std::vector<Values> in(count);
  std::vector<Values> out(count);
  in[0] = std::vector<SlotValue>{};

  std::vector<std::size_t> worklist = {0};
  std::vector<bool> queued(count, false);
  std::vector<bool> seen(count, false);
  queued[0] = true;
  while (!worklist.empty()) {
    const std::size_t block = worklist.back();
    worklist.pop_back();
    queued[block] = false;
    Values next;
    if (block == 0) {
      next = in[0];  // the entry's own values always hold
    }
    for (const std::size_t previous : predecessors[block]) {
      next = meet_values(next, out[previous]);
    }
    const bool entered = seen[block];
    seen[block] = true;
    if (entered && next == in[block]) {
      continue;
    }
    in[block] = next;
    Values next_out;
    if (next) {
      std::vector<SlotValue> values = *next;
      for (IrStatement& statement : function.blocks[block].statements) {
        values = transfer_slots(statement, std::move(values), false);
      }
      next_out = std::move(values);
    }
    if (entered && next_out == out[block]) {
      continue;
    }
    out[block] = std::move(next_out);
    for (const std::size_t successor : successors[block]) {
      if (!queued[successor]) {
        queued[successor] = true;
        worklist.push_back(successor);
      }
    }
  }

  for (std::size_t block = 0; block < count; ++block) {
    if (!in[block]) {
      continue;
    }
    std::vector<SlotValue> values = *in[block];
    for (IrStatement& statement : function.blocks[block].statements) {
      values = transfer_slots(statement, std::move(values), true);
    }
  }
}

}  // namespace donkey::internal
