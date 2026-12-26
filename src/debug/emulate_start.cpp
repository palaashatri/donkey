// Emulation starting from a debugger stop (G27-T4a): convert a stopped
// target's registers, flags and stack into `emulate_ir` inputs, and run the
// lifted IR over a copy of the image plus the captured stack. The target is
// only ever read, while stopped; it is never written and never resumed, and
// the emulation itself interprets verified IR over copies, as OPENING a file
// never executes it.

#include "donkey/debug/emulate_start.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include <unordered_set>
#include <utility>

namespace donkey::debug {
namespace {

bool ranges_overlap(std::uint64_t a, std::uint64_t na, std::uint64_t b, std::uint64_t nb) {
  if (na == 0 || nb == 0) {
    return false;
  }
  constexpr std::uint64_t kMax = std::numeric_limits<std::uint64_t>::max();
  if (a > kMax - (na - 1) || b > kMax - (nb - 1)) {
    return true;
  }
  return a < b ? (b - a < na) : (a - b < nb);
}

std::string hex_address(std::uint64_t value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "0x%llx", static_cast<unsigned long long>(value));
  return buffer;
}

bool is_pc_name(const std::string& name) {
  return name == "rip" || name == "eip" || name == "pc";
}

bool is_segment_name(const std::string& name) {
  static const std::unordered_set<std::string> kSegments = {"cs", "ss", "ds",      "es",
                                                            "fs", "gs", "fs_base", "gs_base"};
  return kSegments.count(name) != 0;
}

IrFlagBits x86_flags_from_rflags(std::uint64_t rflags) {
  IrFlagBits flags;
  flags.cf = (rflags & 0x1ULL) != 0;
  flags.pf = (rflags & 0x4ULL) != 0;
  flags.zf = (rflags & 0x40ULL) != 0;
  flags.sf = (rflags & 0x80ULL) != 0;
  flags.of = (rflags & 0x800ULL) != 0;
  flags.nzcv = static_cast<std::uint8_t>((flags.sf ? 8U : 0U) | (flags.zf ? 4U : 0U) |
                                         (flags.cf ? 2U : 0U) | (flags.of ? 1U : 0U));
  return flags;
}

IrFlagBits aarch64_flags_from_pstate(std::uint64_t pstate) {
  IrFlagBits flags;
  flags.nzcv = static_cast<std::uint8_t>((pstate >> 28U) & 0xFU);
  flags.sf = (flags.nzcv & 8U) != 0;
  flags.zf = (flags.nzcv & 4U) != 0;
  flags.cf = (flags.nzcv & 2U) != 0;
  flags.of = (flags.nzcv & 1U) != 0;
  return flags;
}

/// The first absolute in-image operand of the lifted IR (M6), if any: a
/// memory operand with no base or index register at an in-image address
/// (what the lifter folds a RIP-relative operand to), or a constant operand
/// whose value is an in-image address. Reported by address for the
/// diagnostic; the caller refuses rather than guess-adjusting it.
std::optional<std::uint64_t> absolute_in_image_operand(const IrFunction& function,
                                                       const BinaryImage& image) {
  const auto in_image = [&image](std::uint64_t address) {
    for (const Section& section : image.sections) {
      if (section.virtual_size != 0 && address >= section.address &&
          address - section.address < section.virtual_size) {
        return true;
      }
    }
    return false;
  };
  const auto operand_absolute = [&](const IrOperand& operand) -> std::optional<std::uint64_t> {
    if (operand.kind == IrOperandKind::Memory && operand.reg.empty() && operand.index.empty() &&
        in_image(operand.constant)) {
      return operand.constant;
    }
    if (operand.kind == IrOperandKind::Constant && in_image(operand.constant)) {
      return operand.constant;
    }
    return std::nullopt;
  };
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (const auto found = operand_absolute(*operand)) {
          return found;
        }
      }
      for (const IrOperand& argument : statement.call_arguments) {
        if (const auto found = operand_absolute(argument)) {
          return found;
        }
      }
    }
  }
  return std::nullopt;
}

