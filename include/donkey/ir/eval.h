#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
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

/// Byte-addressed memory for the IR interpreter: image sections (read-only
/// by default, or an opt-in writable copy) plus writable regions the caller
/// adds (stack, argument buffers, the stub heap). Any access outside a
/// region is an error, never an invented value. The image constructor copies
/// the file bytes, so a store to a writable image copy never touches the
/// caller's file span (G27-T2 copy-on-write over a flat copy; there is no
/// page tracking at these sizes).
class IrEvalMemory {
 public:
  IrEvalMemory() = default;
  /// Map the image's sections (file bytes; zero for no-file data). Sections
  /// are read-only unless `writable_image` is set, in which case stores land
  /// in this memory's copy and the file bytes are unchanged.
  IrEvalMemory(const BinaryImage& image, std::span<const std::byte> file,
               bool writable_image = false);

  /// Add a writable region at `base` holding `bytes`. Returns false if it
  /// overlaps an existing region.
  bool add_region(std::uint64_t base, std::vector<std::uint8_t> bytes, bool writable = true);
  /// Add the zero-filled stub heap of `size` bytes (G27-T2): deterministic
  /// lowest fit at or after the end of the highest existing region, aligned
  /// to 4 KiB, checked for overflow. Returns false when no such placement
  /// fits (or a heap already exists); `base` then stays untouched.
  bool add_heap_region(std::size_t size, std::uint64_t& base);
  /// Bump-allocate `size` bytes at `alignment` (a power of two) from the
  /// stub heap: free-less and deterministic, so successive allocations in
  /// one run never reuse an earlier address. Returns nullopt when there is
  /// no heap, the alignment is invalid, or the allocation would run past
  /// the heap end (which also sets `heap_exhausted()`; it never wraps into
  /// another region).
  [[nodiscard]] std::optional<std::uint64_t> allocate_heap(std::size_t size, std::size_t alignment);
  [[nodiscard]] bool has_heap() const;
  [[nodiscard]] std::uint64_t heap_base() const;
  [[nodiscard]] std::size_t heap_size() const;
  [[nodiscard]] std::size_t heap_used() const;
  [[nodiscard]] bool heap_exhausted() const;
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
  std::uint64_t heap_base_ = 0;
  std::size_t heap_size_ = 0;
  std::size_t heap_used_ = 0;
  bool heap_exhausted_ = false;
  bool has_heap_ = false;
};

enum class IrCallingConvention : std::uint8_t {
  SysV64,   ///< rdi, rsi, rdx, rcx, r8, r9, then the stack
  Win64,    ///< rcx, rdx, r8, r9, 32-byte shadow space, then the stack
  Aapcs64,  ///< x0-x7, then the stack
  Cdecl32,  ///< every argument on the stack
};

/// One register input (or one row of a register snapshot), named by any alias
/// (`eax` and `rax` are the same register at different widths).
struct IrRegisterValue {
  std::string name;
  std::uint64_t value = 0;
  /// Access width in bytes: 1, 2, 4 or 8. A 4-byte write zero-extends on
  /// x86-64 and AArch64; narrower writes merge into the register.
  std::uint8_t width = 8;
};

/// The width in bytes a preset of register `name` writes on `architecture`:
/// the sub-register spellings keep their own width, every other name is 8.
[[nodiscard]] std::uint8_t ir_preset_width(const std::string& name, Architecture architecture);

/// What an import hook (G27-T2) is told about one unresolved call, valid only
/// for the duration of the hook call. `target` is the called address, or the
/// GOT/IAT slot address for a call through a slot; `name` is that target's
/// name from `IrFunction::call_names` (empty when the lifter named none).
/// `arguments` are the call's argument operand values in ABI order — empty
/// when the lifter resolved no signature for the call, as for most unresolved
/// imports. `registers` is the canonical snapshot at the call (temporaries
/// excluded). `memory` is the run's own memory, nothing wider: a write
/// outside its regions fails instead of inventing bytes. `allocate` is the
/// run's free-less stub heap (see `IrEvalMemory::allocate_heap`); an
/// allocation past its end stops the run with `emulation.heap_exhausted`
/// after the hook returns, never a wrapped address.
struct IrImportHookContext {
  explicit IrImportHookContext(IrEvalMemory& hook_memory) : memory(hook_memory) {}

