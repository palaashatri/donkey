#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "donkey/core/result.h"

namespace donkey::debug {

enum class SessionState : std::uint8_t {
  Disconnected = 0,
  Launching,
  Attaching,
  Running,
  Stopped,
  Terminating,
  Detached,
  Exited,
  Error,
};

const char* session_state_name(SessionState state) noexcept;

enum class StopReason : std::uint8_t {
  None = 0,
  Entrypoint,
  Breakpoint,
  SingleStep,
  Signal,
  Exception,
  UserPause,
  Exited,
  Watchpoint,
};

const char* stop_reason_name(StopReason reason) noexcept;

struct RegisterValue {
  std::string name;
  std::uint64_t value = 0;
  std::uint8_t size = 8;
};

struct StackFrame {
  std::uint32_t index = 0;
  std::uint64_t instruction_pointer = 0;
  std::uint64_t stack_pointer = 0;
  std::uint64_t frame_pointer = 0;
  std::string module_name;
  std::string function_name;
  std::uint64_t static_address = 0;
};

struct DebugThread {
  std::uint64_t id = 0;
  std::string name;
  bool is_current = false;
  StopReason stop_reason = StopReason::None;
};

struct DebugModule {
  std::string name;
  std::string path;
  std::uint64_t base_address = 0;
  std::uint64_t size = 0;
};

struct Breakpoint {
  std::uint64_t id = 0;
  std::uint64_t address = 0;
  bool enabled = true;
  std::uint64_t hit_count = 0;
  std::string condition;
};

/// The access a hardware watchpoint traps on. Native Linux x86-64 currently accepts Write and
/// ReadWrite only (rejecting Read with `debug.watch_kind`); RSP `Z3` encodes a read-only
/// watchpoint when a remote stub supports it.
enum class WatchKind : std::uint8_t {
  Write = 0,
  ReadWrite = 1,
  Read = 2,
};

/// A hardware watchpoint: a trap when the target writes (or reads or writes) `length` bytes at
/// `address`. The CPU's debug registers hold them, so only a few can be set at once.
struct Watchpoint {
  std::uint64_t id = 0;
  std::uint64_t address = 0;
  std::uint8_t length = 0;  ///< 1, 2, 4 or 8
  WatchKind kind = WatchKind::Write;
  std::uint64_t hit_count = 0;
  /// The condition as it was written (`<operand> <op> <value>`, see debug/condition.h), or empty
  /// when the watch stops at every access. A hit whose condition is false is not counted.
  std::string condition;
};

struct StopInfo {
  StopReason reason = StopReason::None;
  std::uint64_t thread_id = 0;
  std::uint64_t address = 0;
  std::string description;
  int exit_code = 0;
};

struct LaunchConfig {
  std::string binary_path;
  std::vector<std::string> arguments;
  std::string working_directory;
  std::vector<std::pair<std::string, std::string>> environment;
  bool stop_at_entry = true;
};

struct DebugCapabilities {
  bool can_launch = true;
  bool can_attach = false;
  bool can_step = true;
  bool can_read_memory = true;
  bool can_write_memory = true;
  bool can_software_breakpoints = true;
  bool can_hardware_breakpoints = false;
  bool can_hardware_watchpoints = false;
};

/// Translates target runtime addresses into static binary image addresses
/// and vice versa for ASLR and relocated images (Acceptance A18, A19).
struct AddressTranslator {
  std::uint64_t runtime_base = 0;
  std::uint64_t static_base = 0;
  std::uint64_t size = 0;

  [[nodiscard]] std::uint64_t runtime_to_static(std::uint64_t runtime_va) const noexcept {
    if (size > 0 && runtime_va >= runtime_base && runtime_va < runtime_base + size) {
      return static_base + (runtime_va - runtime_base);
    }
    return runtime_va;
  }

  [[nodiscard]] std::uint64_t static_to_runtime(std::uint64_t static_va) const noexcept {
    if (size > 0 && static_va >= static_base && static_va < static_base + size) {
      return runtime_base + (static_va - static_base);
    }
    return static_va;
  }
};

/// A runtime address mapped back to the static image of the loaded module
/// (executable or shared library) that contains it.
struct ResolvedAddress {
  std::string module_name;
  std::string module_path;
  std::uint64_t module_base = 0;     ///< runtime load address of the module
  std::uint64_t static_address = 0;  ///< the same byte in the module's file image
  std::string function_name;         ///< from the module's own symbols; "" if unknown
};

class ModuleImageCache;

class DebugAdapter {
 public:
  DebugAdapter();
  virtual ~DebugAdapter();
  DebugAdapter(const DebugAdapter&) = delete;
  DebugAdapter& operator=(const DebugAdapter&) = delete;

