#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"
#include "donkey/ir/ir.h"

namespace donkey {

/// A 32-byte value as its four 64-bit quarters (G08-T3 stages 1 and 4):
/// `low` is the first eight bytes in memory (little-endian, as both x86-64
/// ABIs are), `high` the next eight, and `upper_low`/`upper_high` bytes
/// 16-23 and 24-31 of a 256-bit value. A 16-byte value uses `low` and
/// `high` (its upper quarters are zero). The interpreter's register file
/// holds such a value whole (stage 2); an 8-byte read of a vector register
/// sees one quarter (`xmm0` the low, `xmm0_hi` the second).
struct IrWideValue {
  std::uint64_t low = 0;
  std::uint64_t high = 0;
  std::uint64_t upper_low = 0;
  std::uint64_t upper_high = 0;
};

/// Byte-addressed memory for the IR interpreter: read-only image sections
/// plus writable regions the caller adds (stack, argument buffers). Any
/// access outside a region is an error, never an invented value.
class IrEvalMemory {
 public:
  IrEvalMemory() = default;
  /// Map the image's sections read-only (file bytes; zero for no-file data).
  IrEvalMemory(const BinaryImage& image, std::span<const std::byte> file);

  /// Add a writable region at `base` holding `bytes`. Returns false if it
  /// overlaps an existing region.
  bool add_region(std::uint64_t base, std::vector<std::uint8_t> bytes, bool writable = true);
  [[nodiscard]] bool read(std::uint64_t address, std::size_t size, std::uint64_t& value) const;
  [[nodiscard]] bool write(std::uint64_t address, std::size_t size, std::uint64_t value);
  /// A whole 16-byte access (G08-T3 stage 1): every byte must lie in one
  /// mapped region, exactly as for an 8-byte access.
  [[nodiscard]] bool read_wide(std::uint64_t address, IrWideValue& value) const;
  [[nodiscard]] bool write_wide(std::uint64_t address, IrWideValue value);
  /// A whole 32-byte access (G08-T3 stage 4): every byte must lie in one
  /// mapped region, exactly as for a 16-byte access.
  [[nodiscard]] bool read_wide32(std::uint64_t address, IrWideValue& value) const;
  [[nodiscard]] bool write_wide32(std::uint64_t address, IrWideValue value);
  /// Bytes of the region that starts at `base` (for checking stores).
  [[nodiscard]] const std::vector<std::uint8_t>* region(std::uint64_t base) const;

 private:
  struct Region {
    std::uint64_t base = 0;
    std::vector<std::uint8_t> bytes;
    bool writable = false;
  };
  const Region* find(std::uint64_t address, std::size_t size) const;
  std::vector<Region> regions_;
};

enum class IrCallingConvention : std::uint8_t {
  SysV64,   ///< rdi, rsi, rdx, rcx, r8, r9, then the stack
  Win64,    ///< rcx, rdx, r8, r9, 32-byte shadow space, then the stack
  Aapcs64,  ///< x0-x7, then the stack
  Cdecl32,  ///< every argument on the stack
};

struct IrEvalOptions {
  Architecture architecture = Architecture::X86_64;
  IrCallingConvention convention = IrCallingConvention::SysV64;
  /// The value a read of the stack-protector canary (`__stack_chk_guard`) gives; none makes the
  /// read fail with ir.eval_unsupported (G21-T8).
  std::optional<std::uint64_t> thread_canary;
  std::size_t max_steps = 1'000'000;
  std::uint64_t stack_top = 0x7fff'f000'0000ULL;
  std::size_t stack_size = 64 * 1024;
  /// The callee IR for a call to a function address, or null when the caller cannot provide it.
  /// A call with no callee, or nested deeper than the evaluator's call depth limit, fails with
  /// ir.eval_call. Set by the differential oracle (G21-T1).
  const std::function<const IrFunction*(std::uint64_t)>* callees = nullptr;
  /// Internal: the depth of this evaluation below the top-level call, and the stack pointer a
  /// nested call starts from (the caller's stack pointer minus a return address).
  unsigned call_depth = 0;
  std::uint64_t call_stack_pointer = 0;
};

struct IrEvalResult {
  std::uint64_t return_value = 0;
  std::size_t steps = 0;
  /// The whole vector result when the function returns at width 16 or 32
  /// (G08-T3 stage 4; `return_value` then holds its low 64 bits). The upper
  /// quarters are zero for a 16-byte result.
  IrWideValue wide_return_value;
  bool has_wide_return = false;
};

/// Run a lifted function on concrete arguments under the
/// architecture's register-aliasing rules (x86-64 32-bit writes zero-extend,
/// 8/16-bit writes merge; AArch64 w-register writes zero-extend; xzr/wzr read
/// zero). This is a test oracle for the lifter, not an emulator: calls,
/// unsupported statements and step-limit overruns stop with an error
/// (`ir.eval_call`, `ir.eval_unsupported`, `ir.eval_step_limit`), and a
/// memory access outside the mapped regions is `ir.eval_memory`. When the
/// function names its parameters, `arguments` holds one 64-bit chunk per
/// 8 bytes of each parameter in order, so a 16-byte vector parameter takes
/// two chunks and a 32-byte one four (G08-T3 stage 4); chunks past the end
/// of the span seed zero. A vector result comes back whole in
/// `IrEvalResult::wide_return_value`.
[[nodiscard]] Result<IrEvalResult> evaluate_ir(const IrFunction& function,
                                               std::span<const std::uint64_t> arguments,
                                               IrEvalMemory& memory,
                                               const IrEvalOptions& options = {});

}  // namespace donkey
