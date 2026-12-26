// Virtual call-site naming (G10-T3). A call through a vtable slot is named when the IR proves
// the slot: a register holds a vtable pointer that was stored earlier in the function (the
// compiler writes it in a constructor inlined into the caller, or into a stack object), and the
// slot offset is added to it; or a register holds a value loaded from such a slot. The name is
// display-only: the call stays indirect and no statement is rewritten.
//
// The tracking is a forward dataflow over the blocks. A value is a small set of alternatives
// (a constant, the address of a memory cell, or a value loaded from a vtable slot), so a branch
// that leaves one of two objects in a pointer still resolves both slots. States are joined at
// block entries: an entry that differs between predecessors is unknown. Nothing is guessed: an
// address that is not known on every path gives no name.
//
// The one model assumption is at calls: a call is taken to write only memory reachable from the
// pointers it is given. Its caller-saved registers are forgotten, and so are the cells at or
// after an argument's address in the same frame root (the reach of an object of unknown extent).
// Unknown argument registers are not arguments of the model (a register the tracker lost could
// hold any address, but nothing proves it does).

#include "donkey/ir/lift.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/rtti.h"
#include "donkey/ir/ir.h"
#include "lift_internal.h"
#include "registers.h"

namespace donkey {
namespace {

/// A memory location the tracker follows: a frame slot of a register (its family, and the
/// displacement from it), or an absolute address (an empty base, the address as the offset).
struct Cell {
  std::string base;
  std::int64_t offset = 0;

  bool operator==(const Cell&) const = default;
  bool operator<(const Cell& other) const {
    if (base != other.base) {
      return base < other.base;
    }
    return offset < other.offset;
  }
};

/// One known value of a register or a cell.
struct Atom {
  enum class Kind : std::uint8_t {
    Constant,     ///< a 64-bit value (`number`)
    CellAddress,  ///< the address of `cell`
    Slot,         ///< the value loaded from the vtable slot at `number`
  };
  Kind kind = Kind::Constant;
  std::uint64_t number = 0;
  Cell cell;

  bool operator==(const Atom&) const = default;
};

/// The alternatives a value may have, sorted and without duplicates. Empty is unknown.
using Value = std::vector<Atom>;

/// Beyond this many alternatives a value is unknown: the name would list a crowd.
constexpr std::size_t kMaxAlternatives = 4;

bool atom_less(const Atom& a, const Atom& b) {
  if (a.kind != b.kind) {
    return a.kind < b.kind;
  }
  if (a.number != b.number) {
    return a.number < b.number;
  }
  return a.cell < b.cell;
}

void normalize(Value& value) {
  std::sort(value.begin(), value.end(), atom_less);
  value.erase(std::unique(value.begin(), value.end()), value.end());
  if (value.size() > kMaxAlternatives) {
    value.clear();
  }
}

Value joined(const Value& a, const Value& b) {
  Value out = a;
  out.insert(out.end(), b.begin(), b.end());
  normalize(out);
  return out;
}

Value atom(Atom::Kind kind, std::uint64_t number) {
  Atom a;
  a.kind = kind;
  a.number = number;
  return Value{a};
}

Value cell_address(Cell cell) {
  Atom a;
  a.kind = Atom::Kind::CellAddress;
  a.cell = std::move(cell);
  return Value{a};
}

/// The state of the tracker at one point: the value of each register family and of each cell.
struct State {
  std::map<std::string, Value> registers;
  std::map<Cell, Value> cells;