  std::uint64_t target = 0;
  std::string name;
  /// The target is an import (`IrFunction::import_call_targets`), not a function of the image
  /// that only shares its name.
  bool imported = false;
  std::vector<std::uint64_t> arguments;
  std::vector<IrRegisterValue> registers;
  IrEvalMemory& memory;
  /// Steps already charged to this run (including the call statement) and
  /// the budget they are charged against.
  std::size_t steps = 0;
  std::size_t max_steps = 0;
  std::function<std::optional<std::uint64_t>(std::size_t size, std::size_t alignment)> allocate;
};

/// What an import hook returns for one call: the value the call produces,
/// register writes to apply at the call (named and widened as presets are),
/// and the steps the hook's work charges to the same budget as statements,
/// library models and callee IR. The value goes to the call's destination,
/// or, for an unresolved call with none modelled, to the ABI return register
/// (`rax`/`eax`/`x0`); the register writes apply after it. Returning nullopt
/// declines the call: the hook has changed no register, and the call stops
/// as it would with no hook (`ir.eval_call`) unless it allocated past the
/// heap end.
struct IrImportHookResult {
  std::uint64_t return_value = 0;
  std::vector<IrRegisterValue> registers;
  std::size_t steps_used = 0;
};

/// A host-provided answer for one unresolved import call (G27-T2).
using IrImportHook = std::function<std::optional<IrImportHookResult>(const IrImportHookContext&)>;

struct IrEvalOptions {
  Architecture architecture = Architecture::X86_64;
  IrCallingConvention convention = IrCallingConvention::SysV64;
  /// The value a read of the stack-protector canary (`__stack_chk_guard`) gives; none makes the
  /// read fail with ir.eval_unsupported (G21-T8).
  std::optional<std::uint64_t> thread_canary;
  std::size_t max_steps = 1'000'000;
  std::uint64_t stack_top = 0x7fff'f000'0000ULL;
  std::size_t stack_size = 64 * 1024;
  /// Size of the stub heap a top-level run adds before executing (G27-T2):
  /// zero (the default, today's behaviour) adds none. A heap the caller
  /// already added to the memory is used as it is. Capped at 64 MiB.
  std::size_t heap_size = 0;
  /// The callee IR for a call to a function address, or null when the caller cannot provide it.
  /// A call with no callee, or nested deeper than the evaluator's call depth limit, fails with
  /// ir.eval_call. Set by the differential oracle (G21-T1).
  const std::function<const IrFunction*(std::uint64_t)>* callees = nullptr;
  /// Host-provided import hooks (G27-T2), tried only after the no-return
  /// check, a C library model and same-image callee IR, and only for a call
  /// none of those answered. A hook that declines (nullopt) leaves the call
  /// stopping with `ir.eval_call`, exactly as with no hook: no return value
  /// is ever invented for an unanswered call.
  const IrImportHook* import_hook = nullptr;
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
  HeapExhausted,
  Other,
};

/// A stable name for a stop: "returned", "step_limit", "unsupported",
/// "memory", "fault", "call", "no_return", "fell_off", "stack", "operand",
/// "heap_exhausted", "other".
[[nodiscard]] const char* ir_emulation_stop_name(IrEmulationStop stop) noexcept;

/// The condition-code bits of the machine (G27-T4, M3): the x86-64
/// `cf`/`zf`/`sf`/`of`/`pf` of an `rflags` value and the AArch64 NZCV bits,
/// carried together so a debugger stop's flag state can preset a run that
/// starts mid-function, before any compare in the IR executes. `nzcv` is the
/// four bits N=8, Z=4, C=2, V=1; on AArch64 a supplied `nzcv` is authoritative,
/// on x86 the named bits are (the machine derives the other representation,
/// so a value built either way reads the same). The outcome exports the bits
/// the machine holds at the stop, in both representations at once.
struct IrFlagBits {
  bool cf = false;
  bool zf = false;
  bool sf = false;
  bool of = false;
  bool pf = false;
  std::uint8_t nzcv = 0;
};

