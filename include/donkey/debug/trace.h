#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey::debug {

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

  /// Record one executed step. Enforces configured step, delta, and memory-write bounds.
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

  void clear() noexcept;

 private:
  TraceLimits limits_;
  std::vector<TraceStep> steps_;
  std::size_t cursor_ = 0;
};

}  // namespace donkey::debug