  bool operator==(const State&) const = default;
};

State joined_state(const State& a, const State& b) {
  State out;
  for (const auto& [key, value] : a.registers) {
    const auto other = b.registers.find(key);
    if (other == b.registers.end()) {
      continue;  // unknown on the other path
    }
    Value merged = joined(value, other->second);
    if (!merged.empty()) {
      out.registers.emplace(key, std::move(merged));
    }
  }
  for (const auto& [key, value] : a.cells) {
    const auto other = b.cells.find(key);
    if (other == b.cells.end()) {
      continue;
    }
    Value merged = joined(value, other->second);
    if (!merged.empty()) {
      out.cells.emplace(key, std::move(merged));
    }
  }
  return out;
}

std::string family(const std::string& name) {
  return internal::register_family(name);
}

std::uint8_t pointer_width(Architecture architecture) {
  return architecture == Architecture::X86 ? 4 : 8;
}

/// The integer argument registers of the ABI, in order.
std::vector<std::string> argument_registers(Architecture architecture, BinaryFormat format) {
  if (architecture == Architecture::AArch64) {
    return {"x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7"};
  }
  if (architecture == Architecture::X86_64) {
    if (format == BinaryFormat::Pe) {
      return {"rcx", "rdx", "r8", "r9"};  // Microsoft x64
    }
    return {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};  // System V
  }
  return {};  // x86-32 passes arguments on the stack
}

const std::set<std::string>& caller_saved(Architecture architecture) {
  static const std::set<std::string> aapcs64 = internal::aapcs64_caller_saved_families();
  static const std::set<std::string> sysv = internal::sysv_caller_saved_families();
  static const std::set<std::string> empty;
  if (architecture == Architecture::AArch64) {
    return aapcs64;
  }
  if (architecture == Architecture::X86_64) {
    return sysv;
  }
  return empty;
}

/// The value of a register or constant operand.
Value operand_value(const IrOperand& operand, const State& state) {
  if (operand.kind == IrOperandKind::Register) {
    const auto found = state.registers.find(family(operand.reg));
    return found == state.registers.end() ? Value{} : found->second;
  }
  if (operand.kind == IrOperandKind::Constant) {
    return atom(Atom::Kind::Constant, operand.constant);
  }
  return {};
}

/// Adds a signed offset delta to a cell offset without signed overflow. Returns nothing when the
/// sum falls outside `int64_t`, leaving the cell address unknown instead of wrapping.
std::optional<std::int64_t> checked_add_i64(std::int64_t base, std::int64_t delta) noexcept {
  if ((delta > 0 && base > std::numeric_limits<std::int64_t>::max() - delta) ||
      (delta < 0 && base < std::numeric_limits<std::int64_t>::min() - delta)) {
    return std::nullopt;
  }
  return base + delta;
}

/// The addresses a memory operand names, as Constant (absolute) or CellAddress atoms.
Value address_value(const IrOperand& operand, const State& state) {
  if (operand.kind != IrOperandKind::Memory) {
    return {};
  }
  Value base;
  if (operand.reg.empty()) {
    base = atom(Atom::Kind::Constant, operand.constant);
  } else {
    const auto found = state.registers.find(family(operand.reg));
    if (found == state.registers.end()) {
      // A register of unknown value: the operand is a cell of that register. The cell is
      // forgotten whenever the register is written, so two accesses with the same register and
      // displacement name the same location.
      base = cell_address(Cell{family(operand.reg), static_cast<std::int64_t>(operand.constant)});
    } else {
      for (const Atom& a : found->second) {
        switch (a.kind) {
          case Atom::Kind::Constant:
            base.push_back(Atom{Atom::Kind::Constant, a.number + operand.constant, {}});
            break;
          case Atom::Kind::CellAddress: {
            const auto offset =
                checked_add_i64(a.cell.offset, static_cast<std::int64_t>(operand.constant));
            if (!offset) {
              return {};
            }
            base.push_back(Atom{Atom::Kind::CellAddress, 0, Cell{a.cell.base, *offset}});
            break;
          }
          case Atom::Kind::Slot:
            // A vtable entry's value is a function pointer; nothing is proved about what lies
            // at an offset from it.
            break;
        }
      }
      normalize(base);
    }
  }
  if (!operand.index.empty()) {
    const auto index = state.registers.find(family(operand.index));
    if (index == state.registers.end()) {
      return {};
    }
    Value scaled;
    for (const Atom& i : index->second) {
      if (i.kind != Atom::Kind::Constant) {
        return {};
      }
      const std::uint64_t step_u = i.number * static_cast<std::uint64_t>(operand.scale);
      const auto step_i = static_cast<std::int64_t>(step_u);
      const auto scale_i = static_cast<std::int64_t>(operand.scale);
      const bool scale_fits_i64 =
          scale_i == 0 || (scale_i > 0 && step_i / scale_i == static_cast<std::int64_t>(i.number));
      for (const Atom& a : base) {
        if (a.kind == Atom::Kind::Constant) {
          scaled.push_back(Atom{Atom::Kind::Constant, a.number + step_u, {}});
        } else if (a.kind == Atom::Kind::CellAddress) {
          if (!scale_fits_i64) {
            return {};
          }
          const auto offset = checked_add_i64(a.cell.offset, step_i);
          if (!offset) {
            return {};
          }
          scaled.push_back(Atom{Atom::Kind::CellAddress, 0, Cell{a.cell.base, *offset}});
        }
      }
    }
    normalize(scaled);
    return scaled;
  }
  normalize(base);
  return base;
}

}  // namespace

void name_vtable_calls(IrFunction& function, const RttiInfo& rtti, Architecture architecture,
                       BinaryFormat format) {
  if (architecture != Architecture::X86_64 && architecture != Architecture::AArch64) {
    // The argument registers and the caller-saved set are modelled for these two only; naming a
    // call on x86-32, where arguments are on the stack, would be a guess.
    return;
  }
  const std::size_t count = function.blocks.size();
  if (count == 0) {
    return;
  }
  const std::uint8_t width = pointer_width(architecture);
  const std::vector<std::string> argument_register_names = argument_registers(architecture, format);
  const std::set<std::string>& clobbered = caller_saved(architecture);

  // A slot address looked up once per function: the RTTI of a large image is long, and a
  // function reads only a few constant addresses.
  std::map<std::uint64_t, std::string> slot_names;

  auto name_of_slot = [&](std::uint64_t address) -> const std::string* {
    const auto [entry, inserted] = slot_names.try_emplace(address);
    if (inserted) {
      if (const auto match = find_rtti_slot(rtti, address)) {
        entry->second = rtti_slot_name(*match->cls, match->group, match->slot);
      }
    }
    return entry->second.empty() ? nullptr : &entry->second;
  };

  auto forget_rooted_at = [](State& state, const std::string& base) {
    for (auto it = state.cells.begin(); it != state.cells.end();) {
      it = it->first.base == base ? state.cells.erase(it) : std::next(it);
    }
  };

  auto set_register = [&](State& state, const std::string& name, Value value) {
    const std::string base = family(name);
    state.registers.erase(base);
    forget_rooted_at(state, base);
    if (!value.empty()) {
      state.registers.emplace(base, std::move(value));
    }
  };

  auto store = [&](State& state, const IrOperand& address, const Value& value, bool full_width) {
    const Value where = address_value(address, state);
    if (where.empty()) {
      // A store to an address the tracker does not know: any cell may have changed.
      state.cells.clear();
      return;
    }
    // Only a single known address writes a known value: with several candidates the store went
    // to one of them, and which is not known, so none keeps the value.
    const bool singleton = where.size() == 1;
    for (const Atom& a : where) {
      std::optional<Cell> cell;
      if (a.kind == Atom::Kind::CellAddress) {
        cell = a.cell;
      } else if (a.kind == Atom::Kind::Constant) {
        cell = Cell{"", static_cast<std::int64_t>(a.number)};
      }
      if (!cell) {
        continue;
      }
      state.cells.erase(*cell);
      if (singleton && full_width && !value.empty()) {
        state.cells.emplace(*cell, value);
      }
    }
  };

  auto load = [&](const State& state, const IrOperand& address, bool full_width) {
    if (!full_width) {
      return Value{};
    }
    const Value where = address_value(address, state);
    Value out;
    for (const Atom& a : where) {
      if (a.kind == Atom::Kind::Constant) {
        // A tracked cell is a fact about this address and wins over the static vtable name: a
        // store may have overwritten the slot (with another pointer, or junk).
        const auto cell = state.cells.find(Cell{"", static_cast<std::int64_t>(a.number)});
        if (cell != state.cells.end()) {
          out.insert(out.end(), cell->second.begin(), cell->second.end());
          continue;
        }
        if (name_of_slot(a.number) != nullptr) {
          out.push_back(Atom{Atom::Kind::Slot, a.number, {}});
          continue;
        }
        return Value{};
      } else if (a.kind == Atom::Kind::CellAddress) {
        const auto cell = state.cells.find(a.cell);
        if (cell == state.cells.end()) {
          return Value{};
        }
        out.insert(out.end(), cell->second.begin(), cell->second.end());
      } else {
        return Value{};
      }
    }
    normalize(out);
    return out;
  };

  auto shifted = [](const Value& value, std::uint64_t amount, bool subtract) {
    Value out;
    const std::uint64_t delta_u = subtract ? (std::uint64_t{0} - amount) : amount;
    const bool delta_i_valid = !(
        subtract && amount == static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::min()));
    const auto delta_i = static_cast<std::int64_t>(delta_u);
    for (const Atom& a : value) {
      if (a.kind == Atom::Kind::Constant) {
        out.push_back(Atom{Atom::Kind::Constant, a.number + delta_u, {}});
      } else if (a.kind == Atom::Kind::CellAddress) {
        if (!delta_i_valid) {
          return Value{};
        }
        const auto offset = checked_add_i64(a.cell.offset, delta_i);
        if (!offset) {
          return Value{};
        }
        out.push_back(Atom{Atom::Kind::CellAddress, 0, Cell{a.cell.base, *offset}});
      }
      // A slot's value is a function pointer: its arithmetic is not known.
    }
    normalize(out);
    return out;
  };

