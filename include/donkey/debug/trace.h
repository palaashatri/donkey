#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/json.h"
#include "donkey/core/result.h"
#include "donkey/debug/debug.h"

namespace donkey::debug {

inline constexpr std::string_view kTraceJsonFormat = "donkey.trace.v1";

struct TraceLimits {
  std::size_t max_steps = 100'000;
  std::size_t max_reg_deltas_per_step = 128;
  std::size_t max_mem_writes_per_step = 64;
  std::size_t max_mem_write_bytes = 4096;
  std::size_t max_tenet_bytes = 16U * 1024U * 1024U;
  std::size_t max_tenet_line_bytes = 65536;
};

struct TraceRegisterDelta {
  std::string name;
  std::uint64_t value = 0;
};

struct TraceMemoryWrite {
  std::uint64_t address = 0;
  std::vector<std::uint8_t> old_bytes;
  std::vector<std::uint8_t> new_bytes;
};

struct TraceStep {
  std::uint64_t index = 0;
  std::uint64_t pc = 0;
  std::uint64_t thread_id = 0;
  std::vector<TraceRegisterDelta> reg_deltas;
  std::vector<TraceMemoryWrite> mem_writes;
};

/// Bounded, deterministic execution trace log supporting forward/backward time-travel scrubbing
/// over recorded register deltas and reversible memory writes.
class TraceLog {
 public:
  explicit TraceLog(TraceLimits limits = {});

  /// Record one executed step. Enforces configured step, delta, and memory-write bounds, and
  /// rejects register delta names that are empty, contain NUL bytes, or are invalid UTF-8.
  [[nodiscard]] Result<std::uint64_t> record_step(std::uint64_t pc, std::uint64_t thread_id,
                                                  std::vector<TraceRegisterDelta> reg_deltas = {},
                                                  std::vector<TraceMemoryWrite> mem_writes = {});

  [[nodiscard]] std::size_t size() const noexcept { return steps_.size(); }
  [[nodiscard]] bool empty() const noexcept { return steps_.empty(); }
  [[nodiscard]] std::size_t cursor() const noexcept { return cursor_; }
  [[nodiscard]] const TraceStep* at(std::size_t index) const noexcept;
  [[nodiscard]] const TraceStep* current() const noexcept;

  /// Move cursor to `index` (clamped to valid step range when non-empty).
  bool seek(std::size_t index) noexcept;
  bool step_forward() noexcept;
  bool step_backward() noexcept;

  /// Reconstruct register values at `index` by replaying register deltas from step 0..index.
  /// Deltas are replayed in global step order without thread filtering: callers recording
  /// multiple threads in one log should either use one log per thread or qualify register names.
  [[nodiscard]] std::map<std::string, std::uint64_t> registers_at(std::size_t index) const;

  /// Reconstruct memory byte values written anywhere in steps 0..index (forward) over an
  /// optional initial sparse byte map.
  [[nodiscard]] std::map<std::uint64_t, std::uint8_t> memory_at(
      std::size_t index, const std::map<std::uint64_t, std::uint8_t>& initial = {}) const;

  /// Find the first step index >= `from_index` executing `pc`.
  [[nodiscard]] std::optional<std::size_t> find_next_pc(std::uint64_t pc,
                                                        std::size_t from_index = 0) const noexcept;

  /// Find the last step index <= `from_index` executing `pc` (reverse search / reverse-continue).
  [[nodiscard]] std::optional<std::size_t> find_prev_pc(std::uint64_t pc,
                                                        std::size_t from_index) const noexcept;

  /// Find the first step index >= `from_index` whose memory writes cover `address`.
  [[nodiscard]] std::optional<std::size_t> find_next_memory_write(
      std::uint64_t address, std::size_t from_index = 0) const noexcept;

  /// Find the last step index <= `from_index` whose memory writes cover `address`.
  [[nodiscard]] std::optional<std::size_t> find_prev_memory_write(
      std::uint64_t address, std::size_t from_index) const noexcept;

  /// Find the first step index >= `from_index` containing a register delta for `reg_name`.
  [[nodiscard]] std::optional<std::size_t> find_next_register_write(
      std::string_view reg_name, std::size_t from_index = 0) const noexcept;

  /// Find the last step index <= `from_index` containing a register delta for `reg_name`.
  [[nodiscard]] std::optional<std::size_t> find_prev_register_write(
      std::string_view reg_name, std::size_t from_index) const noexcept;

  void clear() noexcept;

