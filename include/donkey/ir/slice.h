#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"
#include "donkey/ir/ir.h"

namespace donkey {

/// Reference to a single IR statement inside an `IrFunction`.
struct IrStmtRef {
  std::uint32_t block = 0;
  std::uint32_t stmt = 0;

  [[nodiscard]] bool operator==(const IrStmtRef& other) const noexcept {
    return block == other.block && stmt == other.stmt;
  }
  [[nodiscard]] bool operator<(const IrStmtRef& other) const noexcept {
    if (block != other.block) {
      return block < other.block;
    }
    return stmt < other.stmt;
  }
};

/// Resource bounds for bounded backward/forward IR register slicing.
struct IrSliceOptions {
  std::size_t max_steps = 4096;
  std::size_t max_results = 4096;
  /// When true, base/index registers of memory operands participate in def-use tracking.
  bool include_memory_deps = true;
};

/// Result of a bounded backward or forward register def-use slice over an `IrFunction`.
struct IrSliceResult {
  /// Unique statement references sorted by `(block, stmt)`.
  std::vector<IrStmtRef> statements;
  /// True if `max_steps` or `max_results` stopped traversal before reaching a fixed point.
  bool truncated = false;
  /// True if the slice crossed a call or an unmodelled instruction whose register effects the
  /// IR does not say, so statements may be missing or extra.
  bool partial = false;
  /// Initial register seeded into the slice (empty when seeded from all operands of `seed`).
  std::string target_register;
};

/// Computes a bounded backward def-use slice ending at `seed` over `fn` (#260 slice 2).
/// If `reg` is empty, seeds from every register read by `seed` (or `dest` for a register-writing
/// statement when it has no register reads).
[[nodiscard]] Result<IrSliceResult> backward_slice(const IrFunction& fn, IrStmtRef seed,
                                                   std::string_view reg = {},
                                                   const IrSliceOptions& options = {});

/// Computes a bounded forward def-use slice starting from `seed` over `fn` (#260 slice 2).
/// If `reg` is empty, seeds from `seed.dest.reg` when it is a register operand.
[[nodiscard]] Result<IrSliceResult> forward_slice(const IrFunction& fn, IrStmtRef seed,
                                                  std::string_view reg = {},
                                                  const IrSliceOptions& options = {});

}  // namespace donkey
