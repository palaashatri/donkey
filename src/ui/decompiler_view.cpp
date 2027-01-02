#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "components.h"
#include "donkey/debug/emulate_start.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/local_names.h"
#include "donkey/project/string_literals.h"
#include "imgui.h"
#include "views.h"

namespace donkey::ui {

namespace {

/// At most this many locals are listed for one function (the list is a menu, not a report).
constexpr std::size_t kMaxLocals = 128;

/// True for the registers recover_stack_variables treats as a frame or stack base: the ones a
/// "frame:<base>:<offset>" key can name.
bool is_frame_register(const std::string& reg) {
  return reg == "rbp" || reg == "ebp" || reg == "bp" || reg == "x29" || reg == "rsp" ||
         reg == "esp" || reg == "sp";
}

/// The parameters, frame slots and register-resident locals of a lifted function, each with the
/// key a user name is stored under (G12-T3). Parameters come first; frame slots follow in (base,
/// offset) order, including slots that only a memory access names, so they can be named before
/// they have a local; registers follow in name order. A register row is offered for every
/// register a statement names as a value, except the temporaries (var_N), the registers the
/// parameters arrive in (they are the arg rows) and the frame and stack pointers. The register
/// in the key is the operand's own name as lifted (already the family on x86-64 and AArch64);
/// applying the name matches the whole family.
std::vector<LocalEntry> locals_of(const IrFunction& function) {
  std::vector<LocalEntry> locals;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < function.parameters.size() && locals.size() < kMaxLocals; ++i) {
    LocalEntry entry;
    entry.variable = "arg:" + std::to_string(i);
    entry.name = function.parameters[i].name;
    entry.type = function.parameters[i].user_declaration;
    seen.insert(entry.variable);
    locals.push_back(std::move(entry));
  }
  std::map<std::pair<std::string, std::int64_t>, std::pair<std::string, std::string>> frames;
  for (const IrLocalVariable& local : function.local_variables) {
    frames[{local.base_reg, local.offset}] = {local.name, local.user_declaration};
  }
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (operand->kind != IrOperandKind::Memory || !operand->index.empty() ||
            !is_frame_register(operand->reg)) {
          continue;
        }
        const auto key = std::make_pair(operand->reg, static_cast<std::int64_t>(operand->constant));
        auto found = frames.find(key);
        if (found == frames.end()) {
          frames.emplace(key, std::pair<std::string, std::string>{operand->name, ""});
        } else if (found->second.first.empty()) {
          found->second.first = operand->name;
        }
      }
    }
  }
  for (const auto& [key, named] : frames) {
    if (locals.size() >= kMaxLocals) {
      break;
    }
    LocalEntry entry;
    entry.variable = "frame:" + key.first + ":" + std::to_string(key.second);
    if (!seen.insert(entry.variable).second) {
      continue;
    }
    entry.name = named.first;
    entry.type = named.second;
    locals.push_back(std::move(entry));
  }
  std::map<std::string, std::string> registers;
  for (const IrBlock& block : function.blocks) {
    for (const IrStatement& statement : block.statements) {
      const auto offer = [&](const IrOperand& operand) {
        if (operand.kind != IrOperandKind::Register || operand.reg.empty() ||
            operand.reg.rfind("var_", 0) == 0 || operand.reg.rfind("tmp_", 0) == 0 ||
            is_frame_register(operand.reg) || operand.reg == "fp") {
          return;
        }
        for (const IrParameter& parameter : function.parameters) {
          if (parameter.abi_register == operand.reg) {
            return;
          }
        }
        auto [added, inserted] = registers.emplace(operand.reg, operand.name);
        (void)added;
        if (!inserted && added->second.empty()) {
          added->second = operand.name;
        }
      };
      offer(statement.dest);
      offer(statement.a);
      offer(statement.b);
      offer(statement.c);
      for (const IrOperand& argument : statement.call_arguments) {
        offer(argument);
      }
    }
  }
  for (const auto& [reg, name] : registers) {
    if (locals.size() >= kMaxLocals) {
      break;
    }
    LocalEntry entry;
    entry.variable = "reg:" + reg;
    if (!seen.insert(entry.variable).second) {
      continue;
    }
    entry.name = name.empty() ? reg : name;
    locals.push_back(std::move(entry));
  }
  return locals;
}

/// A number typed in the Emulate panel: decimal, or hexadecimal with a 0x
/// prefix, nothing else (the round-trip the Search window's numbers use).
bool parse_u64_text(std::string_view text, std::uint64_t& value) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && (text[begin] == ' ' || text[begin] == '\t' || text[begin] == '\r')) {
    ++begin;
  }
  while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) {
    --end;
  }
  text = text.substr(begin, end - begin);
  if (text.empty() || std::isdigit(static_cast<unsigned char>(text.front())) == 0) {
    return false;
  }
  const bool hex = text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
  try {
    std::size_t consumed = 0;
    const unsigned long long parsed = std::stoull(std::string(text), &consumed, hex ? 16 : 10);
    if (consumed != text.size()) {
      return false;
    }
    value = parsed;
    return true;
  } catch (const std::logic_error&) {
    return false;
  }
}

std::string_view trimmed_text(std::string_view text) {
  while (!text.empty() && (text.front() == ' ' || text.front() == '\t' || text.front() == '\r')) {
    text.remove_prefix(1);
  }
  while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r')) {
    text.remove_suffix(1);
  }
  return text;
}

/// The calling convention the lifter derives for this image (the CLI's
/// `emulate_convention`): AArch64 is AAPCS64, a PE x86-64 image Win64, x86-32
/// cdecl, everything else SysV64.
IrCallingConvention emulate_convention(const BinaryImage& image) {
  if (image.architecture == Architecture::AArch64) {
    return IrCallingConvention::Aapcs64;
  }
  if (image.architecture == Architecture::X86) {
    return IrCallingConvention::Cdecl32;
  }
  if (image.architecture == Architecture::X86_64 && image.format == BinaryFormat::Pe) {
    return IrCallingConvention::Win64;
  }
  return IrCallingConvention::SysV64;
}

/// The callee IR for a resolved direct call, lifted on demand from this image
/// (the CLI's `EmulateCallees`): a callee that does not lift or verify is no
/// callee, and the call stops as `ir.eval_call`.
class DesktopEmulateCallees {
 public:
  DesktopEmulateCallees(const BinaryImage& image, const AnalysisResult& analysis,
                        std::shared_ptr<CallSummaryCache> summaries,
                        std::span<const std::byte> file_bytes)
      : image_(image),
        analysis_(analysis),
        resolve_([this](std::uint64_t a) { return lookup(a); }) {
    options_.call_summaries = std::move(summaries);
    options_.file_bytes = file_bytes;
  }
  DesktopEmulateCallees(const DesktopEmulateCallees&) = delete;
  DesktopEmulateCallees& operator=(const DesktopEmulateCallees&) = delete;

  [[nodiscard]] const std::function<const IrFunction*(std::uint64_t)>* get() const {
    return &resolve_;
  }

 private:
  const IrFunction* lookup(std::uint64_t address) {
    if (const auto known = lifted_.find(address); known != lifted_.end()) {
      return &known->second;
    }
    for (const Function& candidate : analysis_.functions) {
      if (candidate.address == address) {
        auto callee = lift_function(image_, analysis_, candidate, options_);
        if (!callee || !verify_ir(callee.value())) {
          return nullptr;
        }
        return &(lifted_[address] = std::move(callee.value()));
      }
    }
    return nullptr;
  }

  const BinaryImage& image_;
  const AnalysisResult& analysis_;
  LiftOptions options_;
  std::map<std::uint64_t, IrFunction> lifted_;
  std::function<const IrFunction*(std::uint64_t)> resolve_;
};

/// A `DebugAdapter` backed by one published controller snapshot (G27-T4b):
/// T4a's capture reads registers from the snapshot the controller already
/// published for the stop, and reads stack memory through
/// `DebugController::read_memory` round-trips -- each read is executed by
/// the controller's own worker thread, which owns the real adapter, while
/// this shim (and T4a's capture over it) runs on the emulation scheduler.
/// No capture semantics live here: chunking, canonicalization, flag bits,
/// refused registers and the address-space refusal are T4a's, verbatim.
/// Everything else refuses by name; T4a never calls it.
class SnapshotStopAdapter final : public debug::DebugAdapter {
 public:
  SnapshotStopAdapter(debug::DebugSnapshot snapshot, debug::DebugController& controller)
      : snapshot_(std::move(snapshot)), controller_(controller) {}