  auto method_names = [&](const IrOperand& target, const State& state) {
    std::vector<std::string> names;
    // A name is proven only when every alternative is a named slot: a value that is a slot on
    // one path and something else on another names nothing.
    const auto collect = [&](const Value& alternatives, bool addresses) {
      if (alternatives.empty()) {
        return false;
      }
      for (const Atom& a : alternatives) {
        if (addresses ? a.kind != Atom::Kind::Constant : a.kind != Atom::Kind::Slot) {
          return false;
        }
        const std::string* name = name_of_slot(a.number);
        if (name == nullptr) {
          return false;
        }
        names.push_back(*name);
      }
      return true;
    };
    bool proven = false;
    if (target.kind == IrOperandKind::Register) {
      proven = collect(operand_value(target, state), false);
    } else if (target.kind == IrOperandKind::Memory) {
      proven = collect(address_value(target, state), true);
    }
    if (!proven) {
      return std::string();
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    std::string joined_names;
    for (const std::string& name : names) {
      joined_names += (joined_names.empty() ? "" : " | ") + name;
    }
    return joined_names;
  };

  auto full_width = [width](const IrOperand& operand) {
    return operand.width == 0 || operand.width == width;
  };

  // One statement. `annotate` writes the proven method names into the call; without it this is
  // the dataflow's transfer only.
  auto transfer = [&](IrStatement& statement, State& state, bool annotate) {
    switch (statement.op) {
      case IrOp::Call: {
        if (annotate) {
          statement.virtual_call_name = method_names(statement.a, state);
        }
        // The cells reachable from an argument may be written by the callee: the argument's own
        // cell and every later cell of the same frame root (an object of unknown extent).
        auto forget_argument = [&](const Value& value) {
          for (const Atom& a : value) {
            std::string base;
            std::int64_t offset = 0;
            if (a.kind == Atom::Kind::CellAddress) {
              base = a.cell.base;
              offset = a.cell.offset;
            } else if (a.kind == Atom::Kind::Constant) {
              // An absolute address: a cell stored through a constant operand has this key.
              base.clear();
              offset = static_cast<std::int64_t>(a.number);
            } else {
              continue;
            }
            for (auto it = state.cells.begin(); it != state.cells.end();) {
              it = it->first.base == base && it->first.offset >= offset ? state.cells.erase(it)
                                                                        : std::next(it);
            }
          }
        };
        for (const std::string& name : argument_register_names) {
          const auto found = state.registers.find(name);
          if (found != state.registers.end()) {
            forget_argument(found->second);
          }
        }
        for (const IrOperand& argument : statement.call_arguments) {
          if (argument.kind == IrOperandKind::Register) {
            const auto found = state.registers.find(family(argument.reg));
            if (found != state.registers.end()) {
              forget_argument(found->second);
            }
          } else if (argument.kind == IrOperandKind::Memory) {
            forget_argument(address_value(argument, state));
          }
        }
        for (const std::string& name : clobbered) {
          state.registers.erase(name);
          forget_rooted_at(state, name);
        }
        return;
      }
      case IrOp::Assign: {
        if (statement.dest.kind != IrOperandKind::Register) {
          return;
        }
        // A register move can read memory (`rax = *(u64 *)(rcx)` is an Assign with a memory
        // operand, not only a Load).
        const Value source = statement.a.kind == IrOperandKind::Memory
                                 ? load(state, statement.a, full_width(statement.a))
                                 : operand_value(statement.a, state);
        set_register(state, statement.dest.reg, source);
        return;
      }
      case IrOp::Lea: {
        if (statement.dest.kind != IrOperandKind::Register) {
          return;
        }
        if (statement.a.kind != IrOperandKind::Memory) {
          set_register(state, statement.dest.reg, {});
          return;
        }
        set_register(state, statement.dest.reg, address_value(statement.a, state));
        return;
      }
      case IrOp::Add:
      case IrOp::Sub: {
        if (statement.dest.kind != IrOperandKind::Register ||
            statement.b.kind != IrOperandKind::Constant) {
          if (statement.dest.kind == IrOperandKind::Register) {
            set_register(state, statement.dest.reg, {});
          }
          return;
        }
        Value source = operand_value(statement.a, state);
        if (source.empty() && statement.a.kind == IrOperandKind::Register) {
          // A register of unknown value plus a constant: an address computed from it. Two
          // accesses with the same register and displacement then name the same cell, and a
          // write to the register forgets them.
          source = cell_address(Cell{family(statement.a.reg), 0});
        }
        const Value result = shifted(source, statement.b.constant, statement.op == IrOp::Sub);
        if (result.empty()) {
          // The pointer is lost, so a later callee could write its cells unseen: forget them now.
          for (const Atom& a : source) {
            if (a.kind == Atom::Kind::CellAddress) {
              forget_rooted_at(state, a.cell.base);
            }
          }
        }
        set_register(state, statement.dest.reg, result);
        return;
      }
      case IrOp::Load: {
        if (statement.dest.kind != IrOperandKind::Register) {
          return;
        }
        set_register(state, statement.dest.reg, load(state, statement.a, full_width(statement.a)));
        return;
      }
      case IrOp::Store: {
        if (statement.b.kind == IrOperandKind::Register ||
            statement.b.kind == IrOperandKind::Constant) {
          store(state, statement.a, operand_value(statement.b, state), full_width(statement.a));
        } else {
          store(state, statement.a, {}, false);
        }
        return;
      }
      default: {
        // Anything else: a register it writes is unknown afterwards, and a memory operand it
        // writes may hold anything. An Unsupported statement may do more than its operands show.
        if (statement.op == IrOp::Unsupported) {
          state.cells.clear();
        }
        if (statement.dest.kind == IrOperandKind::Register) {
          set_register(state, statement.dest.reg, {});
        } else if (statement.dest.kind == IrOperandKind::Memory) {
          store(state, statement.dest, {}, false);
        }
        return;
      }
    }
  };

  // Forward dataflow: the state at each block's entry.
  std::vector<std::optional<State>> entry(count);
  entry[0] = State{};
  std::vector<std::size_t> worklist{0};
  std::size_t steps = 0;
  const std::size_t max_steps = count * 64 + 1024;
  while (!worklist.empty() && steps < max_steps) {
    ++steps;
    const std::size_t block = worklist.back();
    worklist.pop_back();
    if (!entry[block].has_value()) {
      continue;
    }
    State state = *entry[block];
    for (IrStatement& statement : function.blocks[block].statements) {
      transfer(statement, state, false);
    }
    std::vector<std::size_t> successors;
    if (function.blocks[block].statements.empty()) {
      successors.push_back(block + 1);
    } else {
      const IrStatement& terminator = function.blocks[block].statements.back();
      if (terminator.op == IrOp::Branch) {
        successors.push_back(terminator.a.block);
      } else if (terminator.op == IrOp::CondBranch) {
        successors.push_back(terminator.b.block);
        successors.push_back(block + 1);
      } else if (terminator.op == IrOp::Switch) {
        for (const IrSwitchCase& item : terminator.switch_cases) {
          successors.push_back(item.target_block);
        }
        successors.push_back(terminator.a.block);
      }
    }
    for (const std::size_t successor : successors) {
      if (successor >= count) {
        continue;
      }
      if (!entry[successor].has_value()) {
        entry[successor] = state;
        worklist.push_back(successor);
      } else {
        State merged = joined_state(*entry[successor], state);
        if (!(merged == *entry[successor])) {
          entry[successor] = std::move(merged);
          worklist.push_back(successor);
        }
      }
    }
  }

  // The converged states name the calls. A run that did not converge proves nothing about the
  // paths it did not follow, so it names nothing.
  if (!worklist.empty()) {
    return;
  }
  for (std::size_t block = 0; block < count; ++block) {
    if (!entry[block].has_value()) {
      continue;
    }
    State state = *entry[block];
    for (IrStatement& statement : function.blocks[block].statements) {
      transfer(statement, state, true);
    }
  }
}

}  // namespace donkey