/// Build the image copy at runtime bases (M6's proven-safe case): the same
/// flat sections `IrEvalMemory`'s image constructor maps, with each section
/// base translated static -> runtime, so the live target's runtime pointers
/// and the captured stack name the same bytes. `emulation_memory_bounds`
/// has already refused an oversized section before this copies anything.
bool build_runtime_image(const BinaryImage& image, std::span<const std::byte> file,
                         const AddressTranslator& translator, bool writable_image,
                         IrEvalMemory& memory) {
  for (const Section& section : image.sections) {
    if (section.virtual_size == 0 || section.virtual_size > 256ULL * 1024ULL * 1024ULL) {
      continue;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(section.virtual_size), 0);
    if (section.has_file_data && section.file_offset < file.size()) {
      const std::uint64_t available = std::min<std::uint64_t>(
          {section.file_size, section.virtual_size, file.size() - section.file_offset});
      std::memcpy(bytes.data(), file.data() + section.file_offset,
                  static_cast<std::size_t>(available));
    }
    if (!memory.add_region(translator.static_to_runtime(section.address), std::move(bytes),
                           writable_image)) {
      return false;
    }
  }
  return true;
}

}  // namespace

Result<StopEmulationCapture> capture_emulation_from_stop(
    DebugAdapter& adapter, Architecture architecture, std::size_t stack_capture_bytes,
    std::span<const StopMemoryCaptureRequest> extra_captures) {
  using Captured = StopEmulationCapture;
  if (stack_capture_bytes > kMaxStopStackCaptureBytes) {
    return make_error<Captured>(Status::InvalidInput, "emulation.stack_capture_too_large",
                                "a stack capture of " + std::to_string(stack_capture_bytes) +
                                    " bytes is over the 16 MiB cap");
  }
  if (extra_captures.size() > kMaxStopExtraCaptureRegions) {
    return make_error<Captured>(Status::InvalidInput, "emulation.capture_too_many_regions",
                                "requested " + std::to_string(extra_captures.size()) +
                                    " extra memory capture regions, over the cap of " +
                                    std::to_string(kMaxStopExtraCaptureRegions));
  }
  std::size_t total_extra_bytes = 0;
  for (std::size_t i = 0; i < extra_captures.size(); ++i) {
    const StopMemoryCaptureRequest& req = extra_captures[i];
    if (req.size == 0) {
      return make_error<Captured>(
          Status::InvalidInput, "emulation.invalid_capture_range",
          "extra memory capture at " + hex_address(req.address) + " has size 0");
    }
    if (req.size > kMaxStopExtraCaptureBytes ||
        req.size > kMaxStopExtraCaptureBytes - total_extra_bytes) {
      return make_error<Captured>(Status::InvalidInput, "emulation.capture_too_large",
                                  "extra memory captures exceed the 16 MiB cap");
    }
    if (req.size > std::numeric_limits<std::uint64_t>::max() - req.address) {
      return make_error<Captured>(Status::InvalidInput, "emulation.invalid_capture_range",
                                  "extra memory capture at " + hex_address(req.address) +
                                      " wraps past the 64-bit address space");
    }
    for (std::size_t j = 0; j < i; ++j) {
      const StopMemoryCaptureRequest& prev = extra_captures[j];
      if (ranges_overlap(prev.address, prev.size, req.address, req.size)) {
        return make_error<Captured>(Status::InvalidInput, "emulation.capture_ranges_overlap",
                                    "extra memory captures at " + hex_address(prev.address) +
                                        " and " + hex_address(req.address) + " overlap");
      }
    }
    total_extra_bytes += req.size;
  }
  if (architecture != Architecture::X86_64 && architecture != Architecture::X86 &&
      architecture != Architecture::AArch64) {
    return make_error<Captured>(Status::Unsupported, "emulation.architecture_unsupported",
                                std::string("a stop on architecture '") +
                                    architecture_name(architecture) +
                                    "' has no emulation register preset support");
  }
  if (adapter.state() != SessionState::Stopped) {
    return make_error<Captured>(Status::InvalidInput, "emulation.target_not_stopped",
                                "emulation from a debugger stop needs a stopped target; the "
                                "target is " +
                                    std::string(session_state_name(adapter.state())));
  }
  auto registers = adapter.read_registers();
  if (!registers) {
    return Result<Captured>(registers.diagnostic());
  }

  StopEmulationCapture capture;
  capture.translator = adapter.address_translator();
  const bool aarch64 = architecture == Architecture::AArch64;
  bool have_pc = false;
  std::unordered_set<std::string> seen_canonical;
  for (const RegisterValue& reg : registers.value()) {
    if (is_pc_name(reg.name)) {
      if (!have_pc) {
        capture.runtime_pc = reg.value;
        have_pc = true;
      }
      continue;
    }
    if (reg.name == "rflags" || reg.name == "eflags" || reg.name == "pstate") {
      const bool is_pstate = reg.name == "pstate";
      // The adapters report `rflags` at sizes 4 (Windows) and 8 (Linux); the
      // flag bits are the low word either way, so both are accepted and the
      // value is masked. Any other size, and the other architecture's flag
      // register, is refused by name rather than guessed at.
      if (is_pstate != aarch64 || (reg.size != 4 && reg.size != 8)) {
        capture.refused_registers.push_back(reg.name);
      } else if (!capture.flags.has_value()) {
        capture.flags = is_pstate ? aarch64_flags_from_pstate(reg.value)
                                  : x86_flags_from_rflags(reg.value & 0xffffffffULL);
      }
      continue;
    }
    if (is_segment_name(reg.name)) {
      capture.refused_registers.push_back(reg.name);
      continue;
    }
    const std::optional<std::string> canonical =
        canonical_emulation_register(architecture, reg.name);
    if (!canonical.has_value() ||
        (reg.size != 1 && reg.size != 2 && reg.size != 4 && reg.size != 8)) {
      capture.refused_registers.push_back(reg.name);
      continue;
    }
    if (!seen_canonical.insert(*canonical).second) {
      return make_error<Captured>(Status::InvalidInput, "emulation.invalid_register",
                                  "registers at the stop name the same canonical register '" +
                                      *canonical + "' twice (again as '" + reg.name + "')");
    }
    capture.registers.push_back(IrRegisterValue{*canonical, reg.value, reg.size});
    const char* const stack_name = aarch64 ? "sp" : "rsp";
    if (*canonical == stack_name) {
      capture.stack_pointer = reg.value;
    }
  }
  if (!have_pc) {
    return make_error<Captured>(Status::InvalidInput, "emulation.stop_no_pc",
                                "the stopped target reported no instruction pointer register");
  }
  const AddressTranslator& translator = capture.translator;
  capture.pc_translated =
      translator.size == 0 || (capture.runtime_pc >= translator.runtime_base &&
                               capture.runtime_pc - translator.runtime_base < translator.size);
  capture.static_pc = translator.runtime_to_static(capture.runtime_pc);

  constexpr std::uint64_t kChunkBytes = 256;
  const auto read_chunk = [&adapter](std::uint64_t address, std::uint64_t length,
                                     std::optional<Diagnostic>& failure) {
    auto read = adapter.read_memory(address, static_cast<std::size_t>(length));
    if (read && read.value().size() == length) {
      std::vector<std::uint8_t> bytes(read.value().size());
      for (std::size_t i = 0; i < bytes.size(); ++i) {
        bytes[i] = static_cast<std::uint8_t>(read.value()[i]);
      }
      return std::optional<std::vector<std::uint8_t>>(std::move(bytes));
    }
    failure = read ? Diagnostic::make(Status::InternalError, "debug.memory_unreadable",
                                      "a short read from the stopped target")
                   : read.diagnostic();
    return std::optional<std::vector<std::uint8_t>>(std::nullopt);
  };
  const auto capture_extra = [&]() -> std::optional<Diagnostic> {
    for (const StopMemoryCaptureRequest& req : extra_captures) {
      StopCapturedMemory entry;
      entry.address = req.address;
      entry.bytes.reserve(req.size);
      std::size_t copied = 0;
      while (copied < req.size) {
        const std::uint64_t chunk_len =
            std::min<std::uint64_t>(kChunkBytes, static_cast<std::uint64_t>(req.size - copied));
        std::optional<Diagnostic> read_failure;
        auto chunk = read_chunk(req.address + copied, chunk_len, read_failure);
        if (!chunk.has_value()) {
          return Diagnostic::make(
              Status::InvalidInput, "emulation.memory_unreadable",
              "extra memory capture at " + hex_address(req.address) +
                  " could not be read in full from the stopped target (failed at " +
                  hex_address(req.address + copied) + ")" +
                  (read_failure.has_value() ? ": " + read_failure->message : std::string()));
        }
        entry.bytes.insert(entry.bytes.end(), chunk->begin(), chunk->end());
        copied += chunk->size();
      }
      capture.extra_memory.push_back(std::move(entry));
    }
    return std::nullopt;
  };

  if (stack_capture_bytes == 0) {
    if (const auto err = capture_extra()) {
      return Result<Captured>(*err);
    }
    return capture;
  }
  if (!capture.stack_pointer.has_value()) {
    return make_error<Captured>(Status::InvalidInput, "emulation.stop_no_stack_pointer",
                                "the stopped target reported no stack pointer register to "
                                "capture the stack around");
  }
  // The stack range around the stack pointer, half below and half above,
  // grown outward from the stack pointer in chunks of at most 256 bytes: a
  // chunk the adapter refuses is retried at half its size (down to 8 bytes)
  // before the range stops there, because at a process entry the stack
  // pointer sits just below the top of the committed stack and a fixed-size
  // chunk straddling that top would refuse the whole capture. The capture
  // is exactly the contiguous readable run containing the stack pointer
  // within the budget -- every byte was read from the target, and no byte
  // is invented for a range it would not give up. If not even the bytes at
  // the stack pointer itself are readable, the capture refuses by name.
  constexpr std::uint64_t kMinChunkBytes = 8;
  const std::uint64_t sp = *capture.stack_pointer;
  const std::uint64_t below = stack_capture_bytes / 2;
  const std::uint64_t above = stack_capture_bytes - below;
  const std::uint64_t low = sp >= below ? sp - below : 0;
  const std::uint64_t high = above > std::numeric_limits<std::uint64_t>::max() - sp
                                 ? std::numeric_limits<std::uint64_t>::max()
                                 : sp + above;
  std::optional<Diagnostic> failure;
  std::vector<std::uint8_t> above_bytes;
  for (std::uint64_t pos = sp; pos < high;) {
    std::uint64_t length = std::min(kChunkBytes, high - pos);
    std::optional<std::vector<std::uint8_t>> bytes;
    while (length >= kMinChunkBytes) {
      bytes = read_chunk(pos, length, failure);
      if (bytes.has_value()) {
        break;
      }
      length /= 2;
    }
    if (!bytes.has_value()) {
      break;
    }
    above_bytes.insert(above_bytes.end(), bytes->begin(), bytes->end());
    pos += bytes->size();
  }
  if (above_bytes.empty()) {
    return make_error<Captured>(
        Status::InvalidInput, "emulation.stack_unreadable",
        "the stack at " + hex_address(sp) + " could not be read from the stopped target" +
            (failure.has_value() ? ": " + failure->message : std::string()));
  }
  std::vector<std::vector<std::uint8_t>> below_parts;
  std::uint64_t run_low = sp;
  while (run_low > low) {
    std::uint64_t length = std::min(kChunkBytes, run_low - low);
    std::optional<std::vector<std::uint8_t>> bytes;
    while (length >= kMinChunkBytes) {
      bytes = read_chunk(run_low - length, length, failure);
      if (bytes.has_value()) {
        break;
      }
      length /= 2;
    }
    if (!bytes.has_value()) {
      break;
    }
    run_low -= bytes->size();
    below_parts.push_back(std::move(*bytes));
  }
  capture.stack_base = run_low;
  for (auto part = below_parts.rbegin(); part != below_parts.rend(); ++part) {
    capture.stack_bytes.insert(capture.stack_bytes.end(), part->begin(), part->end());
  }
  capture.stack_bytes.insert(capture.stack_bytes.end(), above_bytes.begin(), above_bytes.end());
  capture.has_stack = true;
  if (const auto err = capture_extra()) {
    return Result<Captured>(*err);
  }
  return capture;
}

