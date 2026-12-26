#pragma once

#include <cstddef>

#include "donkey/ir/ir.h"

namespace donkey {

/// Bounds for the verified algebraic / MBA simplification pass (#268 slice 3).
struct MbaSimplifyOptions {
  std::size_t max_passes = 8;
  std::size_t max_rewrites = 4096;
};

/// Rewrite counts produced by `simplify_mba_ir`.
struct MbaSimplifyStats {
  std::size_t rewrites = 0;
  std::size_t mba_rewrites = 0;
  std::size_t identity_rewrites = 0;
};

/// Applies semantics-preserving scalar integer identity and 2-term linear MBA simplifications
/// modulo `2^(8*width)` across each basic block of `fn`.
/// Respects flag liveness conservatively: a flag-writing statement is skipped if any flag-reading
/// statement may observe its flags before the next flag write or `Return` in the same block.
MbaSimplifyStats simplify_mba_ir(IrFunction& fn, const MbaSimplifyOptions& options = {});

}  // namespace donkey
