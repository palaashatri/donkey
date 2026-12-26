#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"
#include "donkey/debug/debug.h"
#include "donkey/ir/eval.h"
#include "donkey/ir/ir.h"

namespace donkey::debug {

/// The largest live-stack copy one stop capture may take (G27-T4): the same
/// 16 MiB ceiling as the emulation stack size. A capture is a bounded copy
/// read out of the stopped target; it is never the target's own memory.
inline constexpr std::size_t kMaxStopStackCaptureBytes = 16 * 1024 * 1024;
/// The largest total size of explicit extra live-memory captures per stop (#118).
inline constexpr std::size_t kMaxStopExtraCaptureBytes = 16 * 1024 * 1024;
/// The maximum number of explicit extra live-memory capture ranges per stop (#118).
inline constexpr std::size_t kMaxStopExtraCaptureRegions = 64;

/// One explicit live-memory range to copy out of a stopped target (#118).
struct StopMemoryCaptureRequest {
  std::uint64_t address = 0;
  std::size_t size = 0;
};

/// One copied live-memory range captured from a stopped target (#118).
struct StopCapturedMemory {
  std::uint64_t address = 0;
  std::vector<std::uint8_t> bytes;
};

/// One synthetic caller-supplied region mapped into emulation memory (#118).
struct StopMappedRegion {
  std::uint64_t address = 0;
  std::vector<std::uint8_t> bytes;
  bool writable = true;
};

/// What one debugger stop contributes to an emulation run (G27-T4): the
/// canonicalized register presets and flag bits, the PC translated to this
/// image's addresses, the registers that were refused as presets (named, in
/// the order the adapter reported them: segment registers, the wrong
/// architecture's flag register, and any name the evaluator's preset tables
/// do not know), and a bounded copy of the stack range around the stack
/// pointer, read from the live target while it stayed stopped. Nothing here
/// was written to the target, and the target was not resumed to take it.
struct StopEmulationCapture {
  AddressTranslator translator;
  std::uint64_t runtime_pc = 0;
  /// `runtime_pc` through `AddressTranslator::runtime_to_static`. When the
  /// translator carries no range (`size == 0`) it is the runtime PC itself;
  /// `pc_translated` is then true by definition.
  std::uint64_t static_pc = 0;
  bool pc_translated = true;
  std::vector<IrRegisterValue> registers;
  std::optional<IrFlagBits> flags;
  std::vector<std::string> refused_registers;
  std::optional<std::uint64_t> stack_pointer;
  std::uint64_t stack_base = 0;
  std::vector<std::uint8_t> stack_bytes;
  bool has_stack = false;
  std::vector<StopCapturedMemory> extra_memory;
};

/// Capture one stopped target's registers, flags and stack range for
/// emulation. The adapter must be stopped (`emulation.target_not_stopped`
/// otherwise); registers come from `read_registers` and the stack from
/// `read_memory` -- both reads, on a target that stays stopped throughout.
/// `stack_capture_bytes` (0 to `kMaxStopStackCaptureBytes`) is the range
/// around the stack pointer to copy: half below it, half above, grown
/// outward from the stack pointer in chunks of at most 256 bytes (a refused
/// chunk is retried halved, down to 8 bytes) and trimmed to the contiguous
/// readable run that contains the stack pointer, because a native adapter
/// refuses a read that touches an unreadable page. A stop with no PC
/// register, no stack pointer when a
/// stack is wanted, or an unreadable chunk at the stack pointer is refused
/// by name before anything is emulated; segment and unknown registers are
/// not preset but are named in `refused_registers`, never silently dropped.
[[nodiscard]] Result<StopEmulationCapture> capture_emulation_from_stop(
    DebugAdapter& adapter, Architecture architecture, std::size_t stack_capture_bytes = 64 * 1024,
    std::span<const StopMemoryCaptureRequest> extra_captures = {});

/// How `emulate_from_stop` runs: the evaluation knobs of `emulate_ir` that a
/// stop start needs, plus the capture size. The convention is the caller's
/// to derive from the image, as the CLI does for `emulate`.
struct EmulateFromStopOptions {
  IrCallingConvention convention = IrCallingConvention::SysV64;
  std::size_t max_steps = 1'000'000;
  std::size_t stack_capture_bytes = 64 * 1024;
  std::size_t heap_size = 0;
  bool writable_image = false;
  std::optional<std::uint64_t> thread_canary;
  const std::function<const IrFunction*(std::uint64_t)>* callees = nullptr;
  const IrImportHook* import_hook = nullptr;
  std::vector<StopMemoryCaptureRequest> extra_memory_captures;
  std::vector<StopMappedRegion> extra_maps;
};

/// One emulation run from a debugger stop: the capture it started from, its
/// outcome, and whether it ran in the runtime address space (a non-zero
/// ASLR delta with no absolute in-image operand, memory built at runtime
/// bases -- G27-T0 plan M6).
struct EmulateFromStopResult {
  StopEmulationCapture capture;
  IrEmulationOutcome outcome;
  bool ran_in_runtime_space = false;
};

/// Emulate `function` starting from a stopped target's live state (G27-T4):
/// capture the stop, then run `emulate_ir` over a copy of the image bytes
/// plus the captured stack, preset with the stop's registers and flags and
/// started at the stop's PC as a statement boundary. The target is only
/// read -- never written and never resumed -- and the image memory is a
/// copy, so the run cannot change the live target or the file.
///
/// Address spaces (M6): the lifter folds RIP-relative operands to static
/// addresses, while a stopped target's registers hold runtime pointers. With
/// a zero ASLR delta the two coincide and the run is over the static image.
/// With a non-zero delta, a function whose lifted IR contains an absolute
/// in-image operand (a memory operand with no base/index register at an
/// in-image address, or a constant in-image operand) is refused with
/// `emulation.address_space` -- operands are never guess-adjusted. Register
/// and stack code with no such operand runs in the runtime address space:
/// the image copy is built at runtime bases, so live runtime pointers and
/// the captured stack agree.
///
/// As with `emulate_ir`, this does not verify `function`; a caller that lifts
/// untrusted code should pass `verify_ir` first, as the CLI does. A stop
/// whose PC is in no function, or at no statement boundary, is refused by
/// the start resolution (`emulation.start_not_at_statement_boundary`,
/// `emulation.ambiguous_start`) before anything runs.
[[nodiscard]] Result<EmulateFromStopResult> emulate_from_stop(
    DebugAdapter& adapter, const BinaryImage& image, std::span<const std::byte> file,
    const IrFunction& function, const EmulateFromStopOptions& options = {});

}  // namespace donkey::debug