  [[nodiscard]] debug::DebugCapabilities capabilities() const noexcept override {
    return snapshot_.capabilities;
  }
  [[nodiscard]] debug::SessionState state() const noexcept override { return snapshot_.state; }
  [[nodiscard]] const debug::AddressTranslator& address_translator() const noexcept override {
    return snapshot_.translator;
  }
  [[nodiscard]] Result<std::vector<debug::RegisterValue>> read_registers() override {
    return snapshot_.registers;
  }
  [[nodiscard]] Result<std::vector<std::byte>> read_memory(std::uint64_t address,
                                                           std::size_t size) override {
    const std::uint64_t before = controller_.snapshot().revision;
    controller_.read_memory(address, size);
    constexpr int kReadTimeoutMs = 10000;
    const bool settled = controller_.wait_until(
        [before, address](const debug::DebugSnapshot& snap) {
          return snap.revision > before && !snap.busy && snap.memory_address == address;
        },
        kReadTimeoutMs);
    const debug::DebugSnapshot snap = controller_.snapshot();
    if (settled && snap.memory_address == address && snap.memory.size() == size) {
      return snap.memory;
    }
    return make_error<std::vector<std::byte>>(
        Status::InvalidInput, "debug.memory_unreadable",
        "the stopped target did not return the requested stack bytes" +
            (snap.message.empty() ? std::string() : ": " + snap.message));
  }

  [[nodiscard]] Result<bool> launch(const debug::LaunchConfig&) override {
    return unsupported<bool>();
  }
  [[nodiscard]] Result<bool> attach(std::uint32_t) override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> detach() override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> terminate() override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> resume() override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> pause() override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> step_into() override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> step_over() override { return unsupported<bool>(); }
  [[nodiscard]] Result<bool> step_out() override { return unsupported<bool>(); }
  [[nodiscard]] Result<debug::Breakpoint> set_breakpoint(std::uint64_t) override {
    return unsupported<debug::Breakpoint>();
  }
  [[nodiscard]] Result<bool> remove_breakpoint(std::uint64_t) override {
    return unsupported<bool>();
  }
  [[nodiscard]] Result<std::size_t> write_memory(std::uint64_t,
                                                 std::span<const std::byte>) override {
    return unsupported<std::size_t>();
  }
  [[nodiscard]] Result<bool> write_register(const std::string&, std::uint64_t) override {
    return unsupported<bool>();
  }
  [[nodiscard]] Result<std::vector<debug::StackFrame>> call_stack() override {
    return unsupported<std::vector<debug::StackFrame>>();
  }
  [[nodiscard]] Result<std::vector<debug::DebugThread>> threads() override {
    return unsupported<std::vector<debug::DebugThread>>();
  }
  [[nodiscard]] Result<std::vector<debug::DebugModule>> modules() override {
    return unsupported<std::vector<debug::DebugModule>>();
  }
  [[nodiscard]] Result<debug::StopInfo> poll_events() override {
    return unsupported<debug::StopInfo>();
  }

 private:
  template <typename T>
  static Result<T> unsupported() {
    return make_error<T>(Status::Unsupported, "emulation.snapshot_adapter_unsupported",
                         "a snapshot-backed stop adapter only serves the stop's state, "
                         "registers and memory reads");
  }

  debug::DebugSnapshot snapshot_;
  debug::DebugController& controller_;
};

struct EmulateOutput {
  std::string error;
  std::string status;
  std::optional<IrEmulationOutcome> outcome;
  std::string comment_text;
  std::optional<std::pair<std::uint64_t, std::size_t>> data_range;
  std::size_t max_steps = 0;
  /// G27-T4b: the stop this run started from (see AsyncEmulateState).
  bool from_stop = false;
  std::uint64_t from_stop_static_pc = 0;
  std::uint64_t from_stop_runtime_pc = 0;
  std::vector<std::string> from_stop_refused_registers;
  bool from_stop_runtime_space = false;
};

/// The single file-backed range an emulation's reported writes form, when
/// they form one (the plan's "Define written data" rule, G27-T3): writes
/// inside file-backed bytes only (stack and heap scratch do not count), and
/// never from a truncated write list.
std::optional<std::pair<std::uint64_t, std::size_t>> file_backed_write_range(
    const Document& document, const IrEmulationOutcome& outcome) {
  if (outcome.memory_writes_truncated) {
    return std::nullopt;
  }
  std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
  for (const IrMemoryWrite& write : outcome.memory_writes) {
    if (write.bytes.empty()) {
      continue;
    }
    const auto location = file_location_of(document.loaded.image, write.address);
    if (!location || write.bytes.size() > location->remaining ||
        write.bytes.size() > std::numeric_limits<std::uint64_t>::max() - write.address) {
      continue;
    }
    ranges.emplace_back(write.address, write.address + write.bytes.size());
  }
  std::sort(ranges.begin(), ranges.end());
  if (ranges.empty()) {
    return std::nullopt;
  }
  const std::uint64_t begin = ranges.front().first;
  std::uint64_t end = ranges.front().second;
  for (std::size_t i = 1; i < ranges.size(); ++i) {
    if (ranges[i].first != end) {
      return std::nullopt;
    }
    end = ranges[i].second;
  }
  if (end - begin > std::numeric_limits<std::size_t>::max()) {
    return std::nullopt;
  }
  return std::pair<std::uint64_t, std::size_t>{begin, static_cast<std::size_t>(end - begin)};
}

/// Lift (with the shared summary cache, as the CLI does), verify -- a run
/// over unverified IR is refused, never interpreted -- and emulate one
/// function over a copy of the image bytes. Runs on the scheduler thread.
/// There are no positional arguments and no `--map` inputs in the desktop
/// panel: unlisted registers are zero, or the typed preset.
EmulateOutput run_emulation(const Document& document, const EmulateRequest& request,
                            const CancellationToken& token) {
  EmulateOutput out;
  std::uint64_t parsed = 0;
  if (!parse_u64_text(request.max_steps_text, parsed) || parsed == 0 || parsed > 100'000'000ULL) {
    out.error = "emulation.max_steps: type a step cap from 1 to 100000000";
    out.status = "Refused";
    return out;
  }
  out.max_steps = static_cast<std::size_t>(parsed);
  if (!parse_u64_text(request.heap_size_text, parsed) || parsed > 64ULL * 1024ULL * 1024ULL) {
    out.error = "emulation.heap_size: type a heap size from 0 to 67108864 bytes";
    out.status = "Refused";
    return out;
  }
  const std::size_t heap_size = static_cast<std::size_t>(parsed);

  std::vector<IrRegisterValue> presets;
  {
    std::string_view rest = request.registers_text;
    while (!rest.empty()) {
      const std::size_t newline = rest.find('\n');
      const std::string_view line =
          trimmed_text(newline == std::string_view::npos ? rest : rest.substr(0, newline));
      rest = newline == std::string_view::npos ? std::string_view{} : rest.substr(newline + 1);
      if (line.empty()) {
        continue;
      }
      const std::size_t equal = line.find('=');
      std::uint64_t value = 0;
      if (equal == std::string_view::npos || equal == 0 ||
          !parse_u64_text(line.substr(equal + 1), value)) {
        out.error = "emulation.register: expected one name=value per line";
        out.status = "Refused";
        return out;
      }
      const std::string name(trimmed_text(line.substr(0, equal)));
      presets.push_back(
          IrRegisterValue{name, value, ir_preset_width(name, document.loaded.image.architecture)});
    }
  }

  if (token.is_cancelled()) {
    out.status = "Cancelled";
    return out;
  }
  if (const auto bounds =
          emulation_memory_bounds(document.loaded.image, request.stack_size, 0, heap_size);
      !bounds) {
    out.error = bounds.diagnostic().code + ": " + bounds.diagnostic().message;
    out.status = "Refused";
    return out;
  }

  auto summaries = std::make_shared<CallSummaryCache>();
  LiftOptions lift_options;
  lift_options.call_summaries = summaries;
  lift_options.file_bytes = document.loaded.data;
  auto lifted =
      lift_function(document.loaded.image, document.analysis, request.function, lift_options);
  if (!lifted) {
    out.error = lifted.diagnostic().code + ": " + lifted.diagnostic().message;
    out.status = "Unsupported";
    return out;
  }
  if (const auto verified = verify_ir(lifted.value()); !verified) {
    out.error =
        "emulation.invalid_ir: the lifted IR does not verify: " + verified.diagnostic().message;
    out.status = "Refused";
    return out;
  }
  if (token.is_cancelled()) {
    out.status = "Cancelled";
    return out;
  }

  DesktopEmulateCallees callees(document.loaded.image, document.analysis, summaries,
                                document.loaded.data);
  IrEvalMemory memory(document.loaded.image, document.loaded.data, request.writable_image);
  IrEmulationOptions options;
  options.eval.architecture = document.loaded.image.architecture;
  options.eval.convention = emulate_convention(document.loaded.image);
  options.eval.max_steps = out.max_steps;
  options.eval.stack_size = request.stack_size;
  options.eval.heap_size = heap_size;
  options.eval.callees = callees.get();
  options.initial_registers = std::move(presets);
  auto result = emulate_ir(lifted.value(), std::span<const std::uint64_t>{}, memory, options);
  if (!result) {
    out.error = result.diagnostic().code + ": " + result.diagnostic().message;
    out.status = "Refused";
    return out;
  }
  out.outcome = result.value();
  const IrEmulationOutcome& outcome = *out.outcome;
  if (outcome.return_value.has_value()) {
    out.status = "Returned";
    out.comment_text =
        "emulation: returned return=" + components::format_address(*outcome.return_value) +
        " steps=" + std::to_string(outcome.steps);
  } else {
    out.status = "Stopped";
    out.comment_text =
        "emulation: stopped code=" + outcome.code + " steps=" + std::to_string(outcome.steps);
  }
  out.data_range = file_backed_write_range(document, outcome);
  return out;
}

