#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"
#include "donkey/core/result.h"
#include "donkey/ir/ir.h"

namespace donkey {

/// The summaries of the direct callees of one image (G21-T2): each callee's System V signature,
/// the registers it may change, and how many levels of calls lie below it. Summaries are computed
/// on first use and kept; a callee that cannot be resolved is remembered as such. The contents are
/// private; see lift.cpp.
class CallSummaryCache {
 public:
  CallSummaryCache();
  ~CallSummaryCache();
  CallSummaryCache(const CallSummaryCache&) = delete;
  CallSummaryCache& operator=(const CallSummaryCache&) = delete;

  /// The contents, defined in lift.cpp.
  struct Impl;

 private:
  friend class CallSummaryAccess;
  std::unique_ptr<Impl> impl_;
};

/// A callee's prototype from a type library (G22-T4), for a call through an import stub. Only
/// integer and pointer parameters and results are described; anything else has no prototype here.
struct CallPrototype {
  /// The width in bytes (1 to 8) of each fixed parameter, in order.
  std::vector<std::uint8_t> parameter_widths;
  /// The width of the result; 0 for void.
  std::uint8_t return_width = 0;
  /// Variadic: only the fixed parameters are passed as arguments.
  bool variadic = false;
  /// The library that declared it (`musl-libc 1.2.4`), printed with the call.
  std::string source;
};

struct LiftOptions {
  std::size_t max_statements = 200'000;
  std::size_t max_blocks = 20'000;
  /// The loaded file's bytes, to read constant data the code refers to: a variadic
  /// call's format string (G21-T4). Empty when the caller does not have them, and
  /// then such a call keeps its fixed arguments and stays Partial.
  std::span<const std::byte> file_bytes;
  /// Run run_ir_passes on the lifted function (the default). Tests set this to
  /// false to see the lifter's output and run the passes themselves.
  bool run_passes = true;
  /// Resolve a direct call to a function of the same image: its inferred integer signature gives
  /// the arguments and the result (G21). A callee's own calls are resolved the same way, bottom-up
  /// (G21-T2), up to the depth the interpreter runs.
  bool resolve_calls = true;
  /// The summaries of the callees, shared by the lifts of one image (G21-T2). One cache serves the
  /// lifts of one image and one analysis with the same max_statements and max_blocks, since a
  /// summary depends on them. The cache is not thread-safe: use it from one thread. Null: the lift
  /// makes its own cache for the duration of the call.
  std::shared_ptr<CallSummaryCache> call_summaries;
  /// Library prototypes by call target (an import stub's address), G22-T4. A direct call to one of
  /// them, on x86-64 System V, carries the prototype's arguments and result; it stays Partial.
  /// Shared, not copied, by the copies of these options the lift and its call summaries make.
  std::shared_ptr<const std::map<std::uint64_t, CallPrototype>> call_prototypes;
  /// The C++ RTTI of the image (G10-T3). When set, an indirect call through a vtable slot the IR
  /// proves is named (`name_vtable_calls`). Null: no virtual call is named.
  std::shared_ptr<const RttiInfo> rtti;
};

/// Names the indirect calls whose vtable slot the IR proves (G10-T3): a register that holds a
/// vtable pointer stored earlier in the function, plus a slot offset, or a value loaded from such
/// a slot. The method name is display-only (`IrStatement::virtual_call_name`); the call stays
/// indirect in the IR and nothing is rewritten. Only x86-64 and AArch64 are modelled (x86-32
/// passes arguments on the stack and is not named).
///
/// The tracking follows registers and stack cells through moves, constant arithmetic, `lea`,
/// loads and stores, joins the states of a block's predecessors, and gives up (no name) where a
/// value is not the same on every path. At a call it forgets the caller-saved registers and the
/// cells at or after each argument's address in the same frame root: a call is taken to write
/// only memory reachable from the pointers it is given.
void name_vtable_calls(IrFunction& function, const RttiInfo& rtti, Architecture architecture,
                       BinaryFormat format);

/// Lift one function's basic blocks into IR. The lifters model a documented
/// x86-64 and AArch64 subset; every other instruction or architecture becomes
/// an Unsupported statement/error and marks the function partial. They never
/// execute code and never invent behaviour they did not decode.
[[nodiscard]] Result<IrFunction> lift_function(const BinaryImage& image,
                                               const AnalysisResult& analysis,
                                               const Function& function,
                                               const LiftOptions& options = {});

}  // namespace donkey
