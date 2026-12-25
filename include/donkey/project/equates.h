#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

/// One named constant inside an equate or bitflag set (#263 slice 1).
struct EquateMember {
  std::string name;
  std::uint64_t value = 0;
};

/// A named group of enum/equate/bitflag constants (e.g. `PROT_*`, `O_*`, `PAGE_*`).
struct EquateSet {
  std::string name;
  bool is_bitfield = false;
  /// Width in bytes (1, 2, 4, or 8). Values are masked to this width during formatting.
  std::uint8_t width = 4;
  std::vector<EquateMember> members;
};

/// A single equate application referencing one immediate operand at an instruction address.
struct EquateBinding {
  std::uint64_t address = 0;
  std::uint32_t operand_index = 0;
  std::string set_name;
};

/// Bounded, deterministic collection of named equate sets and operand bindings.
class EquateTable {
 public:
  static constexpr std::size_t kMaxSets = 4096;
  static constexpr std::size_t kMaxMembersPerSet = 4096;
  static constexpr std::size_t kMaxBindings = 100'000;

  /// Validates and inserts/replaces an equate set by name.
  [[nodiscard]] Result<bool> add_set(EquateSet set);

  /// Finds an equate set by name, or returns `nullptr`.
  [[nodiscard]] const EquateSet* find_set(std::string_view name) const;

  /// Records a binding from `(address, operand_index)` to an existing equate set.
  [[nodiscard]] Result<bool> bind(std::uint64_t address, std::uint32_t operand_index,
                                  std::string_view set_name);

  /// Formats `value` using the named equate set:
  /// - Exact member match returns the member's name (deterministic tie-break: lexicographical).
  /// - When `is_bitfield` is true, greedily decomposes non-zero bits into `A | B | 0x...`
  ///   (largest popcount/value first, deterministic tie-break).
  /// - Otherwise returns formatted hex (`0x...`).
  [[nodiscard]] Result<std::string> format_value(std::string_view set_name,
                                                 std::uint64_t value) const;

  /// Formats the value bound at `(address, operand_index)` if a binding exists.
  [[nodiscard]] std::optional<std::string> format_operand(std::uint64_t address,
                                                          std::uint32_t operand_index,
                                                          std::uint64_t value) const;

  [[nodiscard]] std::size_t set_count() const noexcept { return sets_.size(); }
  [[nodiscard]] std::size_t binding_count() const noexcept { return bindings_.size(); }

 private:
  std::map<std::string, EquateSet, std::less<>> sets_;
  std::map<std::pair<std::uint64_t, std::uint32_t>, std::string> bindings_;
};

}  // namespace donkey