/// Emulate from a debugger stop (G27-T4b), on the scheduler thread: T4a's
/// `emulate_from_stop` over the snapshot-backed adapter above, starting the
/// function containing the stop's static PC at that PC. The typed register
/// presets of the panel play no part (the stop's registers are the presets);
/// the panel's step cap, heap size and writable-image choice apply as in
/// `run_emulation`. Every refusal -- not stopped, no containing function, no
/// statement boundary, `emulation.address_space` under a delta -- is the
/// core's diagnostic verbatim, never a desktop paraphrase. The target is
/// only read (through the controller), never written or resumed.
EmulateOutput run_emulation_from_stop(const Document& document, const EmulateRequest& request,
                                      const CancellationToken& token) {
  EmulateOutput out;
  out.from_stop = true;
  std::uint64_t parsed = 0;
  if (!parse_u64_text(request.max_steps_text, parsed) || parsed == 0 || parsed > 100'000'000ULL) {
    out.error = "emulation.max_steps: type a step cap from 1 to 100000000";
    out.status = "Refused";
    return out;
  }
  out.max_steps = static_cast<std::size_t>(parsed);
  if (!parse_u64_text(request.heap_size_text, parsed) || parsed > 64ULL * 1024ULL * 1024ULL) {
    out.error = "emulation.heap_size: type a heap size from 0 to 67108864 bytes";
    out.status = "Refused";
    return out;
  }
  const std::size_t heap_size = static_cast<std::size_t>(parsed);

  if (!request.debug_controller) {
    out.error =
        "emulation.target_not_stopped: emulation from a debugger stop needs a "
        "stopped target; the target is " +
        std::string(debug::session_state_name(debug::SessionState::Disconnected));
    out.status = "Refused";
    return out;
  }
  // The snapshot this capture is built from, taken here on the worker: if
  // the target was resumed between the click and this run, it is no longer
  // stopped and T4a refuses by name below.
  const debug::DebugSnapshot snap = request.debug_controller->snapshot();
  out.from_stop_static_pc = snap.static_pc;
  out.from_stop_runtime_pc = snap.stop.address;
  SnapshotStopAdapter adapter(snap, *request.debug_controller);
  if (snap.state != debug::SessionState::Stopped) {
    // T4a's own refusal, obtained from T4a's own capture (which checks the
    // state before anything else): `emulation.target_not_stopped`, verbatim.
    const auto capture =
        debug::capture_emulation_from_stop(adapter, document.loaded.image.architecture);
    out.error = capture ? "emulation.target_not_stopped: emulation from a debugger stop "
                          "needs a stopped target; the target is " +
                              std::string(debug::session_state_name(snap.state))
                        : capture.diagnostic().code + ": " + capture.diagnostic().message;
    out.status = "Refused";
    return out;
  }
  if (request.function.address == 0) {
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), "%s", components::format_address(snap.static_pc).c_str());
    out.error = std::string("emulation.start_not_at_statement_boundary: the stopped PC ") + buffer +
                " is in no function of this image";
    out.status = "Refused";
    return out;
  }
  if (token.is_cancelled()) {
    out.status = "Cancelled";
    return out;
  }

  auto summaries = std::make_shared<CallSummaryCache>();
  LiftOptions lift_options;
  lift_options.call_summaries = summaries;
  lift_options.file_bytes = document.loaded.data;
  auto lifted =
      lift_function(document.loaded.image, document.analysis, request.function, lift_options);
  if (!lifted) {
    out.error = lifted.diagnostic().code + ": " + lifted.diagnostic().message;
    out.status = "Unsupported";
    return out;
  }
  if (const auto verified = verify_ir(lifted.value()); !verified) {
    out.error =
        "emulation.invalid_ir: the lifted IR does not verify: " + verified.diagnostic().message;
    out.status = "Refused";
    return out;
  }
  if (token.is_cancelled()) {
    out.status = "Cancelled";
    return out;
  }

  DesktopEmulateCallees callees(document.loaded.image, document.analysis, summaries,
                                document.loaded.data);
  debug::EmulateFromStopOptions options;
  options.convention = emulate_convention(document.loaded.image);
  options.max_steps = out.max_steps;
  options.heap_size = heap_size;
  options.writable_image = request.writable_image;
  options.callees = callees.get();
  auto ran = debug::emulate_from_stop(adapter, document.loaded.image, document.loaded.data,
                                      lifted.value(), options);
  if (!ran) {
    out.error = ran.diagnostic().code + ": " + ran.diagnostic().message;
    out.status = "Refused";
    return out;
  }
  out.from_stop_static_pc = ran.value().capture.static_pc;
  out.from_stop_runtime_pc = ran.value().capture.runtime_pc;
  out.from_stop_refused_registers = ran.value().capture.refused_registers;
  out.from_stop_runtime_space = ran.value().ran_in_runtime_space;
  out.outcome = std::move(ran.value().outcome);
  const IrEmulationOutcome& outcome = *out.outcome;
  if (outcome.return_value.has_value()) {
    out.status = "Returned";
    out.comment_text = "emulation: from stop returned return=" +
                       components::format_address(*outcome.return_value) +
                       " steps=" + std::to_string(outcome.steps);
  } else {
    out.status = "Stopped";
    out.comment_text = "emulation: from stop stopped code=" + outcome.code +
                       " steps=" + std::to_string(outcome.steps);
  }
  out.data_range = file_backed_write_range(document, outcome);
  return out;
}

