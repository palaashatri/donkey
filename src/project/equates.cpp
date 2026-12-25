#include "donkey/project/equates.h"

#include <algorithm>
#include <bit>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace donkey {
namespace {

std::uint64_t width_mask(std::uint8_t width) {
  switch (width) {
    case 1:
      return 0xffULL;
    case 2:
      return 0xffffULL;
    case 4:
      return 0xffffffffULL;
    default:
      return ~std::uint64_t{0};
  }
}

std::string hex_value(std::uint64_t value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "0x%llx", static_cast<unsigned long long>(value));
  return buf;
}

bool valid_identifier(std::string_view name) {
  if (name.empty() || name.size() > 256) {
    return false;
  }
  if (name.front() >= '0' && name.front() <= '9') {
    return false;
  }
  for (char ch : name) {
    const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '_' || ch == '.' || ch == '$';
    if (!ok) {
      return false;
    }
  }
  return true;
}

}  // namespace

Result<bool> EquateTable::add_set(EquateSet set) {
  if (!valid_identifier(set.name)) {
    return make_error<bool>(Status::InvalidInput, "equates.invalid_name",
                            "equate set name is empty, too long, or contains invalid characters");
  }
  if (set.width != 1 && set.width != 2 && set.width != 4 && set.width != 8) {
    return make_error<bool>(Status::InvalidInput, "equates.invalid_width",
                            "equate set width must be 1, 2, 4, or 8 bytes");
  }
  if (set.members.size() > kMaxMembersPerSet) {
    return make_error<bool>(Status::ResourceLimit, "equates.too_many_members",
                            "equate set exceeds member limit");
  }
  if (sets_.find(set.name) == sets_.end() && sets_.size() >= kMaxSets) {
    return make_error<bool>(Status::ResourceLimit, "equates.too_many_sets",
                            "equate table exceeds set limit");
  }
  const std::uint64_t mask = width_mask(set.width);
  std::map<std::string, std::uint64_t> seen_names;
  for (EquateMember& member : set.members) {
    if (!valid_identifier(member.name)) {
      return make_error<bool>(Status::InvalidInput, "equates.invalid_member_name",
                              "equate member name is invalid");
    }
    member.value &= mask;
    const auto [it, inserted] = seen_names.emplace(member.name, member.value);
    if (!inserted && it->second != member.value) {
      return make_error<bool>(Status::InvalidInput, "equates.conflicting_member",
                              "equate set defines the same member name with different values");
    }
  }
  std::sort(set.members.begin(), set.members.end(),
            [](const EquateMember& a, const EquateMember& b) {
              if (a.value != b.value) {
                return a.value < b.value;
              }
              return a.name < b.name;
            });
  set.members.erase(std::unique(set.members.begin(), set.members.end(),
                                [](const EquateMember& a, const EquateMember& b) {
                                  return a.value == b.value && a.name == b.name;
                                }),
                    set.members.end());
  const std::string key = set.name;
  sets_[key] = std::move(set);
  return true;
}

const EquateSet* EquateTable::find_set(std::string_view name) const {
  const auto it = sets_.find(name);
  return it == sets_.end() ? nullptr : &it->second;
}

Result<bool> EquateTable::bind(std::uint64_t address, std::uint32_t operand_index,
                               std::string_view set_name) {
  if (sets_.find(set_name) == sets_.end()) {
    return make_error<bool>(Status::InvalidInput, "equates.unknown_set",
                            "no equate set exists with that name");
  }
  const auto key = std::make_pair(address, operand_index);
  if (bindings_.find(key) == bindings_.end() && bindings_.size() >= kMaxBindings) {
    return make_error<bool>(Status::ResourceLimit, "equates.too_many_bindings",
                            "equate table exceeds binding limit");
  }
  bindings_[key] = std::string(set_name);
  return true;
}

Result<std::string> EquateTable::format_value(std::string_view set_name,
                                              std::uint64_t value) const {
  const EquateSet* set = find_set(set_name);
  if (set == nullptr) {
    return make_error<std::string>(Status::InvalidInput, "equates.unknown_set",
                                   "no equate set exists with that name");
  }
  const std::uint64_t masked = value & width_mask(set->width);
  for (const EquateMember& member : set->members) {
    if (member.value == masked) {
      return member.name;
    }
  }
  if (!set->is_bitfield || masked == 0) {
    return hex_value(masked);
  }

  // Greedy bitflag decomposition: largest popcount first, then largest value, then name.
  std::vector<const EquateMember*> candidates;
  candidates.reserve(set->members.size());
  for (const EquateMember& member : set->members) {
    if (member.value != 0 && (masked & member.value) == member.value) {
      candidates.push_back(&member);
    }
  }
  std::sort(candidates.begin(), candidates.end(), [](const EquateMember* a, const EquateMember* b) {
    const int pa = std::popcount(a->value);
    const int pb = std::popcount(b->value);
    if (pa != pb) {
      return pa > pb;
    }
    if (a->value != b->value) {
      return a->value > b->value;
    }
    return a->name < b->name;
  });

  std::uint64_t remaining = masked;
  std::vector<std::string> parts;
  for (const EquateMember* cand : candidates) {
    if ((remaining & cand->value) == cand->value) {
      parts.push_back(cand->name);
      remaining &= ~cand->value;
      if (remaining == 0) {
        break;
      }
    }
  }
  if (parts.empty()) {
    return hex_value(masked);
  }
  if (remaining != 0) {
    parts.push_back(hex_value(remaining));
  }
  std::string out = parts[0];
  for (std::size_t i = 1; i < parts.size(); ++i) {
    out += " | ";
    out += parts[i];
  }
  return out;
}

std::optional<std::string> EquateTable::format_operand(std::uint64_t address,
                                                       std::uint32_t operand_index,
                                                       std::uint64_t value) const {
  const auto it = bindings_.find(std::make_pair(address, operand_index));
  if (it == bindings_.end()) {
    return std::nullopt;
  }
  auto formatted = format_value(it->second, value);
  return formatted ? std::optional<std::string>(std::move(formatted.value())) : std::nullopt;
}

}  // namespace donkey