/// The canonical name the evaluator's own preset tables give `name` on this
/// architecture (`eax` -> `rax`, `w3` -> `x3`, `fp` -> `x29`), or nullopt when
/// the name is no presettable register there: an unknown name, a segment or
/// control register, `rip`/`pc`, and the always-zero `xzr`/`wzr`. G27-T4's
/// stop conversion (`debug/emulate_start.h`) canonicalizes a live target's
/// registers through this, so the conversion and the machine cannot disagree
/// about what a register's name means.
[[nodiscard]] std::optional<std::string> canonical_emulation_register(Architecture architecture,
                                                                      std::string_view name);

/// One contiguous run of changed bytes in a writable region.
struct IrMemoryWrite {
  std::uint64_t address = 0;
  std::vector<std::uint8_t> bytes;
};

/// Options for `emulate_ir`: today's evaluation options, plus register
/// presets applied after the ABI arguments (an explicit register wins), and
/// the caller-provided-stack mode in which no stack region is created, no
/// fake return address is written and no stack argument is placed.
///
/// G27-T4 (M3) adds a mid-function start and a flag preset, for emulation
/// from a debugger stop: `start_source_address` names the statement to start
/// at (a debugger stop's PC translated to this image), and `initial_flags`
/// is consulted by every condition until the first flag-setting statement
/// executes. The start is accepted only at a statement boundary of the
/// function: an address no statement starts at is refused
/// (`emulation.start_not_at_statement_boundary`), and so is one several
/// statements share (`emulation.ambiguous_start`), unless `start_block`
/// picks the one block that holds the start. `start_block` alone starts at
/// that block's first statement. Nested callee runs always start at their
/// own entry, whatever the top-level run's start was.
struct IrEmulationOptions {
  IrEvalOptions eval;
  std::vector<IrRegisterValue> initial_registers;
  bool caller_provided_stack = false;
  std::optional<IrFlagBits> initial_flags;
  std::optional<std::uint64_t> start_source_address;
  std::optional<std::size_t> start_block;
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
  /// The stub heap the run used, when it had one: its base (0 when none),
  /// its size, and how many bytes allocations bumped through it.
  std::uint64_t heap_base = 0;
  std::size_t heap_size = 0;
  std::size_t heap_used = 0;
  /// The machine's flag bits at the stop (G27-T4): the preset bits until a
  /// flag-setting statement runs, then that statement's bits. A run that
  /// never set flags and had no preset reads the machine's initial
  /// zero-compare state, exactly as its conditions would have read.
  IrFlagBits flags;
  /// The whole vector the run returned, when it returned one at width 16 or
  /// 32 (G08-T3 stage 4; `return_value` then holds its low 64 bits).
  IrWideValue wide_return_value;
  bool has_wide_return = false;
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

/// The largest stub heap one emulation run may add (G27-T2).
inline constexpr std::size_t kMaxEmulationHeapBytes = 64 * 1024 * 1024;

/// The emulation memory bounds (G27-T1, heap in G27-T2), checked from the image headers
/// before anything is copied: a section over 256 MiB is refused by name
/// (`emulation.section_too_large`; the memory builder would skip it
/// silently), a heap over 64 MiB is refused (`emulation.heap_too_large`), and the mapped total —
/// image sections plus `stack_size` plus `mapped_inputs` — over 512 MiB is refused
/// (`emulation.memory_too_large`).
[[nodiscard]] VoidResult emulation_memory_bounds(const BinaryImage& image, std::size_t stack_size,
                                                 std::size_t mapped_inputs,
                                                 std::size_t heap_size = 0);

}  // namespace donkey
