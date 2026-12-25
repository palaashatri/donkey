#pragma once

// Pure, ImGui-free row shaping and filtering for the desktop Diff view (#122 / G28).
// Kept in `donkey_session` so unit tests verify every filter and honesty badge
// without pulling in SDL or Dear ImGui.

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/diff.h"

namespace donkey::ui {

enum class DiffRowFilter : int {
  All = 0,
  Identical = 1,
  Matched = 2,
  Changed = 3,
  Added = 4,
  Removed = 5,
  Ambiguous = 6,
};

struct DiffViewRow {
  DiffRowFilter category = DiffRowFilter::Matched;
  std::string status;    ///< "identical", "matched", "changed", "added", "removed", "ambiguous"
  std::string evidence;  ///< stage / evidence name, or candidate counts for ambiguous groups
  std::uint64_t old_address = 0;
  std::uint64_t new_address = 0;
  bool has_old = false;
  bool has_new = false;
  std::string old_name;
  std::string new_name;
  std::uint64_t old_size = 0;
  std::uint64_t new_size = 0;
  bool masked_equal = false;
  bool extent_estimated = false;
};

struct DiffSummaryCounts {
  std::size_t identical = 0;
  std::size_t matched = 0;
  std::size_t changed = 0;
  std::size_t added = 0;
  std::size_t removed = 0;
  std::size_t ambiguous = 0;
  std::size_t excluded_stubs = 0;
  std::size_t excluded_no_extent = 0;
  bool partial = false;
};

[[nodiscard]] DiffSummaryCounts summarize_diff(const DiffResult& result) noexcept;
[[nodiscard]] std::vector<DiffViewRow> build_diff_rows(const DiffResult& result);
[[nodiscard]] std::vector<std::size_t> filter_diff_rows(std::span<const DiffViewRow> rows,
                                                        DiffRowFilter filter,
                                                        std::string_view query);

}  // namespace donkey::ui
