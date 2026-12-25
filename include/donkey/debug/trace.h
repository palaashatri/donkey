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

namespace donkey::debug {

inline constexpr std::string_view kTraceJsonFormat = "donkey.trace.v1";

struct TraceLimits {
  std::size_t max_steps = 100'000;
  std::size_t max_reg_deltas_per_step = 128;
  std::size_t max_mem_writes_per_step = 64;
  std::size_t max_mem_write_bytes = 4096;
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

}  // namespace donkey::debug