AsyncDecompileState::Output lift_and_format(const Document& document, const Function& target,
                                            const std::vector<UserLocalName>& locals,
                                            const std::vector<UserLocalType>& local_types,
                                            const std::map<std::uint64_t, std::string>& literals) {
  AsyncDecompileState::Output out;
  LiftOptions options;
  options.file_bytes = document.loaded.data;
  options.rtti = document.rtti;  // names vtable call sites when the image has RTTI (G10-T3)
  auto lifted = lift_function(document.loaded.image, document.analysis, target, options);
  if (!lifted) {
    out.status = "Unsupported";
    out.code = lifted.diagnostic().code;
    out.text = lifted.diagnostic().message;
    return out;
  }
  if (!locals.empty()) {
    // A refused set is not applied at all: the function keeps its unnamed locals, and the
    // refusal code is shown beside the pseudocode.
    auto applied = apply_user_local_names(lifted.value(), locals);
    if (!applied) {
      out.code = applied.diagnostic().code;
    }
  }
  if (!local_types.empty() && out.code.empty()) {
    // After the names, so a type declares the final name; skipped when the names were refused,
    // because the declarations would carry names the function does not show. A refusal is shown
    // like a name refusal (the code beside the pseudocode) and the types are not applied.
    auto applied = apply_user_local_types(lifted.value(), local_types);
    if (!applied) {
      out.code = applied.diagnostic().code;
    }
  }
  out.locals = locals_of(lifted.value());
  out.stack_frame = build_stack_frame_layout(lifted.value(), document.loaded.image.architecture);
  PseudocodeOptions pseudo_options;
  pseudo_options.string_literals = literals;
  pseudo_options.inline_note_comments = false;
  auto text = format_pseudocode_lines(lifted.value(), pseudo_options);
  if (!text) {
    out.status = "InvalidIR";
    out.code = text.diagnostic().code;
    out.text = text.diagnostic().code + ": " + text.diagnostic().message;
    return out;
  }
  // Build the note-bearing clipboard text directly from the formatted lines and function notes
  // instead of verifying and structuring the IR a second time (#402).
  auto sanitize_note = [](std::string value, bool escape_comment_end) {
    if (escape_comment_end) {
      std::size_t pos = 0;
      while ((pos = value.find("*/", pos)) != std::string::npos) {
        value.replace(pos, 2, "* /");
        pos += 3;
      }
    }
    for (char& ch : value) {
      if (ch == '\n' || ch == '\r') {
        ch = ' ';
      }
    }
    return value;
  };
  std::string clipboard_text;
  const auto& formatted = text.value();
  for (std::size_t i = 0; i < formatted.lines.size(); ++i) {
    const PseudocodeLine& pl = formatted.lines[i];
    clipboard_text += pl.text;
    std::string inline_notes;
    for (const IrNote& note : pl.notes) {
      if (note.code == "unsupported_instruction") {
        continue;  // line already prints `/* unsupported: ... */`
      }
      if (!inline_notes.empty()) {
        inline_notes += "; ";
      }
      inline_notes += sanitize_note(note.text, true);
    }
    if (!inline_notes.empty()) {
      clipboard_text += "  /* note: " + inline_notes + " */";
    }
    clipboard_text += '\n';
    if (i == 0 && !formatted.function_notes.empty()) {
      clipboard_text += "// note: ";
      for (std::size_t n = 0; n < formatted.function_notes.size(); ++n) {
        if (n != 0) {
          clipboard_text += "; ";
        }
        clipboard_text += sanitize_note(formatted.function_notes[n].text, false);
      }
      clipboard_text += '\n';
    }
  }
  out.status = lifted.value().partial ? "Partial" : "Complete";
  out.text = std::move(clipboard_text);
  out.lines = std::move(text.value().lines);
  out.function_notes = std::move(text.value().function_notes);
  return out;
}

std::string local_names_key(const std::vector<UserLocalName>& locals) {
  std::string key;
  for (const UserLocalName& local : locals) {
    key += local.variable + "=" + local.name + ";";
  }
  return key;
}

std::string local_types_key(const std::vector<UserLocalType>& types) {
  std::string key;
  for (const UserLocalType& type : types) {
    key += type.variable + "=" + type.declaration + ";";
  }
  return key;
}

/// The identity of one lifted text: the printed function name and the user's local names/types.
std::string cache_key(const Function& target, const std::vector<UserLocalName>& locals,
                      const std::vector<UserLocalType>& types,
                      const std::map<std::uint64_t, std::string>& literals) {
  std::string key = std::to_string(target.address) + ":" + target.name + "|" +
                    local_names_key(locals) + "|" + local_types_key(types);
  // The literals change what is printed, so they are part of the identity too.
  key += "|";
  for (const auto& [address, literal] : literals) {
    key += std::to_string(address) + "=" + literal + ";";
  }
  return key;
}

/// The C literals of the strings the user defined in this document (G12-T2), from the annotation
/// snapshot. Built on the render thread, so the worker never reads the annotations.
std::map<std::uint64_t, std::string> literals_of(const Document& document,
                                                 const Annotations* annotations) {
  if (annotations == nullptr || annotations->data_ranges.empty()) {
    return {};
  }
  std::vector<Annotation> rows;
  rows.reserve(annotations->data_ranges.size());
  for (const auto& [address, text] : annotations->data_ranges) {
    Annotation row;
    row.kind = AnnotationKind::DataRange;
    row.address = address;
    row.text = text;
    rows.push_back(std::move(row));
  }
  return string_literals(rows, document.loaded.image, document.loaded.data);
}

}  // namespace

void AsyncDecompileState::reset_cache_for(const Document* document) {
  // Caller holds `mutex`.
  if (cache_document != document) {
    cache_document = document;
    cache.clear();
    scheduler.cancel_all();  // nothing queued for the old document is useful
  }
}

void AsyncDecompileState::request_lift(std::uint64_t gen, std::shared_ptr<const Document> doc,
                                       LiftRequest request) {
  if (!doc) {
    return;
  }
  const std::string key =
      cache_key(request.function, request.locals, request.local_types, request.string_literals);
  {
    std::lock_guard<std::mutex> lock(mutex);
    current_generation = gen;
    ready = false;
    reset_cache_for(doc.get());
    const auto hit = cache.find(key);
    if (hit != cache.end()) {
      ready_status = hit->second.status;
      ready_code = hit->second.code;
      ready_text = hit->second.text;
      ready_lines = hit->second.lines;
      ready_function_notes = hit->second.function_notes;
      ready_locals = hit->second.locals;
      ready_stack_frame = hit->second.stack_frame;
      ready_address = request.function.address;
      ready_name = key;
      ready = true;
      return;
    }
  }
  scheduler.submit(
      JobPriority::Visible,
      [this, gen, doc, request, key](const CancellationToken& token) {
        {
          std::lock_guard<std::mutex> lock(mutex);
          if (current_generation != gen || token.is_cancelled()) {
            return;  // superseded before the CPU-heavy part
          }
        }
        Output out = lift_and_format(*doc, request.function, request.locals, request.local_types,
                                     request.string_literals);
        std::lock_guard<std::mutex> lock(mutex);
        if (cache_document == doc.get()) {
          cache[key] = out;
        }
        if (current_generation == gen) {
          ready_status = std::move(out.status);
          ready_code = std::move(out.code);
          ready_text = std::move(out.text);
          ready_lines = std::move(out.lines);
          ready_function_notes = std::move(out.function_notes);
          ready_locals = std::move(out.locals);
          ready_stack_frame = std::move(out.stack_frame);
          ready_address = request.function.address;
          ready_name = key;
          ready = true;
        }
      },
      "visible");
}

void AsyncDecompileState::prefetch(const std::shared_ptr<const Document>& doc,
                                   std::vector<LiftRequest> targets) {
  if (!doc) {
    return;
  }
  for (LiftRequest& target : targets) {
    const std::string key =
        cache_key(target.function, target.locals, target.local_types, target.string_literals);
    {
      std::lock_guard<std::mutex> lock(mutex);
      reset_cache_for(doc.get());
      if (cache.count(key) != 0) {
        continue;
      }
    }
    scheduler.submit(
        JobPriority::Background,
        [this, doc, target = std::move(target), key](const CancellationToken& token) {
          if (token.is_cancelled()) {
            return;
          }
          Output out = lift_and_format(*doc, target.function, target.locals, target.local_types,
                                       target.string_literals);
          std::lock_guard<std::mutex> lock(mutex);
          if (cache_document == doc.get() && !token.is_cancelled()) {
            cache.emplace(key, std::move(out));
          }
        },
        "prefetch:" + key);
  }
}