  [[nodiscard]] virtual DebugCapabilities capabilities() const noexcept = 0;
  [[nodiscard]] virtual Result<bool> launch(const LaunchConfig& config) = 0;
  [[nodiscard]] virtual Result<bool> attach(std::uint32_t pid) = 0;
  [[nodiscard]] virtual Result<bool> detach() = 0;
  [[nodiscard]] virtual Result<bool> terminate() = 0;
  [[nodiscard]] virtual Result<bool> resume() = 0;
  [[nodiscard]] virtual Result<bool> pause() = 0;
  [[nodiscard]] virtual Result<bool> step_into() = 0;
  [[nodiscard]] virtual Result<bool> step_over() = 0;
  [[nodiscard]] virtual Result<bool> step_out() = 0;
  [[nodiscard]] virtual Result<Breakpoint> set_breakpoint(std::uint64_t address) = 0;
  [[nodiscard]] virtual Result<bool> remove_breakpoint(std::uint64_t id_or_address) = 0;
  /// Hardware watchpoints. The default refuses with `Unsupported`: a host or adapter
  /// without them never pretends to set one. Watches change only while the target is stopped.
  [[nodiscard]] virtual Result<Watchpoint> set_watchpoint(std::uint64_t address,
                                                          std::uint8_t length, WatchKind kind);
  [[nodiscard]] virtual Result<bool> remove_watchpoint(std::uint64_t id);
  /// A hardware watchpoint that stops only at accesses where `condition` holds. The condition is
  /// parsed and its register checked when the watch is set; a refused one uses no debug register.
  /// The condition is evaluated after the access, the value the stop reports. The default refuses
  /// with `Unsupported`, like set_watchpoint.
  [[nodiscard]] virtual Result<Watchpoint> set_conditional_watchpoint(std::uint64_t address,
                                                                      std::uint8_t length,
                                                                      WatchKind kind,
                                                                      const std::string& condition);
  /// A software breakpoint that stops only at hits where `condition` holds (G14-T5). The condition
  /// is written as `<operand> <op> <value>` (debug/condition.h) and is parsed when it is set: an
  /// unparseable one, or one naming a register the host does not have, is refused and no breakpoint
  /// is set. Addresses are runtime addresses. The default refuses with `Unsupported`.
  [[nodiscard]] virtual Result<Breakpoint> set_conditional_breakpoint(std::uint64_t address,
                                                                      const std::string& condition);
  [[nodiscard]] virtual Result<std::vector<std::byte>> read_memory(std::uint64_t address,
                                                                   std::size_t size) = 0;
  [[nodiscard]] virtual Result<std::size_t> write_memory(std::uint64_t address,
                                                         std::span<const std::byte> data) = 0;
  [[nodiscard]] virtual Result<std::vector<RegisterValue>> read_registers() = 0;
  [[nodiscard]] virtual Result<bool> write_register(const std::string& name,
                                                    std::uint64_t value) = 0;
  [[nodiscard]] virtual Result<std::vector<StackFrame>> call_stack() = 0;
  [[nodiscard]] virtual Result<std::vector<DebugThread>> threads() = 0;
  [[nodiscard]] virtual Result<std::vector<DebugModule>> modules() = 0;
  /// Non-blocking. While stopped, returns why the target is stopped; while
  /// running, checks for a new stop or exit and returns reason `None` if
  /// there is none yet.
  [[nodiscard]] virtual Result<StopInfo> poll_events() = 0;
  /// Poll until the target stops or exits, or `timeout_ms` elapses (then the
  /// result has reason `None` and the target keeps running).
  [[nodiscard]] virtual Result<StopInfo> wait_for_event(int timeout_ms);
  [[nodiscard]] virtual SessionState state() const noexcept = 0;
  [[nodiscard]] virtual const AddressTranslator& address_translator() const noexcept = 0;

  /// Map a runtime address in any loaded module (including libraries loaded
  /// after launch) to that module's static image, reading the module's file
  /// on first use. `debug.address_not_in_module` when no module contains it;
  /// `debug.module_image_unavailable` when the file cannot be read.
  [[nodiscard]] virtual Result<ResolvedAddress> resolve_address(std::uint64_t runtime_va);
  /// Runtime address of `static_va` inside the loaded module whose file name
  /// or path is `module`.
  [[nodiscard]] virtual Result<std::uint64_t> runtime_address(const std::string& module,
                                                              std::uint64_t static_va);

 private:
  std::unique_ptr<ModuleImageCache> module_images_;
};

/// Create a debug adapter. With `mock` false this is the native debugger for
/// the host (see `capabilities()`: it reports nothing where native debugging
/// is not implemented). With `mock` true it is a deterministic in-process
/// simulation for hermetic tests of callers; it never runs a real target.
[[nodiscard]] std::unique_ptr<DebugAdapter> create_debug_adapter(
    bool mock = false, std::uint64_t simulated_aslr_base = 0);

}  // namespace donkey::debug