 private:
  TraceLimits limits_;
  std::vector<TraceStep> steps_;
  std::size_t cursor_ = 0;
};

enum class TraceDivergenceKind : std::uint8_t {
  None = 0,
  PcMismatch = 1,
  ThreadMismatch = 2,
  RegisterMismatch = 3,
  MemoryWriteMismatch = 4,
  LengthMismatch = 5,
};

struct TraceDiff {
  bool identical = true;
  std::size_t common_prefix_steps = 0;
  std::optional<std::size_t> first_divergence_step;
  TraceDivergenceKind divergence_kind = TraceDivergenceKind::None;
  std::optional<std::uint64_t> pc_a;
  std::optional<std::uint64_t> pc_b;
  std::vector<std::uint64_t> pcs_only_in_a;
  std::vector<std::uint64_t> pcs_only_in_b;
  std::vector<std::uint64_t> pcs_in_both;
};

/// Compare two execution traces step-by-step and compute their PC set difference.
[[nodiscard]] TraceDiff diff_traces(const TraceLog& a, const TraceLog& b);

/// Serialize a `TraceLog` into deterministic `donkey.trace.v1` JSON.
[[nodiscard]] std::string serialize_trace_json(const TraceLog& log);

/// Parse a `donkey.trace.v1` JSON document into a `TraceLog`, enforcing `limits` and
/// `json_limits`. A non-empty parsed trace resets `cursor()` to `0` for replay from the start.
[[nodiscard]] Result<TraceLog> parse_trace_json(std::string_view json, TraceLimits limits = {},
                                                const JsonLimits& json_limits = {});

/// Parse a bounded Tenet-compatible comma-separated text trace (`reg=hex`, `mr=addr:hex`,
/// `mw=addr:hex`; blank lines and `#` comments ignored) into a `TraceLog`.
/// `mr=` entries are validated (hex syntax, byte limits, and address wrap) and skipped because
/// `TraceStep` stores state mutations only. Because Tenet `mw=` records only new bytes,
/// `old_bytes` is populated from tracked shadow memory (`initial_memory`, prior writes, or `0x00`
/// if previously unseen). A step without `rip`/`eip`/`pc` inherits the previous step's PC; the
/// first step must supply one. On success, a non-empty parsed trace resets `cursor()` to `0`.
[[nodiscard]] Result<TraceLog> parse_tenet_trace(
    std::string_view text, TraceLimits limits = {},
    const std::map<std::uint64_t, std::uint8_t>& initial_memory = {});

/// Read-only `DebugAdapter` backed by a recorded `TraceLog`, supporting forward/backward
/// stepping, jump-to-step, forward/reverse continue to breakpoints, and state reconstruction at
/// the current cursor. Writes, launch, attach, and `step_out` refuse with `Status::Unsupported`.
class TraceReplayAdapter final : public DebugAdapter {
 public:
  explicit TraceReplayAdapter(TraceLog log,
                              std::map<std::uint64_t, std::uint8_t> initial_memory = {},
                              AddressTranslator translator = {});

  [[nodiscard]] DebugCapabilities capabilities() const noexcept override;
  [[nodiscard]] Result<bool> launch(const LaunchConfig& config) override;
  [[nodiscard]] Result<bool> attach(std::uint32_t pid) override;
  [[nodiscard]] Result<bool> detach() override;
  [[nodiscard]] Result<bool> terminate() override;
  [[nodiscard]] Result<bool> resume() override;
  [[nodiscard]] Result<bool> pause() override;
  [[nodiscard]] Result<bool> step_into() override;
  [[nodiscard]] Result<bool> step_over() override;
  [[nodiscard]] Result<bool> step_out() override;
  [[nodiscard]] Result<Breakpoint> set_breakpoint(std::uint64_t address) override;
  [[nodiscard]] Result<bool> remove_breakpoint(std::uint64_t id_or_address) override;
  [[nodiscard]] Result<std::vector<std::byte>> read_memory(std::uint64_t address,
                                                           std::size_t size) override;
  [[nodiscard]] Result<std::size_t> write_memory(std::uint64_t address,
                                                 std::span<const std::byte> data) override;
  [[nodiscard]] Result<std::vector<RegisterValue>> read_registers() override;
  [[nodiscard]] Result<bool> write_register(const std::string& name, std::uint64_t value) override;
  [[nodiscard]] Result<std::vector<StackFrame>> call_stack() override;
  [[nodiscard]] Result<std::vector<DebugThread>> threads() override;
  [[nodiscard]] Result<std::vector<DebugModule>> modules() override;
  [[nodiscard]] Result<StopInfo> poll_events() override;
  [[nodiscard]] SessionState state() const noexcept override;
  [[nodiscard]] const AddressTranslator& address_translator() const noexcept override;

  /// Step one recorded instruction backward. Refuses at step 0 with `trace.start_of_trace`.
  [[nodiscard]] Result<bool> step_backward();
  /// Continue backward to the latest enabled breakpoint strictly before `cursor()`. Returns true
  /// if a breakpoint was hit, or false when stopping at step 0 without hitting a breakpoint.
  [[nodiscard]] Result<bool> reverse_continue();
  /// Jump directly to `index` (clamped to `[0, trace().size() - 1]`).
  [[nodiscard]] Result<bool> jump_to(std::size_t index);

  [[nodiscard]] const TraceLog& trace() const noexcept { return log_; }
  [[nodiscard]] std::size_t cursor() const noexcept { return log_.cursor(); }

 private:
  void update_stop(StopReason reason, std::string description);

  TraceLog log_;
  std::map<std::uint64_t, std::uint8_t> initial_memory_;
  AddressTranslator translator_;
  std::vector<Breakpoint> breakpoints_;
  std::uint64_t next_bp_id_ = 1;
  SessionState state_ = SessionState::Exited;
  StopInfo last_stop_;
};

}  // namespace donkey::debug
