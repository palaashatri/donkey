#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/ir/ir.h"

namespace donkey {

/// The stack pointer's offset, in bytes, from its value at function entry, at one statement
/// (G24-T6). On x86 the entry value points at the return address, so `push rbp` has an offset
/// of -8 after it; on AArch64 there is no return address on the stack.
struct StackDelta {
  /// The machine instruction the statement came from (0 for a synthesized statement).
  std::uint64_t address = 0;
  /// The offset before the statement runs, and after it. Empty when unknown: a join of two
  /// different offsets, a write the transfer does not model, or an unreachable block.
  std::optional<std::int64_t> before;
  std::optional<std::int64_t> after;
  /// The statement is a call. `StackDeltas::callee_entry` gives the offset at its callee's
  /// entry, which subtracts the return address x86 pushes.
  bool call = false;
};

/// Per-statement stack pointer offsets of one function, and the frame pointer's offset from
/// the entry stack pointer, computed by a forward dataflow over the blocks.
struct StackDeltas {
  /// One entry per block, per statement, in IrFunction order.
  std::vector<std::vector<StackDelta>> blocks;
  /// The frame pointer's offset from the entry stack pointer before each statement (empty
  /// when unknown), in the same shape as `blocks`. After `push rbp; mov rbp, rsp` it is -8.
  std::vector<std::vector<std::optional<std::int64_t>>> frame_pointer;
  /// The bytes a call pushes on this architecture: 8 on x86-64, 4 on x86-32, 0 on AArch64.
  std::uint8_t return_address_size = 0;
  /// True when every reachable statement has a known stack pointer offset before and after
  /// it. Unreachable blocks do not count against it.
  bool complete = false;

  [[nodiscard]] const StackDelta* statement(std::uint32_t block, std::size_t index) const;
  /// The offset at the start of the instruction at `address`: the `before` of the first
  /// statement that came from it. Empty when the address is not in the function.
  [[nodiscard]] std::optional<std::int64_t> before_instruction(std::uint64_t address) const;
  /// The offset after the last statement of the instruction at `address`.
  [[nodiscard]] std::optional<std::int64_t> after_instruction(std::uint64_t address) const;
  /// The stack pointer at the callee's entry of the call at `address`, when the call's offset
  /// is known: x86 pushes the return address, AArch64 pushes nothing.
  [[nodiscard]] std::optional<std::int64_t> callee_entry(std::uint64_t address) const;
};

/// Compute the stack pointer offsets of `function`. `architecture` selects the stack and frame
/// pointer families (`rsp`/`rbp` on x86, `sp`/`x29` on AArch64) and the return address size. A
/// function of another architecture gets no entries and `complete` false.
[[nodiscard]] StackDeltas stack_deltas(const IrFunction& function, Architecture architecture);

}  // namespace donkey