Result<EmulateFromStopResult> emulate_from_stop(DebugAdapter& adapter, const BinaryImage& image,
                                                std::span<const std::byte> file,
                                                const IrFunction& function,
                                                const EmulateFromStopOptions& options) {
  using Ran = EmulateFromStopResult;
  std::size_t extra_map_bytes = 0;
  for (const StopMappedRegion& region : options.extra_maps) {
    if (region.bytes.empty()) {
      return make_error<Ran>(
          Status::InvalidInput, "emulation.invalid_map",
          "synthetic mapped region at " + hex_address(region.address) + " has size 0");
    }
    if (region.bytes.size() > std::numeric_limits<std::uint64_t>::max() - region.address) {
      return make_error<Ran>(Status::InvalidInput, "emulation.invalid_map",
                             "synthetic mapped region at " + hex_address(region.address) +
                                 " wraps past the 64-bit address space");
    }
    if (region.bytes.size() > std::numeric_limits<std::size_t>::max() - extra_map_bytes) {
      return make_error<Ran>(Status::InvalidInput, "emulation.invalid_map",
                             "synthetic mapped regions overflow total byte count");
    }
    extra_map_bytes += region.bytes.size();
  }
  auto captured = capture_emulation_from_stop(
      adapter, image.architecture, options.stack_capture_bytes, options.extra_memory_captures);
  if (!captured) {
    return Result<Ran>(captured.diagnostic());
  }
  EmulateFromStopResult result;
  result.capture = captured.value();
  const StopEmulationCapture& capture = result.capture;

  if (capture.translator.size > 0 && !capture.pc_translated) {
    return make_error<Ran>(Status::InvalidInput, "emulation.pc_not_in_image",
                           "the stopped PC " + hex_address(capture.runtime_pc) +
                               " is outside the loaded image (runtime base " +
                               hex_address(capture.translator.runtime_base) + ", size " +
                               hex_address(capture.translator.size) +
                               "); it is not a statement of this image");
  }
  std::size_t extra_capture_bytes = 0;
  for (const StopCapturedMemory& region : capture.extra_memory) {
    if (region.bytes.size() > std::numeric_limits<std::size_t>::max() - extra_capture_bytes) {
      return make_error<Ran>(Status::InvalidInput, "emulation.capture_too_large",
                             "captured extra memory overflows total byte count");
    }
    extra_capture_bytes += region.bytes.size();
  }
  std::size_t caller_bytes = capture.stack_bytes.size();
  if (extra_capture_bytes > std::numeric_limits<std::size_t>::max() - caller_bytes) {
    return make_error<Ran>(Status::InvalidInput, "emulation.capture_too_large",
                           "captured memory overflows total byte count");
  }
  caller_bytes += extra_capture_bytes;
  if (extra_map_bytes > std::numeric_limits<std::size_t>::max() - caller_bytes) {
    return make_error<Ran>(Status::InvalidInput, "emulation.invalid_map",
                           "synthetic mapped regions overflow total byte count");
  }
  caller_bytes += extra_map_bytes;
  if (const auto bounds = emulation_memory_bounds(image, 0, caller_bytes, options.heap_size);
      !bounds) {
    return Result<Ran>(bounds.diagnostic());
  }

  const bool delta_zero = capture.translator.runtime_base == capture.translator.static_base;
  bool runtime_space = false;
  if (!delta_zero) {
    if (const auto absolute = absolute_in_image_operand(function, image)) {
      return make_error<Ran>(Status::InvalidInput, "emulation.address_space",
                             "the lifted IR accesses the image at static address " +
                                 hex_address(*absolute) +
                                 " but the stopped target runs at a different base (runtime " +
                                 hex_address(capture.translator.runtime_base) + ", static " +
                                 hex_address(capture.translator.static_base) +
                                 "); refusing to guess-adjust its operands");
    }
    runtime_space = true;
  }
  result.ran_in_runtime_space = runtime_space;

  IrEvalMemory memory;
  if (runtime_space) {
    if (!build_runtime_image(image, file, capture.translator, options.writable_image, memory)) {
      return make_error<Ran>(Status::InvalidInput, "emulation.address_space",
                             "the image sections at their runtime bases overlap; refusing to "
                             "guess a layout");
    }
  } else {
    memory = IrEvalMemory(image, file, options.writable_image);
  }
  if (capture.has_stack && !memory.add_region(capture.stack_base, std::vector<std::uint8_t>(
                                                                      capture.stack_bytes.begin(),
                                                                      capture.stack_bytes.end()))) {
    return make_error<Ran>(Status::InvalidInput, "emulation.stack_overlaps_image",
                           "the captured stack at " + hex_address(capture.stack_base) +
                               " overlaps the emulation image memory");
  }
  for (const StopCapturedMemory& region : capture.extra_memory) {
    if (!memory.add_region(region.address, region.bytes, true)) {
      return make_error<Ran>(Status::InvalidInput, "emulation.capture_overlaps_memory",
                             "the captured memory at " + hex_address(region.address) +
                                 " overlaps existing emulation memory");
    }
  }
  for (const StopMappedRegion& region : options.extra_maps) {
    if (!memory.add_region(region.address, region.bytes, region.writable)) {
      return make_error<Ran>(Status::InvalidInput, "emulation.map_overlaps_memory",
                             "the synthetic mapped region at " + hex_address(region.address) +
                                 " overlaps existing emulation memory");
    }
  }

  IrEmulationOptions emulate_options;
  emulate_options.eval.architecture = image.architecture;
  emulate_options.eval.convention = options.convention;
  emulate_options.eval.max_steps = options.max_steps;
  emulate_options.eval.heap_size = options.heap_size;
  emulate_options.eval.thread_canary = options.thread_canary;
  emulate_options.eval.callees = options.callees;
  emulate_options.eval.import_hook = options.import_hook;
  emulate_options.caller_provided_stack = capture.has_stack;
  emulate_options.initial_registers = capture.registers;
  emulate_options.initial_flags = capture.flags;
  emulate_options.start_source_address = capture.static_pc;
  auto outcome = emulate_ir(function, {}, memory, emulate_options);
  if (!outcome) {
    return Result<Ran>(outcome.diagnostic());
  }
  result.outcome = std::move(outcome.value());
  return result;
}

}  // namespace donkey::debug
