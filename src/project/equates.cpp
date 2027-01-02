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

Result<std::string> format_integer_repr(std::uint64_t value, std::uint8_t width, IntRepr repr) {
  if (width != 1 && width != 2 && width != 4 && width != 8) {
    return make_error<std::string>(Status::InvalidInput, "equates.invalid_width",
                                   "integer representation width must be 1, 2, 4, or 8 bytes");
  }
  const std::uint64_t masked = value & width_mask(width);
  switch (repr) {
    case IntRepr::Hex:
      return hex_value(masked);
    case IntRepr::UnsignedDec:
      return std::to_string(masked);
    case IntRepr::SignedDec:
      switch (width) {
        case 1:
          return std::to_string(static_cast<std::int8_t>(static_cast<std::uint8_t>(masked)));
        case 2:
          return std::to_string(static_cast<std::int16_t>(static_cast<std::uint16_t>(masked)));
        case 4:
          return std::to_string(static_cast<std::int32_t>(static_cast<std::uint32_t>(masked)));
        default:
          return std::to_string(static_cast<std::int64_t>(masked));
      }
    case IntRepr::Binary: {
      if (masked == 0) {
        return std::string("0b0");
      }
      const int top = 63 - std::countl_zero(masked);
      std::string out = "0b";
      out.reserve(static_cast<std::size_t>(top) + 3U);
      for (int bit = top; bit >= 0; --bit) {
        out.push_back(((masked >> static_cast<unsigned>(bit)) & 1U) != 0 ? '1' : '0');
      }
      return out;
    }
    case IntRepr::Char: {
      if (width == 1) {
        const auto ch = static_cast<unsigned char>(masked);
        switch (ch) {
          case '\0':
            return std::string("'\\0'");
          case '\n':
            return std::string("'\\n'");
          case '\r':
            return std::string("'\\r'");
          case '\t':
            return std::string("'\\t'");
          case '\\':
            return std::string("'\\\\'");
          case '\'':
            return std::string("'\\''");
          default:
            if (ch >= 0x20U && ch <= 0x7eU) {
              return std::string{'\'', static_cast<char>(ch), '\''};
            }
            return hex_value(masked);
        }
      }
      if (masked == 0) {
        return std::string("'\\0'");
      }
      std::string out = "'";
      bool started = false;
      for (int byte_idx = static_cast<int>(width) - 1; byte_idx >= 0; --byte_idx) {
        const auto ch =
            static_cast<unsigned char>((masked >> (static_cast<unsigned>(byte_idx) * 8U)) & 0xffU);
        if (!started && ch == 0) {
          continue;
        }
        started = true;
        if (ch == '\\' || ch == '\'') {
          out.push_back('\\');
          out.push_back(static_cast<char>(ch));
        } else if (ch >= 0x20U && ch <= 0x7eU) {
          out.push_back(static_cast<char>(ch));
        } else {
          return hex_value(masked);
        }
      }
      out.push_back('\'');
      return out;
    }
  }
  return hex_value(masked);
}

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

Result<bool> EquateTable::set_repr(std::uint64_t address, std::uint32_t operand_index, IntRepr repr,
                                   std::uint8_t width) {
  if (width != 1 && width != 2 && width != 4 && width != 8) {
    return make_error<bool>(Status::InvalidInput, "equates.invalid_width",
                            "integer representation width must be 1, 2, 4, or 8 bytes");
  }
  const auto key = std::make_pair(address, operand_index);
  if (repr_bindings_.find(key) == repr_bindings_.end() && repr_bindings_.size() >= kMaxBindings) {
    return make_error<bool>(Status::ResourceLimit, "equates.too_many_bindings",
                            "equate table exceeds binding limit");
  }
  repr_bindings_[key] = ReprBinding{repr, width};
  return true;
}

bool EquateTable::unbind(std::uint64_t address, std::uint32_t operand_index) noexcept {
  const auto key = std::make_pair(address, operand_index);
  const bool erased_set = bindings_.erase(key) > 0;
  const bool erased_repr = repr_bindings_.erase(key) > 0;
  return erased_set || erased_repr;
}

bool EquateTable::remove_set(std::string_view set_name) noexcept {
  const auto it = sets_.find(set_name);
  if (it == sets_.end()) {
    return false;
  }
  // Remove bindings before erasing the set so a `set_name` aliasing `it->second.name` stays live.
  for (auto bit = bindings_.begin(); bit != bindings_.end();) {
    if (bit->second == set_name) {
      bit = bindings_.erase(bit);
    } else {
      ++bit;
    }
  }
  sets_.erase(it);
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
  const auto key = std::make_pair(address, operand_index);
  const auto it = bindings_.find(key);
  if (it != bindings_.end()) {
    auto formatted = format_value(it->second, value);
    return formatted ? std::optional<std::string>(std::move(formatted.value())) : std::nullopt;
  }
  const auto rit = repr_bindings_.find(key);
  if (rit != repr_bindings_.end()) {
    auto formatted = format_integer_repr(value, rit->second.width, rit->second.repr);
    return formatted ? std::optional<std::string>(std::move(formatted.value())) : std::nullopt;
  }
  return std::nullopt;
}

}  // namespace donkey
