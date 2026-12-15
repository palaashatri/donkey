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

/// A 16-byte value as its two 64-bit halves (G08-T3 stage 1): `low` is the
/// first eight bytes in memory (little-endian, as both x86-64 ABIs are).
struct IrWideValue {
  std::uint64_t low = 0;
  std::uint64_t high = 0;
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
  /// Bytes of the region that starts at `base` (for checking stores).
  [[nodiscard]] const std::vector<std::uint8_t>* region(std::uint64_t base) const;

  /// One mapped region, as enumerated by `regions()`.
  struct RegionInfo {
    std::uint64_t base = 0;
    std::size_t size = 0;
    bool writable = false;
  };
  /// Every mapped region, in the order it was added. The enumeration the
  /// emulation layer diffs before and after a run (G27-T1, M2).
  [[nodiscard]] std::vector<RegionInfo> regions() const;
  /// The total number of mapped bytes over every region.
  [[nodiscard]] std::size_t mapped_bytes() const;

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
};

/// Run a lifted function on concrete integer arguments under the
/// architecture's register-aliasing rules (x86-64 32-bit writes zero-extend,
/// 8/16-bit writes merge; AArch64 w-register writes zero-extend; xzr/wzr read
/// zero). This is a test oracle for the lifter: calls, unsupported statements
/// and step-limit overruns stop with an error (`ir.eval_call`,
/// `ir.eval_unsupported`, `ir.eval_step_limit`), and a memory access outside
/// the mapped regions is `ir.eval_memory`. `emulate_ir` below runs the same
/// machine for a user; this entry point keeps its original behaviour exactly.
[[nodiscard]] Result<IrEvalResult> evaluate_ir(const IrFunction& function,
                                               std::span<const std::uint64_t> arguments,
                                               IrEvalMemory& memory,
                                               const IrEvalOptions& options = {});

/// One register input (or one row of a register snapshot), named by any alias
/// (`eax` and `rax` are the same register at different widths).
struct IrRegisterValue {
  std::string name;
  std::uint64_t value = 0;
  /// Access width in bytes: 1, 2, 4 or 8. A 4-byte write zero-extends on
  /// x86-64 and AArch64; narrower writes merge into the register.
  std::uint8_t width = 8;
};

/// How an emulation run stopped. `Returned` is the only stop that produced a
/// value; every other stop carries the `ir.eval_*` code that produced it.
enum class IrEmulationStop : std::uint8_t {
  Returned,
  StepLimit,
  Unsupported,
  Memory,
  Fault,
  Call,
  NoReturn,
  FellOff,
  Stack,
  Operand,
  Other,
};

/// A stable name for a stop: "returned", "step_limit", "unsupported",
/// "memory", "fault", "call", "no_return", "fell_off", "stack", "operand",
/// "other".
[[nodiscard]] const char* ir_emulation_stop_name(IrEmulationStop stop) noexcept;

/// One contiguous run of changed bytes in a writable region.
struct IrMemoryWrite {
  std::uint64_t address = 0;
  std::vector<std::uint8_t> bytes;
};

/// Options for `emulate_ir`: today's evaluation options, plus register
/// presets applied after the ABI arguments (an explicit register wins), and
/// the caller-provided-stack mode in which no stack region is created, no
/// fake return address is written and no stack argument is placed.
struct IrEmulationOptions {
  IrEvalOptions eval;
  std::vector<IrRegisterValue> initial_registers;
  bool caller_provided_stack = false;
};

/// The outcome of one emulation run, returned or stopped. A stop during the
/// run is a value, never an invented register or memory value: `code` and
/// `message` say why it stopped, `registers` is the canonical snapshot at the
/// stop (sorted by name, `var_*` temporaries excluded, width 8), and
/// `memory_writes` lists the changed bytes of the writable regions (at most
/// 64 KiB in total; `memory_writes_truncated` says when more changed).
/// `source_address`, `block` and `statement` locate the stop (on a return,
/// the return statement).
struct IrEmulationOutcome {
  IrEmulationStop stop = IrEmulationStop::Other;
  std::string code;
  std::string message;
  std::optional<std::uint64_t> return_value;
  std::size_t steps = 0;
  std::vector<IrRegisterValue> registers;
  std::vector<IrMemoryWrite> memory_writes;
  bool memory_writes_truncated = false;
  std::uint64_t source_address = 0;
  std::size_t block = 0;
  std::size_t statement = 0;
};

/// Emulate one lifted function over a copy of the image's bytes (G27-T1):
/// the same verified-IR interpreter `evaluate_ir` runs, with named register
/// presets and a read-back of the final registers and memory changes. It
/// never executes native code. Positional `arguments` are placed exactly as
/// `evaluate_ir` places them, then `initial_registers` are applied.
///
/// Precondition failures — an unknown register, two presets of one canonical
/// register (`rax` and `eax` together), a width outside 1/2/4/8, a preset of
/// `__stack_chk_guard`, or, with a caller-provided stack, more arguments than
/// the argument registers hold — are `Result` errors before anything runs. A
/// stop during the run (an unmodelled operation, the step limit, memory
/// outside the regions, a call with no callee or model) is an outcome value.
///
/// This does not verify `function`; a caller that lifts untrusted code should
/// pass `verify_ir` first, as the CLI does.
[[nodiscard]] Result<IrEmulationOutcome> emulate_ir(const IrFunction& function,
                                                    std::span<const std::uint64_t> arguments,
                                                    IrEvalMemory& memory,
                                                    const IrEmulationOptions& options = {});

/// The emulation memory bounds (G27-T1), checked from the image headers
/// before anything is copied: a section over 256 MiB is refused by name
/// (`emulation.section_too_large`; the memory builder would skip it
/// silently), and the mapped total — image sections plus `stack_size` plus
/// `mapped_inputs` — over 512 MiB is refused (`emulation.memory_too_large`).
[[nodiscard]] VoidResult emulation_memory_bounds(const BinaryImage& image, std::size_t stack_size,
                                                 std::size_t mapped_inputs);

}  // namespace donkey
