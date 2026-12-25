#include "donkey/debug/trace.h"

#include <limits>

namespace donkey::debug {

TraceLog::TraceLog(TraceLimits limits) : limits_(limits) {}

Result<std::uint64_t> TraceLog::record_step(std::uint64_t pc, std::uint64_t thread_id,
                                            std::vector<TraceRegisterDelta> reg_deltas,
                                            std::vector<TraceMemoryWrite> mem_writes) {
  if (steps_.size() >= limits_.max_steps) {
    return Diagnostic::make(Status::ResourceLimit, "trace.step_limit",
                            "execution trace reached configured max_steps limit");
  }
  if (reg_deltas.size() > limits_.max_reg_deltas_per_step) {
    return Diagnostic::make(Status::ResourceLimit, "trace.reg_delta_limit",
                            "trace step exceeded configured max_reg_deltas_per_step limit");
  }
  if (mem_writes.size() > limits_.max_mem_writes_per_step) {
    return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_limit",
                            "trace step exceeded configured max_mem_writes_per_step limit");
  }
  for (const TraceMemoryWrite& w : mem_writes) {
    if (w.old_bytes.size() != w.new_bytes.size()) {
      return Diagnostic::make(Status::InvalidInput, "trace.mem_write_size_mismatch",
                              "memory write old_bytes and new_bytes lengths must match");
    }
    if (w.new_bytes.size() > limits_.max_mem_write_bytes) {
      return Diagnostic::make(Status::ResourceLimit, "trace.mem_write_bytes_limit",
                              "memory write exceeded configured max_mem_write_bytes limit");
    }
    if (!w.new_bytes.empty() && static_cast<std::uint64_t>(w.new_bytes.size() - 1) >
                                    std::numeric_limits<std::uint64_t>::max() - w.address) {
      return Diagnostic::make(Status::InvalidInput, "trace.mem_write_address_overflow",
                              "memory write address range wraps past UINT64_MAX");
    }
  }

  TraceStep step;
  step.index = static_cast<std::uint64_t>(steps_.size());
  step.pc = pc;
  step.thread_id = thread_id;
  step.reg_deltas = std::move(reg_deltas);
  step.mem_writes = std::move(mem_writes);
  const std::uint64_t id = step.index;
  steps_.push_back(std::move(step));
  cursor_ = steps_.size() - 1;
  return id;
}

const TraceStep* TraceLog::at(std::size_t index) const noexcept {
  if (index >= steps_.size()) {
    return nullptr;
  }
  return &steps_[index];
}

const TraceStep* TraceLog::current() const noexcept {
  return at(cursor_);
}

bool TraceLog::seek(std::size_t index) noexcept {
  if (steps_.empty()) {
    return false;
  }
  cursor_ = index < steps_.size() ? index : steps_.size() - 1;
  return true;
}

bool TraceLog::step_forward() noexcept {
  if (steps_.empty() || cursor_ + 1 >= steps_.size()) {
    return false;
  }
  ++cursor_;
  return true;
}

bool TraceLog::step_backward() noexcept {
  if (steps_.empty() || cursor_ == 0) {
    return false;
  }
  --cursor_;
  return true;
}

std::map<std::string, std::uint64_t> TraceLog::registers_at(std::size_t index) const {
  std::map<std::string, std::uint64_t> regs;
  if (steps_.empty()) {
    return regs;
  }
  const std::size_t last = index < steps_.size() ? index : steps_.size() - 1;
  for (std::size_t i = 0; i <= last; ++i) {
    for (const TraceRegisterDelta& d : steps_[i].reg_deltas) {
      regs[d.name] = d.value;
    }
  }
  return regs;
}

std::map<std::uint64_t, std::uint8_t> TraceLog::memory_at(
    std::size_t index, const std::map<std::uint64_t, std::uint8_t>& initial) const {
  std::map<std::uint64_t, std::uint8_t> mem = initial;
  if (steps_.empty()) {
    return mem;
  }
  const std::size_t last = index < steps_.size() ? index : steps_.size() - 1;
  for (std::size_t i = 0; i <= last; ++i) {
    for (const TraceMemoryWrite& w : steps_[i].mem_writes) {
      for (std::size_t b = 0; b < w.new_bytes.size(); ++b) {
        mem[w.address + b] = w.new_bytes[b];
      }
    }
  }
  return mem;
}

std::optional<std::size_t> TraceLog::find_next_pc(std::uint64_t pc,
                                                  std::size_t from_index) const noexcept {
  for (std::size_t i = from_index; i < steps_.size(); ++i) {
    if (steps_[i].pc == pc) {
      return i;
    }
  }
  return std::nullopt;
}

std::optional<std::size_t> TraceLog::find_prev_pc(std::uint64_t pc,
                                                  std::size_t from_index) const noexcept {
  if (steps_.empty()) {
    return std::nullopt;
  }
  const std::size_t start = from_index < steps_.size() ? from_index : steps_.size() - 1;
  for (std::size_t i = start + 1; i > 0; --i) {
    if (steps_[i - 1].pc == pc) {
      return i - 1;
    }
  }
  return std::nullopt;
}

void TraceLog::clear() noexcept {
  steps_.clear();
  cursor_ = 0;
}

}  // namespace donkey::debug
