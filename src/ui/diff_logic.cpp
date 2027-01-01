#include "diff_logic.h"

#include <cctype>
#include <cinttypes>
#include <cstdio>
#include <string>

namespace donkey::ui {
namespace {

std::string lowercase_copy(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

std::string hex_addr(std::uint64_t address) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "0x%" PRIx64, address);
  return buf;
}

bool row_matches_query(const DiffViewRow& row, std::string_view query) {
  if (query.empty()) {
    return true;
  }
  std::string haystack = lowercase_copy(row.status);
  haystack.push_back(' ');
  haystack += lowercase_copy(row.evidence);
  haystack.push_back(' ');
  haystack += lowercase_copy(row.old_name);
  haystack.push_back(' ');
  haystack += lowercase_copy(row.new_name);
  if (row.has_old) {
    haystack.push_back(' ');
    haystack += hex_addr(row.old_address);
  }
  if (row.has_new) {
    haystack.push_back(' ');
    haystack += hex_addr(row.new_address);
  }

  std::size_t start = 0;
  while (start < query.size()) {
    while (start < query.size() && query[start] == ' ') {
      ++start;
    }
    std::size_t end = start;
    while (end < query.size() && query[end] != ' ') {
      ++end;
    }
    if (end > start) {
      const std::string word = lowercase_copy(query.substr(start, end - start));
      if (haystack.find(word) == std::string::npos) {
        return false;
      }
    }
    start = end;
  }
  return true;
}

DiffRowFilter category_of(DiffStatus status) noexcept {
  switch (status) {
    case DiffStatus::Identical:
      return DiffRowFilter::Identical;
    case DiffStatus::Matched:
      return DiffRowFilter::Matched;
    case DiffStatus::Changed:
      return DiffRowFilter::Changed;
  }
  return DiffRowFilter::Matched;
}

}  // namespace

DiffSummaryCounts summarize_diff(const DiffResult& result) noexcept {
  DiffSummaryCounts counts;
  counts.identical = result.count(DiffStatus::Identical);
  counts.matched = result.count(DiffStatus::Matched);
  counts.changed = result.count(DiffStatus::Changed);
  counts.added = result.added.size();
  counts.removed = result.removed.size();
  counts.ambiguous = result.ambiguous.size();
  counts.excluded_stubs = result.excluded_stubs;
  counts.excluded_no_extent = result.excluded_no_extent;
  counts.partial = result.partial;
  return counts;
}

std::vector<DiffViewRow> build_diff_rows(const DiffResult& result) {
  std::vector<DiffViewRow> rows;
  rows.reserve(result.matches.size() + result.added.size() + result.removed.size() +
               result.ambiguous.size());

  for (const DiffPair& pair : result.matches) {
    DiffViewRow row;
    row.category = category_of(pair.status);
    row.status = diff_status_name(pair.status);
    row.evidence = pair.evidence;
    row.has_old = true;
    row.old_address = pair.old_address;
    row.has_new = true;
    row.new_address = pair.new_address;
    row.old_name = pair.old_name;
    row.new_name = pair.new_name;
    row.old_size = pair.old_size;
    row.new_size = pair.new_size;
    row.masked_equal = pair.masked_equal;
    row.extent_estimated = pair.extent_estimated;
    rows.push_back(std::move(row));
  }
  for (const DiffFunctionRef& fn : result.removed) {
    DiffViewRow row;
    row.category = DiffRowFilter::Removed;
    row.status = "removed";
    row.evidence = "old_only";
    row.has_old = true;
    row.old_address = fn.address;
    row.old_name = fn.name;
    row.old_size = fn.size;
    rows.push_back(std::move(row));
  }
  for (const DiffFunctionRef& fn : result.added) {
    DiffViewRow row;
    row.category = DiffRowFilter::Added;
    row.status = "added";
    row.evidence = "new_only";
    row.has_new = true;
    row.new_address = fn.address;
    row.new_name = fn.name;
    row.new_size = fn.size;
    rows.push_back(std::move(row));
  }
  for (const DiffAmbiguous& group : result.ambiguous) {
    DiffViewRow row;
    row.category = DiffRowFilter::Ambiguous;
    row.status = "ambiguous";
    row.evidence = group.stage + " (" + std::to_string(group.old_candidates.size()) + " old / " +
                   std::to_string(group.new_candidates.size()) + " new)";
    if (!group.old_candidates.empty()) {
      row.has_old = true;
      row.old_address = group.old_candidates.front();
    }
    if (!group.new_candidates.empty()) {
      row.has_new = true;
      row.new_address = group.new_candidates.front();
    }
    rows.push_back(std::move(row));
  }
  return rows;
}

std::vector<std::size_t> filter_diff_rows(std::span<const DiffViewRow> rows, DiffRowFilter filter,
                                          std::string_view query) {
  std::vector<std::size_t> indices;
  indices.reserve(rows.size());
  for (std::size_t i = 0; i < rows.size(); ++i) {
    if (filter != DiffRowFilter::All && rows[i].category != filter) {
      continue;
    }
    if (!row_matches_query(rows[i], query)) {
      continue;
    }
    indices.push_back(i);
  }
  return indices;
}

}  // namespace donkey::ui
