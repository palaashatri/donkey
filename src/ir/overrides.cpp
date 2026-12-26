#include "donkey/ir/overrides.h"

#include <algorithm>

namespace donkey {

Result<void> DecompilerOverrideStore::set(DecompilerOverride entry) {
  if (entry.address == 0) {
    return Diagnostic::make(Status::InvalidInput, "override.invalid_address",
                            "override address must be non-zero");
  }
  switch (entry.kind) {
    case CallOverrideKind::CallSignature:
      if (entry.signature.empty()) {
        return Diagnostic::make(Status::InvalidInput, "override.empty_signature",
                                "call signature override requires a non-empty prototype");
      }
      entry.targets.clear();
      break;
    case CallOverrideKind::NoReturn:
      entry.signature.clear();
      entry.targets.clear();
      break;
    case CallOverrideKind::IndirectTarget:
      if (entry.targets.empty()) {
        return Diagnostic::make(Status::InvalidInput, "override.empty_targets",
                                "indirect target override requires at least one target address");
      }
      std::sort(entry.targets.begin(), entry.targets.end());
      entry.targets.erase(std::unique(entry.targets.begin(), entry.targets.end()),
                          entry.targets.end());
      entry.signature.clear();
      break;
  }

  entries_[{entry.address, entry.kind}] = std::move(entry);
  return Result<void>();
}

bool DecompilerOverrideStore::remove(std::uint64_t address, CallOverrideKind kind) {
  return entries_.erase({address, kind}) != 0;
}

const DecompilerOverride* DecompilerOverrideStore::find(std::uint64_t address,
                                                        CallOverrideKind kind) const noexcept {
  const auto it = entries_.find({address, kind});
  return it == entries_.end() ? nullptr : &it->second;
}

std::vector<DecompilerOverride> DecompilerOverrideStore::all() const {
  std::vector<DecompilerOverride> out;
  out.reserve(entries_.size());
  for (const auto& [key, value] : entries_) {
    (void)key;
    out.push_back(value);
  }
  return out;
}

}  // namespace donkey