void AsyncEmulateState::start(std::shared_ptr<const Document> doc, EmulateRequest request) {
  if (!doc) {
    return;
  }
  std::uint64_t gen = 0;
  {
    std::lock_guard<std::mutex> lock(mutex);
    gen = ++generation;
    running = true;
    error.clear();
    outcome.reset();
    comment_text.clear();
    data_range.reset();
    status = "Running...";
    function_address = request.function.address;
    function_name = request.function.name;
    document_key = doc->loaded.image.sha256 + "|" + doc->loaded.image.path;
    writable_image = request.writable_image;
    from_stop = request.from_stop;
    from_stop_static_pc = 0;
    from_stop_runtime_pc = 0;
    from_stop_refused_registers.clear();
    from_stop_runtime_space = false;
  }
  scheduler.cancel_all();  // a newer run supersedes one still queued or running
  scheduler.submit(
      JobPriority::Visible,
      [this, gen, doc, request](const CancellationToken& token) {
        EmulateOutput out = request.from_stop ? run_emulation_from_stop(*doc, request, token)
                                              : run_emulation(*doc, request, token);
        std::lock_guard<std::mutex> lock(mutex);
        if (generation != gen) {
          return;  // superseded: its result is not shown
        }
        running = false;
        error = std::move(out.error);
        status = std::move(out.status);
        outcome = std::move(out.outcome);
        comment_text = std::move(out.comment_text);
        data_range = out.data_range;
        from_stop = out.from_stop;
        from_stop_static_pc = out.from_stop_static_pc;
        from_stop_runtime_pc = out.from_stop_runtime_pc;
        from_stop_refused_registers = std::move(out.from_stop_refused_registers);
        from_stop_runtime_space = out.from_stop_runtime_space;
        if (out.max_steps != 0) {
          max_steps = out.max_steps;
        }
      },
      "emulate");
}

void AsyncEmulateState::wait() {
  scheduler.wait_idle();
}

}  // namespace donkey::ui

