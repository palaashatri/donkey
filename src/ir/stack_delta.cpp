#include "donkey/ir/stack_delta.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "registers.h"

namespace donkey {
namespace {

/// What the dataflow knows at one point: the stack pointer's and the frame pointer's offsets
/// from the entry stack pointer. Empty means unknown.
struct State {
  std::optional<std::int64_t> stack;
  std::optional<std::int64_t> frame;

  bool operator==(const State& other) const { return stack == other.stack && frame == other.frame; }
};

/// The family of a register operand, or an empty string for any other operand.
std::string register_operand_family(const IrOperand& operand) {
  return operand.kind == IrOperandKind::Register ? internal::register_family(operand.reg)
                                                 : std::string();
}

std::optional<std::int64_t> add(std::optional<std::int64_t> value, std::uint64_t amount) {
  if (!value.has_value()) {
    return std::nullopt;
  }
  const std::int64_t delta = static_cast<std::int64_t>(amount);
  if ((delta > 0 && *value > std::numeric_limits<std::int64_t>::max() - delta) ||
      (delta < 0 && *value < std::numeric_limits<std::int64_t>::min() - delta)) {
    return std::nullopt;
  }
  return *value + delta;
}

std::optional<std::int64_t> subtract(std::optional<std::int64_t> value, std::uint64_t amount) {
  if (!value.has_value()) {
    return std::nullopt;
  }
  const std::int64_t delta = static_cast<std::int64_t>(amount);
  if ((delta > 0 && *value < std::numeric_limits<std::int64_t>::min() + delta) ||
      (delta < 0 && *value > std::numeric_limits<std::int64_t>::max() + delta)) {
    return std::nullopt;
  }
  return *value - delta;
}

/// The state after `statement`. A register write the transfer does not model makes that
/// register family unknown; everything else is left alone.
State transfer(State state, const IrStatement& statement, const std::string& stack_family,
               const std::string& frame_family) {
  if (statement.dest.kind != IrOperandKind::Register || statement.dest.reg.empty()) {
    return state;
  }
  const std::string family = internal::register_family(statement.dest.reg);
  const std::string source = register_operand_family(statement.a);
  const bool constant = statement.b.kind == IrOperandKind::Constant;
  // lea of a constant off a base register: lea rsp, [rsp - 8] is rsp = rsp - 8, and
  // lea rbp, [rsp + 8] is rbp = rsp + 8.
  const bool lea = statement.op == IrOp::Lea && statement.a.kind == IrOperandKind::Memory &&
                   statement.a.index.empty();
  const std::string lea_base = lea ? internal::register_family(statement.a.reg) : std::string();
  if (family == stack_family) {
    if (lea && lea_base == stack_family) {
      state.stack = add(state.stack, statement.a.constant);
    } else if (lea && lea_base == frame_family) {
      state.stack = add(state.frame, statement.a.constant);
    } else if (statement.op == IrOp::Add && source == stack_family && constant) {
      state.stack = add(state.stack, statement.b.constant);
    } else if (statement.op == IrOp::Sub && source == stack_family && constant) {
      state.stack = subtract(state.stack, statement.b.constant);
    } else if (statement.op == IrOp::Assign && source == stack_family) {
      // mov rsp, rsp is a no-op; keep the value.
    } else if (statement.op == IrOp::Assign && source == frame_family) {
      // leave: rsp = rbp.
      state.stack = state.frame;
    } else {
      state.stack = std::nullopt;
    }
  } else if (family == frame_family) {
    if (lea && lea_base == frame_family) {
      state.frame = add(state.frame, statement.a.constant);
    } else if (lea && lea_base == stack_family) {
      state.frame = add(state.stack, statement.a.constant);
    } else if (statement.op == IrOp::Assign && source == stack_family) {
      state.frame = state.stack;
    } else if (statement.op == IrOp::Add && source == frame_family && constant) {
      state.frame = add(state.frame, statement.b.constant);
    } else if (statement.op == IrOp::Sub && source == frame_family && constant) {
      state.frame = subtract(state.frame, statement.b.constant);
    } else {
      state.frame = std::nullopt;
    }
  }
  return state;
}

/// The blocks a block's last statement can continue into.
void successors_of(const IrFunction& function, std::size_t block, std::vector<std::uint32_t>& out) {
  out.clear();
  const std::size_t next = block + 1;
  const IrBlock& body = function.blocks[block];
  if (body.statements.empty()) {
    if (next < function.blocks.size()) {
      out.push_back(static_cast<std::uint32_t>(next));
    }
    return;
  }
  const IrStatement& last = body.statements.back();
  switch (last.op) {
    case IrOp::Return:
      return;
    case IrOp::Branch:
      out.push_back(last.a.block);
      return;
    case IrOp::CondBranch:
      out.push_back(last.b.block);
      if (next < function.blocks.size()) {
        out.push_back(static_cast<std::uint32_t>(next));
      }
      return;
    case IrOp::Switch:
      out.push_back(last.a.block);
      for (const IrSwitchCase& switch_case : last.switch_cases) {
        out.push_back(switch_case.target_block);
      }
      return;
    default:
      if (next < function.blocks.size()) {
        out.push_back(static_cast<std::uint32_t>(next));
      }
      return;
  }
}

}  // namespace

StackDeltas stack_deltas(const IrFunction& function, Architecture architecture) {
  StackDeltas result;
  std::string stack_family;
  std::string frame_family;
  switch (architecture) {
    case Architecture::X86:
      stack_family = "rsp";  // esp is the same family
      frame_family = "rbp";  // ebp too
      result.return_address_size = 4;
      break;
    case Architecture::X86_64:
      stack_family = "rsp";
      frame_family = "rbp";
      result.return_address_size = 8;
      break;
    case Architecture::AArch64:
      stack_family = "sp";
      frame_family = "x29";
      result.return_address_size = 0;
      break;
    default:
      // No stack model for this architecture: no entries, and not complete.
      result.blocks.resize(function.blocks.size());
      result.frame_pointer.resize(function.blocks.size());
      for (std::size_t block = 0; block < function.blocks.size(); ++block) {
        result.blocks[block].resize(function.blocks[block].statements.size());
        result.frame_pointer[block].resize(function.blocks[block].statements.size());
      }
      return result;
  }

  const std::size_t count = function.blocks.size();
  result.blocks.resize(count);
  result.frame_pointer.resize(count);
  for (std::size_t block = 0; block < count; ++block) {
    result.blocks[block].resize(function.blocks[block].statements.size());
    result.frame_pointer[block].resize(function.blocks[block].statements.size());
    for (StackDelta& delta : result.blocks[block]) {
      // A statement no dataflow reached keeps this sentinel address, so the address
      // lookups never return its empty offsets.
      delta.address = ~std::uint64_t{0};
    }
  }

  std::vector<State> entry(count);
  std::vector<bool> reached(count, false);
  std::vector<bool> queued(count, false);
  std::deque<std::size_t> work;
  if (count != 0) {
    reached[0] = true;
    entry[0] = State{std::int64_t{0}, std::nullopt};
    work.push_back(0);
    queued[0] = true;
  }

  std::vector<std::uint32_t> successors;
  while (!work.empty()) {
    const std::size_t block = work.front();
    work.pop_front();
    queued[block] = false;
    State state = entry[block];
    for (std::size_t index = 0; index < function.blocks[block].statements.size(); ++index) {
      const IrStatement& statement = function.blocks[block].statements[index];
      StackDelta& delta = result.blocks[block][index];
      delta.address = statement.source_address;
      delta.before = state.stack;
      delta.call = statement.op == IrOp::Call;
      result.frame_pointer[block][index] = state.frame;
      state = transfer(state, statement, stack_family, frame_family);
      delta.after = state.stack;
    }
    successors_of(function, block, successors);
    for (const std::uint32_t successor : successors) {
      if (successor >= count) {
        continue;  // a target outside the function: the graph is partial
      }
      State joined;
      if (reached[successor]) {
        const State& previous = entry[successor];
        joined.stack = previous.stack.has_value() && previous.stack == state.stack ? previous.stack
                                                                                   : std::nullopt;
        joined.frame = previous.frame.has_value() && previous.frame == state.frame ? previous.frame
                                                                                   : std::nullopt;
        if (joined == previous) {
          continue;
        }
      } else {
        joined = state;
        reached[successor] = true;
      }
      entry[successor] = joined;
      if (!queued[successor]) {
        work.push_back(successor);
        queued[successor] = true;
      }
    }
  }

  // Complete when every reachable statement's offset is known on both sides. Unreachable
  // blocks keep empty entries and do not count.
  result.complete = true;
  for (std::size_t block = 0; block < count && result.complete; ++block) {
    if (!reached[block]) {
      continue;
    }
    for (const StackDelta& delta : result.blocks[block]) {
      if (!delta.before.has_value() || !delta.after.has_value()) {
        result.complete = false;
        break;
      }
    }
  }
  return result;
}

const StackDelta* StackDeltas::statement(std::uint32_t block, std::size_t index) const {
  if (block >= blocks.size() || index >= blocks[block].size()) {
    return nullptr;
  }
  return &blocks[block][index];
}

std::optional<std::int64_t> StackDeltas::before_instruction(std::uint64_t address) const {
  for (const auto& block : blocks) {
    for (const StackDelta& delta : block) {
      if (delta.address == address) {
        // The first statement of the instruction: later ones (the store of a push) start
        // from a different offset.
        return delta.before;
      }
    }
  }
  return std::nullopt;
}

std::optional<std::int64_t> StackDeltas::after_instruction(std::uint64_t address) const {
  std::optional<std::int64_t> found;
  for (const auto& block : blocks) {
    for (const StackDelta& delta : block) {
      if (delta.address == address) {
        found = delta.after;
      }
    }
  }
  return found;
}

std::optional<std::int64_t> StackDeltas::callee_entry(std::uint64_t address) const {
  for (const auto& block : blocks) {
    for (const StackDelta& delta : block) {
      if (delta.address == address && delta.call && delta.before.has_value()) {
        return subtract(delta.before, static_cast<std::uint64_t>(return_address_size));
      }
    }
  }
  return std::nullopt;
}

}  // namespace donkey
