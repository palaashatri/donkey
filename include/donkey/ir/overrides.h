#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

enum class CallOverrideKind : std::uint8_t {
  /// Override the call-site prototype text (e.g. `int(const char *, ...)`).
  CallSignature = 0,
  /// Mark a direct or indirect call site as non-returning (user assertion, not proven).
  NoReturn,
  /// Provide an analyst-declared constant target set for an indirect call/jump site.
  IndirectTarget,
};

struct DecompilerOverride {
  std::uint64_t address = 0;
  CallOverrideKind kind = CallOverrideKind::CallSignature;
  /// Prototype string for `CallSignature`, or empty for `NoReturn`.
  std::string signature;
  /// Analyst-specified target addresses for `IndirectTarget` (sorted, unique).
  std::vector<std::uint64_t> targets;
  /// Short provenance note explaining why the override was entered.
  std::string note;
};

/// In-memory store for analyst decompiler overrides keyed by `(address, kind)`.
/// Keeps overrides explicitly separated from proven IR facts so downstream printers and analyses
/// never confuse user hints with verified analysis results.
class DecompilerOverrideStore {
 public:
  [[nodiscard]] Result<void> set(DecompilerOverride entry);
  [[nodiscard]] bool remove(std::uint64_t address, CallOverrideKind kind);
  [[nodiscard]] const DecompilerOverride* find(std::uint64_t address,
                                               CallOverrideKind kind) const noexcept;
  [[nodiscard]] std::vector<DecompilerOverride> all() const;
  [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
  void clear() noexcept { entries_.clear(); }

 private:
  std::map<std::pair<std::uint64_t, CallOverrideKind>, DecompilerOverride> entries_;
};

}  // namespace donkey