namespace donkey::ui::views {

namespace {

const Function* selected_function(const Document& document, std::uint64_t address) {
  const AnalysisResult& analysis = document.analysis;
  if (analysis.functions.empty()) {
    return nullptr;
  }
  for (const Function& function : analysis.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  // Fall back to the function whose estimated extent contains the selection.
  for (const Function& function : analysis.functions) {
    if (function.has_extent && address >= function.address && address < function.end_address) {
      return &function;
    }
  }
  return &analysis.functions.front();
}

/// The user's names for the locals of the function at `address`, in key order.
std::vector<UserLocalName> local_names_of(const Annotations* annotations, std::uint64_t address) {
  std::vector<UserLocalName> names;
  if (annotations == nullptr) {
    return names;
  }
  for (auto it = annotations->local_names.lower_bound({address, std::string()});
       it != annotations->local_names.end() && it->first.first == address; ++it) {
    names.push_back(UserLocalName{it->first.second, it->second});
  }
  return names;
}

/// The user's types for the locals of the function at `address`, in key order (G12-T3).
std::vector<UserLocalType> local_types_of(const Annotations* annotations, std::uint64_t address) {
  std::vector<UserLocalType> types;
  if (annotations == nullptr) {
    return types;
  }
  for (auto it = annotations->local_types.lower_bound({address, std::string()});
       it != annotations->local_types.end() && it->first.first == address; ++it) {
    types.push_back(UserLocalType{it->first.second, it->second});
  }
  return types;
}

/// Lifts and formats one function asynchronously off the render thread, caching
/// the result in the shared UI state. The render thread never executes CPU-heavy
/// lifting synchronously.
void refresh(UiState& state, const Document& document, const Function& function) {
  const std::string* renamed =
      state.annotations != nullptr ? state.annotations->rename_at(function.address) : nullptr;
  Function target = function;
  if (renamed != nullptr) {
    target.name = *renamed;
  }
  const std::vector<UserLocalName> locals = local_names_of(state.annotations, function.address);
  const std::vector<UserLocalType> types = local_types_of(state.annotations, function.address);
  // What is shown is identified by the printed name and the local names/types, as the cache key is.
  const std::map<std::uint64_t, std::string> literals = literals_of(document, state.annotations);
  const std::string identity = cache_key(target, locals, types, literals);

  // 1. If currently showing this exact function and not in progress, nothing to do.
  if (state.pseudocode_document == &document && state.pseudocode_address == function.address &&
      state.pseudocode_function == identity && !state.pseudocode_in_progress) {
    return;
  }

  // 2. Check if background decompiler finished.
  if (state.async_decompile) {
    std::lock_guard<std::mutex> lock(state.async_decompile->mutex);
    if (state.async_decompile->ready && state.async_decompile->ready_address == function.address &&
        state.async_decompile->ready_name == identity && state.pseudocode_document == &document) {
      state.pseudocode_status = std::move(state.async_decompile->ready_status);
      state.pseudocode_code = std::move(state.async_decompile->ready_code);
      state.pseudocode_text = std::move(state.async_decompile->ready_text);
      state.pseudocode_lines = std::move(state.async_decompile->ready_lines);
      state.pseudocode_function_notes = std::move(state.async_decompile->ready_function_notes);
      state.pseudocode_locals = std::move(state.async_decompile->ready_locals);
      state.pseudocode_stack_frame = std::move(state.async_decompile->ready_stack_frame);
      if (state.selected_local.empty() && !state.pseudocode_locals.empty()) {
        state.selected_local = state.pseudocode_locals.front().variable;
      }
      state.pseudocode_address = function.address;
      state.pseudocode_function = identity;
      state.pseudocode_in_progress = false;
      state.async_decompile->ready = false;
      return;
    }
  }

  // 3. If already in progress for this exact function, wait for it to complete.
  if (state.pseudocode_document == &document && state.pseudocode_address == function.address &&
      state.pseudocode_function == identity && state.pseudocode_in_progress) {
    return;
  }

  // 4. Otherwise, initiate asynchronous lift off the UI render thread.
  // A different function or document starts a new local list; renaming a local of the same
  // function keeps the list while its new text lifts.
  if (state.pseudocode_document != &document || state.pseudocode_address != function.address) {
    state.pseudocode_locals.clear();
    state.pseudocode_stack_frame = {};
    state.selected_local.clear();
  }
  state.pseudocode_document = &document;
  state.pseudocode_address = function.address;
  state.pseudocode_function = identity;
  state.pseudocode_status = "Lifting";
  state.pseudocode_code.clear();
  state.pseudocode_text = "Lifting in background...";
  state.pseudocode_lines.clear();
  state.pseudocode_function_notes.clear();
  state.pseudocode_in_progress = true;

  if (!state.async_decompile) {
    state.async_decompile = std::make_shared<AsyncDecompileState>();
  }

  std::uint64_t gen = 0;
  {
    std::lock_guard<std::mutex> lock(state.async_decompile->mutex);
    gen = ++state.async_decompile->current_generation;
  }

  state.async_decompile->request_lift(gen, state.pseudocode_document_owner,
                                      LiftRequest{std::move(target), locals, types, literals});

  // Callees are the likeliest next stop; lift a few in the background.
  constexpr std::size_t kPrefetch = 4;
  std::vector<LiftRequest> next;
  for (const CallGraphEdge& edge : document.analysis.call_graph.callees_of(function.address)) {
    if (next.size() >= kPrefetch) {
      break;
    }
    for (const Function& candidate : document.analysis.functions) {
      if (candidate.address == edge.callee &&
          std::none_of(next.begin(), next.end(), [&](const LiftRequest& request) {
            return request.function.address == candidate.address;
          })) {
        Function callee = candidate;
        if (state.annotations != nullptr) {
          if (const std::string* rename = state.annotations->rename_at(candidate.address)) {
            callee.name = *rename;
          }
        }
        next.push_back(LiftRequest{std::move(callee),
                                   local_names_of(state.annotations, candidate.address),
                                   local_types_of(state.annotations, candidate.address), literals});
        break;
      }
    }
  }
  state.async_decompile->prefetch(state.pseudocode_document_owner, std::move(next));
}

/// The Emulate panel under the pseudocode (G27-T3): typed register presets,
/// the step cap and the T2 writable-image/stub-heap controls, Run, and the
/// last outcome with its registers and memory writes. The run itself is on
/// the scheduler (AsyncEmulateState); the panel only starts it and reads the
/// published snapshot, copied out under the mutex each frame.
void draw_emulate_panel(const Document& document, UiState& state, const Function& function) {
  if (!state.emulate) {
    state.emulate = std::make_shared<AsyncEmulateState>();
  }
  AsyncEmulateState& emulate = *state.emulate;
  struct Snapshot {
    bool running = false;
    std::string error;
    std::string status;
    std::uint64_t function_address = 0;
    std::string document_key;
    std::optional<IrEmulationOutcome> outcome;
    std::optional<std::pair<std::uint64_t, std::size_t>> data_range;
    std::size_t max_steps = 1'000'000;
    bool writable_image = false;
    bool from_stop = false;
    std::uint64_t from_stop_static_pc = 0;
    std::uint64_t from_stop_runtime_pc = 0;
    std::vector<std::string> from_stop_refused_registers;
    bool from_stop_runtime_space = false;
  };
  Snapshot snap;
  {
    std::lock_guard<std::mutex> lock(emulate.mutex);
    snap.running = emulate.running;
    snap.error = emulate.error;
    snap.status = emulate.status;
    snap.function_address = emulate.function_address;
    snap.document_key = emulate.document_key;
    snap.outcome = emulate.outcome;
    snap.data_range = emulate.data_range;
    snap.max_steps = emulate.max_steps;
    snap.writable_image = emulate.writable_image;
    snap.from_stop = emulate.from_stop;
    snap.from_stop_static_pc = emulate.from_stop_static_pc;
    snap.from_stop_runtime_pc = emulate.from_stop_runtime_pc;
    snap.from_stop_refused_registers = emulate.from_stop_refused_registers;
    snap.from_stop_runtime_space = emulate.from_stop_runtime_space;
  }

  ImGui::Separator();
  if (!ImGui::CollapsingHeader("Emulate")) {
    return;
  }
  ImGui::TextDisabled(
      "Interpret this function's verified IR over a copy of the bytes (never native code).");
  if (snap.from_stop) {
    ImGui::TextDisabled("Last run: from a debugger stop at static %s (runtime %s).",
                        components::format_address(snap.from_stop_static_pc).c_str(),
                        components::format_address(snap.from_stop_runtime_pc).c_str());
    if (snap.from_stop_runtime_space) {
      ImGui::TextDisabled("Ran in the runtime address space (non-zero ASLR delta).");
    }
    if (!snap.from_stop_refused_registers.empty()) {
      std::string refused;
      for (const std::string& name : snap.from_stop_refused_registers) {
        refused += (refused.empty() ? "" : ", ") + name;
      }
      ImGui::TextDisabled("Registers not preset from the stop: %s.", refused.c_str());
    }
  }
  ImGui::TextDisabled("Registers, one name=value per line; unlisted registers are zero.");
  // Not disabled while a run is in flight: Run again supersedes it (its stale
  // result is discarded; the run itself is not cancellable).
  ImGui::SetNextItemWidth(-1.0f);
  ImGui::InputTextMultiline("##emulate_registers", state.emulate_registers,
                            sizeof(state.emulate_registers), ImVec2(0.0f, 36.0f));
  ImGui::TextDisabled("Max steps");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(110.0f);
  ImGui::InputText("##emulate_max_steps", state.emulate_max_steps, sizeof(state.emulate_max_steps));
  ImGui::SameLine();
  ImGui::Checkbox("Writable image copy", &state.emulate_writable_image);
  ImGui::SameLine();
  ImGui::Checkbox("Stub heap", &state.emulate_stub_heap);
  if (state.emulate_stub_heap) {
    ImGui::SameLine();
    ImGui::SetNextItemWidth(110.0f);
    ImGui::InputText("##emulate_heap_size", state.emulate_heap_size,
                     sizeof(state.emulate_heap_size));
    ImGui::SameLine();
    ImGui::TextDisabled("heap bytes");
  }
  const bool run_clicked = ImGui::Button("Run emulation");

  if (run_clicked && state.pseudocode_document_owner) {
    EmulateRequest request;
    request.function = function;
    // The user's rename is the name the pseudocode shows; the run's identity
    // (the comment's address) is the function's entry either way.
    if (state.annotations != nullptr) {
      if (const std::string* rename = state.annotations->rename_at(function.address)) {
        request.function.name = *rename;
      }
    }
    request.registers_text = state.emulate_registers;
    request.max_steps_text = state.emulate_max_steps;
    request.heap_size_text = state.emulate_stub_heap ? state.emulate_heap_size : "0";
    request.writable_image = state.emulate_writable_image;
    emulate.start(state.pseudocode_document_owner, std::move(request));
    return;
  }

  if (snap.running) {
    ImGui::TextDisabled(
        "Running on a background thread; a newer run replaces this one. A run in "
        "flight cannot be cancelled (its step cap bounds it).");
    return;
  }
  if (!snap.error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::TextWrapped("%s", snap.error.c_str());
    ImGui::PopStyleColor();
    return;
  }
  if (!snap.outcome.has_value()) {
    ImGui::TextDisabled("No emulation run yet for %s.",
                        components::format_address(function.address).c_str());
    return;
  }
  const IrEmulationOutcome& outcome = *snap.outcome;
  if (outcome.return_value.has_value()) {
    ImGui::TextColored(components::status_color("Complete"), "Returned %s in %zu of %zu steps",
                       components::format_address(*outcome.return_value).c_str(), outcome.steps,
                       snap.max_steps);
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::TextWrapped("Stopped: %s (%s) at %s, block %zu, statement %zu", outcome.code.c_str(),
                       outcome.message.c_str(),
                       components::format_address(outcome.source_address).c_str(), outcome.block,
                       outcome.statement);
    ImGui::PopStyleColor();
  }
  if (outcome.heap_size != 0) {
    ImGui::TextDisabled("Stub heap %s (%zu bytes, %zu used)",
                        components::format_address(outcome.heap_base).c_str(), outcome.heap_size,
                        outcome.heap_used);
  }
  if (snap.writable_image) {
    ImGui::TextDisabled("Writable image copy (the file bytes are unchanged).");
  }
  if (!outcome.registers.empty()) {
    ImGui::TextDisabled("Registers");
    for (const IrRegisterValue& reg : outcome.registers) {
      ImGui::Text("  %s = %s", reg.name.c_str(), components::format_address(reg.value).c_str());
    }
  }
  if (outcome.memory_writes.empty()) {
    ImGui::TextDisabled("Memory writes: none");
  } else {
    ImGui::TextDisabled("Memory writes");
    static constexpr char kDigits[] = "0123456789abcdef";
    for (const IrMemoryWrite& write : outcome.memory_writes) {
      std::string hex;
      const std::size_t shown = std::min<std::size_t>(write.bytes.size(), 32);
      for (std::size_t i = 0; i < shown; ++i) {
        hex.push_back(kDigits[write.bytes[i] >> 4U]);
        hex.push_back(kDigits[write.bytes[i] & 0xFU]);
      }
      if (write.bytes.size() > shown) {
        hex += "...";
      }
      ImGui::Text("  %s: %s (%zu bytes)", components::format_address(write.address).c_str(),
                  hex.c_str(), write.bytes.size());
    }
    if (outcome.memory_writes_truncated) {
      ImGui::TextDisabled("  ... (truncated at 64 KiB)");
    }
  }

  const bool same_document =
      snap.document_key.empty() ||
      snap.document_key == document.loaded.image.sha256 + "|" + document.loaded.image.path;
  if (snap.function_address != function.address) {
    ImGui::TextDisabled("Last run was for the function at %s.",
                        components::format_address(snap.function_address).c_str());
  }
  if (!same_document) {
    ImGui::TextDisabled("That run was for another document; run it here to store its result.");
  }
  ImGui::BeginDisabled(!same_document);
  if (ImGui::Button("Store as comment")) {
    state.emulate_store_comment_requested = true;
  }
  ImGui::EndDisabled();
  ImGui::SameLine();
  ImGui::BeginDisabled(!snap.data_range.has_value() || !same_document);
  if (ImGui::Button("Define written data")) {
    state.emulate_store_data_requested = true;
  }
  ImGui::EndDisabled();
  if (snap.data_range.has_value()) {
    ImGui::TextDisabled("The writes form one file-backed range at %s (%zu bytes).",
                        components::format_address(snap.data_range->first).c_str(),
                        snap.data_range->second);
  } else {
    ImGui::TextDisabled("No single file-backed write range to define.");
  }
  ImGui::TextDisabled("Stored results are ordinary annotations: undoable, kept by the project.");
}

}  // namespace

void decompiler(const Document& document, UiState& state) {
  const Function* function = selected_function(document, state.selected_address);
  if (function == nullptr) {
    state.decompiler_visible_rows = 0;
    ImGui::TextDisabled("No function seeds were discovered.");
    return;
  }
  refresh(state, document, *function);

  // F2 (IDA's rename key): rename the selected local. Function renames keep their N gesture.
  // The modal is drawn by the Workspace.
  if (!ImGui::GetIO().WantTextInput &&
      ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
      ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
    if (const LocalEntry* target = state.local_to_rename()) {
      state.request_local_rename(function->address, target->variable, target->name);
    }
  }

  // The pseudocode keeps the symbol as the engine names it (a C identifier); the readable name is
  // the first item of the header row, with the raw symbol as its tooltip (G10-T4).
  const std::string header_name = shown_function_name(state, *function);
  ImGui::TextUnformatted(header_name.c_str());
  if (ImGui::IsItemHovered() && header_name != function->name) {
    ImGui::SetTooltip("%s", function->name.c_str());
  }
  if (ImGui::BeginPopupContextItem("##functionmenu")) {
    const std::string* rename =
        state.annotations != nullptr ? state.annotations->rename_at(function->address) : nullptr;
    if (ImGui::MenuItem("Rename function…")) {
      state.request_annotation(AnnotationKind::Rename, function->address,
                               rename != nullptr ? *rename : function->name);
    }
    if (ImGui::MenuItem("Comment…")) {
      const std::string* comment =
          state.annotations != nullptr ? state.annotations->comment_at(function->address) : nullptr;
      state.request_annotation(AnnotationKind::Comment, function->address,
                               comment != nullptr ? *comment : std::string());
    }
    ImGui::EndPopup();
  }
  ImGui::SameLine();
  ImGui::TextDisabled("%s", components::format_address(function->address).c_str());
  ImGui::SameLine();
  components::badge(state.pseudocode_status, components::status_color(state.pseudocode_status));
  if (ImGui::IsItemHovered()) {
    ImGui::BeginTooltip();
    ImGui::TextDisabled("Verified IR only; no string-formatted or model-generated code.");
    if (!state.pseudocode_code.empty()) {
      ImGui::TextUnformatted(state.pseudocode_code.c_str());
    }
    for (const IrNote& note : state.pseudocode_function_notes) {
      ImGui::Text("[%s] %s", note.code.c_str(), note.text.c_str());
    }
    ImGui::EndTooltip();
  }
  if (!state.pseudocode_function_notes.empty()) {
    ImGui::SameLine();
    char label[64];
    std::snprintf(label, sizeof(label), "%zu function note%s",
                  state.pseudocode_function_notes.size(),
                  state.pseudocode_function_notes.size() == 1 ? "" : "s");
    ImGui::TextDisabled("%s", label);
    if (ImGui::IsItemHovered()) {
      ImGui::BeginTooltip();
      for (const IrNote& note : state.pseudocode_function_notes) {
        ImGui::Text("[%s] %s", note.code.c_str(), note.text.c_str());
      }
      ImGui::EndTooltip();
    }
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Copy")) {
    ImGui::SetClipboardText(state.pseudocode_text.c_str());
  }
  if (state.pseudocode_code.rfind("ir.local_", 0) == 0) {
    ImGui::TextDisabled("Local names or types refused (%s); showing the pseudocode without them.",
                        state.pseudocode_code.c_str());
  }
  // The debug-info prototype is shown beside, not inside, the pseudocode:
  // the pseudocode stays the engine's canonical output (same as the CLI).
  if (document.debug_info) {
    if (const DebugFunction* debug = document.debug_info->function_at(function->address)) {
      ImGui::TextDisabled("%s prototype: %s", debug->provenance.label().c_str(),
                          document.debug_info->prototype(*debug).c_str());
    }
  }

  // The locals of the lift (G12-T3): a parameter ("arg:<index>"), a frame slot
  // ("frame:<base>:<offset>") or a register ("reg:<register>"). A row is renamed by its context
  // menu, a double click or F2, and
  // typed from its context menu or the palette; the Type column shows the declaration the
  // pseudocode prints for a typed local.
  if (!state.pseudocode_locals.empty() && ImGui::CollapsingHeader("Locals")) {
    const ImGuiTableFlags local_flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                        ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("##locals", 3, local_flags, ImVec2(0.0f, 110.0f))) {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("Local", ImGuiTableColumnFlags_WidthStretch, 1.2f);
      ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch, 0.9f);
      ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 1.4f);
      ImGui::TableHeadersRow();
      for (const LocalEntry& local : state.pseudocode_locals) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::PushID(local.variable.c_str());
        if (ImGui::Selectable(
                local.name.empty() ? "<slot>" : local.name.c_str(),
                local.variable == state.selected_local,
                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
          state.selected_local = local.variable;
          if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            state.request_local_rename(function->address, local.variable, local.name);
          }
        }
        if (ImGui::BeginPopupContextItem("##localmenu")) {
          if (ImGui::MenuItem("Rename…", "F2")) {
            state.selected_local = local.variable;
            state.request_local_rename(function->address, local.variable, local.name);
          }
          if (ImGui::MenuItem("Remove name", nullptr, false, !local.name.empty())) {
            state.selected_local = local.variable;
            state.request_local_rename(function->address, local.variable, "");
          }
          // A register local can be named but not typed yet (G12-T3).
          if (ImGui::MenuItem("Type…", nullptr, false, local.variable.rfind("reg:", 0) != 0)) {
            state.selected_local = local.variable;
            // Prefill with the stored snippet (the template without its declarator).
            std::string snippet;
            if (state.annotations != nullptr) {
              if (const std::string* stored =
                      state.annotations->local_type_at(function->address, local.variable)) {
                snippet = *stored;
                const std::string declarator(kLocalTypeDeclarator);
                if (const std::size_t at = snippet.find(declarator); at != std::string::npos) {
                  snippet.replace(at, declarator.size(), "");
                }
                while (!snippet.empty() && snippet.back() == ' ') {
                  snippet.pop_back();
                }
              }
            }
            state.request_local_type(function->address, local.variable, snippet);
          }
          if (ImGui::MenuItem("Remove type", nullptr, false, !local.type.empty())) {
            state.selected_local = local.variable;
            state.request_local_type(function->address, local.variable, "");
          }
          ImGui::EndPopup();
        }
        ImGui::TableSetColumnIndex(1);
        ImGui::TextDisabled("%s", local.variable.c_str());
        ImGui::TableSetColumnIndex(2);
        if (local.type.empty()) {
          ImGui::TextDisabled("—");
        } else {
          ImGui::TextUnformatted(local.type.c_str());
        }
        ImGui::PopID();
      }
      ImGui::EndTable();
    }
    ImGui::TextDisabled(
        "F2 renames the selected local; a row menu or the palette types it. "
        "Name and type are display only.");
  }
  const auto prefill_local_type_snippet = [&](const std::string& variable) {
    std::string snippet;
    if (state.annotations != nullptr) {
      if (const std::string* stored =
              state.annotations->local_type_at(function->address, variable)) {
        snippet = *stored;
        const std::string declarator(kLocalTypeDeclarator);
        if (const std::size_t at = snippet.find(declarator); at != std::string::npos) {
          snippet.replace(at, declarator.size(), "");
        }
        while (!snippet.empty() && snippet.back() == ' ') {
          snippet.pop_back();
        }
      }
    }
    return snippet;
  };
  if (!state.pseudocode_stack_frame.rows.empty() &&
      ImGui::CollapsingHeader("Stack Frame", ImGuiTreeNodeFlags_None)) {
    const StackFrameLayout& frame = state.pseudocode_stack_frame;
    ImGui::TextDisabled("base: %s | %zu local(s) (%llu B), %zu stack arg(s)",
                        frame.primary_base.c_str(), frame.local_count,
                        static_cast<unsigned long long>(frame.local_area_bytes), frame.arg_count);
    const ImGuiTableFlags frame_flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg |
                                        ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("##stackframe", 5, frame_flags, ImVec2(0.0f, 130.0f))) {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("Offset", ImGuiTableColumnFlags_WidthFixed, 96.0f);
      ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 48.0f);
      ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.2f);
      ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 1.2f);
      ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthFixed, 86.0f);
      ImGui::TableHeadersRow();
      for (std::size_t idx = 0; idx < frame.rows.size(); ++idx) {
        const StackFrameRow& row = frame.rows[idx];
        const std::string offset_text = row.base_reg + format_signed_hex_offset(row.offset);
        ImGui::TableNextRow();
        ImGui::PushID(static_cast<int>(idx));
        ImGui::TableSetColumnIndex(0);
        if (row.editable) {
          if (ImGui::Selectable(
                  offset_text.c_str(), row.variable_key == state.selected_local,
                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
            state.selected_local = row.variable_key;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
              state.request_local_rename(function->address, row.variable_key, row.name);
            }
          }
          if (ImGui::BeginPopupContextItem("##framemenu")) {
            if (ImGui::MenuItem("Rename…", "F2")) {
              state.selected_local = row.variable_key;
              state.request_local_rename(function->address, row.variable_key, row.name);
            }
            if (ImGui::MenuItem("Remove name", nullptr, false, !row.name.empty())) {
              state.selected_local = row.variable_key;
              state.request_local_rename(function->address, row.variable_key, "");
            }
            if (ImGui::MenuItem("Type…")) {
              state.selected_local = row.variable_key;
              state.request_local_type(function->address, row.variable_key,
                                       prefill_local_type_snippet(row.variable_key));
            }
            if (ImGui::MenuItem("Remove type", nullptr, false, !row.type.empty())) {
              state.selected_local = row.variable_key;
              state.request_local_type(function->address, row.variable_key, "");
            }
            ImGui::EndPopup();
          }
        } else {
          ImGui::TextDisabled("%s", offset_text.c_str());
        }
        ImGui::TableSetColumnIndex(1);
        ImGui::TextDisabled("%llu", static_cast<unsigned long long>(row.size));
        ImGui::TableSetColumnIndex(2);
        if (row.editable) {
          ImGui::TextUnformatted(row.name.empty() ? "<slot>" : row.name.c_str());
        } else {
          ImGui::TextDisabled("%s", row.name.c_str());
        }
        ImGui::TableSetColumnIndex(3);
        if (row.type.empty()) {
          ImGui::TextDisabled("—");
        } else if (row.editable) {
          ImGui::TextUnformatted(row.type.c_str());
        } else {
          ImGui::TextDisabled("%s", row.type.c_str());
        }
        ImGui::TableSetColumnIndex(4);
        ImGui::TextDisabled("%s", stack_slot_kind_name(row.kind));
        ImGui::PopID();
      }
      ImGui::EndTable();
    }
  }
  ImGui::Separator();
  // The line the shared selection points at, if the pseudocode has one.
  std::size_t selected_line = static_cast<std::size_t>(-1);
  for (std::size_t i = 0; i < state.pseudocode_lines.size(); ++i) {
    const auto& line = state.pseudocode_lines[i];
    if (line.has_source_address && line.source_address == state.selected_address) {
      selected_line = i;
      break;
    }
  }
  // The pseudocode child leaves room for the Emulate panel under it (G27-T3).
  const float available = ImGui::GetContentRegionAvail().y;
  const bool emulate_open = ImGui::GetStateStorage()->GetBool(ImGui::GetID("Emulate"));
  const float pseudocode_height = std::max(
      80.0f, emulate_open ? available * 0.55f : available - ImGui::GetFrameHeightWithSpacing());
  ImGui::BeginChild("##pseudocode", ImVec2(0.0f, pseudocode_height), ImGuiChildFlags_None,
                    ImGuiWindowFlags_HorizontalScrollbar);
  const float scrollbar_h = ImGui::GetScrollMaxX() > 0.0f ? ImGui::GetStyle().ScrollbarSize : 0.0f;
  const float pseudocode_body_h = std::max(
      0.0f, ImGui::GetWindowHeight() - scrollbar_h - 2.0f * ImGui::GetStyle().WindowPadding.y);
  float measured_line_step = 0.0f;
  if (state.pseudocode_in_progress) {
    const std::string shown = shown_function_name(state, *function);
    ImGui::TextDisabled("Decompiling %s in background...", shown.c_str());
    if (ImGui::IsItemHovered() && shown != function->name) {
      ImGui::SetTooltip("%s", function->name.c_str());
    }
  } else if (state.pseudocode_status == "Unsupported" || state.pseudocode_status == "InvalidIR") {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::TextWrapped("%s", state.pseudocode_text.c_str());
    ImGui::PopStyleColor();
    if (state.pseudocode_status == "Unsupported") {
      ImGui::Spacing();
      ImGui::TextWrapped(
          "The lifter models a documented x86-64 subset. Other architectures "
          "return an explicit refusal instead of wrong pseudocode.");
    }
  } else {
    if (state.follow_selection) {
      if (selected_line != static_cast<std::size_t>(-1)) {
        const float row_height = ImGui::GetTextLineHeightWithSpacing();
        const float visible = ImGui::GetWindowHeight() - 2.0f * row_height;
        const float row = static_cast<float>(selected_line) * row_height;
        if (row < ImGui::GetScrollY() || row > ImGui::GetScrollY() + visible) {
          ImGui::SetScrollY(std::max(0.0f, row - visible / 3.0f));
        }
      }
      // Followed: the finished pseudocode of this function is on screen (the selected line is
      // scrolled to when the address maps to one). A function entry need not be the source of a
      // line -- prologue instructions can print none -- so the marker is the function shown, not
      // the exact selection (G17-T5). Set only with finished lines, so a lift in progress never
      // claims to have followed.
      state.followed(SynchronisedView::Decompiler) = function->address;
    }
    bool prev_line_plain = false;
    float prev_line_y = 0.0f;
    for (std::size_t i = 0; i < state.pseudocode_lines.size(); ++i) {
      const auto& line = state.pseudocode_lines[i];
      const bool has_addr = line.has_source_address;
      const bool selected = has_addr && state.selected_address == line.source_address;
      const bool has_notes = !line.notes.empty();
      const float line_y = ImGui::GetCursorScreenPos().y;
      if (measured_line_step <= 0.0f && prev_line_plain && line_y > prev_line_y) {
        measured_line_step = line_y - prev_line_y;
      }
      prev_line_plain = !(selected && has_notes);
      prev_line_y = line_y;
      if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.9f, 0.4f, 1.0f));
      }
      char num[32];
      std::snprintf(num, sizeof(num), "%3zu ", i + 1);
      // Lines repeat (the same note on several lines, empty lines): the line number is the
      // identity, or Dear ImGui reports conflicting IDs under the pointer.
      ImGui::PushID(static_cast<int>(i));
      ImGui::TextDisabled("%s", num);
      ImGui::SameLine(0.0f, 2.0f);
      if (has_notes) {
        ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Partial"));
        ImGui::TextUnformatted("[!]");
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) {
          ImGui::BeginTooltip();
          for (const IrNote& note : line.notes) {
            ImGui::Text("[%s] %s", note.code.c_str(), note.text.c_str());
          }
          ImGui::EndTooltip();
        }
        ImGui::SameLine(0.0f, 4.0f);
      }
      if (ImGui::Selectable(line.text.c_str(), selected)) {
        if (has_addr) {
          state.navigate_to(line.source_address, &document);
        }
      }
      if (has_notes && ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        for (const IrNote& note : line.notes) {
          ImGui::Text("[%s] %s", note.code.c_str(), note.text.c_str());
        }
        ImGui::EndTooltip();
      }
      if (selected && has_notes) {
        ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Partial"));
        for (const IrNote& note : line.notes) {
          ImGui::TextWrapped("      [%s] %s", note.code.c_str(), note.text.c_str());
        }
        ImGui::PopStyleColor();
      }
      ImGui::PopID();
      if (selected) {
        ImGui::PopStyleColor();
      }
    }
  }
  const float line_step =
      measured_line_step > 0.0f ? measured_line_step : ImGui::GetTextLineHeightWithSpacing();
  state.decompiler_visible_rows =
      line_step > 0.0f ? static_cast<int>(std::floor(pseudocode_body_h / line_step)) : 0;
  ImGui::EndChild();

  draw_emulate_panel(document, state, *function);
}

}  // namespace donkey::ui::views
