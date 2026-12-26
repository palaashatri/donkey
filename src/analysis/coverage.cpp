#include "donkey/analysis/coverage.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <limits>
#include <unordered_map>
#include <unordered_set>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

/// Answers "does one segment contain [start, end)?" without scanning every segment per block.
class SegmentSpans {
 public:
  void add(const DrcovModule& segment) { spans_.emplace_back(segment.base, segment.end); }

  /// Call after the last add: each entry gets the highest end at or below its base.
  void index() {
    std::sort(spans_.begin(), spans_.end());
    for (std::size_t i = 1; i < spans_.size(); ++i) {
      spans_[i].second = std::max(spans_[i].second, spans_[i - 1].second);
    }
  }

  [[nodiscard]] bool contains(std::uint64_t start, std::uint64_t end) const {
    const auto it =
        std::upper_bound(spans_.begin(), spans_.end(), start,
                         [](std::uint64_t value, const auto& span) { return value < span.first; });
    return it != spans_.begin() && std::prev(it)->second >= end;
  }

 private:
  std::vector<std::pair<std::uint64_t, std::uint64_t>> spans_;
};

std::string_view trim_sv(std::string_view sv) {
  while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) {
    sv.remove_prefix(1);
  }
  while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) {
    sv.remove_suffix(1);
  }
  return sv;
}

std::string_view basename_sv(std::string_view path) {
  const std::size_t slash = path.find_last_of("/\\");
  return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

std::string to_lower_ascii(std::string_view sv) {
  std::string out;
  out.reserve(sv.size());
  for (const char ch : sv) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
  }
  return out;
}

bool read_line(std::string_view input, std::size_t& pos, std::string_view& line) {
  if (pos >= input.size()) {
    return false;
  }
  const std::size_t nl = input.find('\n', pos);
  if (nl == std::string_view::npos) {
    line = input.substr(pos);
    pos = input.size();
  } else {
    line = input.substr(pos, nl - pos);
    pos = nl + 1;
  }
  if (!line.empty() && line.back() == '\r') {
    line.remove_suffix(1);
  }
  return true;
}

bool parse_u64_base(std::string_view raw, int base, std::uint64_t& out) {
  raw = trim_sv(raw);
  if (base == 16 && raw.size() >= 2 && raw[0] == '0' && (raw[1] == 'x' || raw[1] == 'X')) {
    raw.remove_prefix(2);
  }
  if (raw.empty() || raw.front() == '+' || raw.front() == '-') {
    return false;
  }
  const char* begin = raw.data();
  const char* end = begin + raw.size();
  const auto res = std::from_chars(begin, end, out, base);
  return res.ec == std::errc{} && res.ptr == end;
}

bool parse_u32_base(std::string_view raw, int base, std::uint32_t& out) {
  std::uint64_t v = 0;
  if (!parse_u64_base(raw, base, v) || v > std::numeric_limits<std::uint32_t>::max()) {
    return false;
  }
  out = static_cast<std::uint32_t>(v);
  return true;
}

/// Splits at most `max_fields` comma-separated tokens from `line` into `fields`, leaving the
/// unsplit suffix (e.g. a path that may contain commas) in `remainder`.
bool split_prefix_fields(std::string_view line, std::size_t max_fields,
                         std::vector<std::string_view>& fields, std::string_view& remainder) {
  fields.clear();
  fields.reserve(max_fields);
  std::size_t start = 0;
  for (std::size_t i = 0; i < max_fields; ++i) {
    const std::size_t comma = line.find(',', start);
    if (comma == std::string_view::npos) {
      remainder = {};
      return false;
    }
    fields.push_back(trim_sv(line.substr(start, comma - start)));
    start = comma + 1;
  }
  remainder = trim_sv(line.substr(start));
  return true;
}

/// Bounded CSV split for short header lines (stops once `max_parts` tokens are collected).
std::vector<std::string_view> split_csv_bounded(std::string_view line, std::size_t max_parts) {
  std::vector<std::string_view> parts;
  parts.reserve(std::min<std::size_t>(max_parts, 16));
  std::size_t start = 0;
  while (start <= line.size() && parts.size() < max_parts) {
    const std::size_t comma = line.find(',', start);
    if (comma == std::string_view::npos) {
      parts.push_back(trim_sv(line.substr(start)));
      break;
    }
    parts.push_back(trim_sv(line.substr(start, comma - start)));
    start = comma + 1;
  }
  return parts;
}

std::uint32_t read_le32(const char* p) {
  return static_cast<std::uint32_t>(static_cast<unsigned char>(p[0])) |
         (static_cast<std::uint32_t>(static_cast<unsigned char>(p[1])) << 8U) |
         (static_cast<std::uint32_t>(static_cast<unsigned char>(p[2])) << 16U) |
         (static_cast<std::uint32_t>(static_cast<unsigned char>(p[3])) << 24U);
}

std::uint16_t read_le16(const char* p) {
  return static_cast<std::uint16_t>(
      static_cast<unsigned int>(static_cast<unsigned char>(p[0])) |
      (static_cast<unsigned int>(static_cast<unsigned char>(p[1])) << 8U));
}

bool starts_with(std::string_view sv, std::string_view prefix) {
  return sv.size() >= prefix.size() && sv.substr(0, prefix.size()) == prefix;
}

}  // namespace

std::string DrcovModule::file_name() const {
  return std::string(basename_sv(path));
}

Result<DrcovTrace> parse_drcov(std::string_view bytes, const DrcovLimits& limits) {
  if (bytes.size() > limits.max_bytes) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.limit",
                                  "drcov input exceeds max_bytes limit");
  }
  std::size_t pos = 0;
  std::string_view line;
  if (!read_line(bytes, pos, line) || !starts_with(line, "DRCOV VERSION: ")) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                  "missing DRCOV VERSION header");
  }
  DrcovTrace trace;
  if (!parse_u32_base(line.substr(15), 10, trace.version)) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed", "invalid DRCOV VERSION");
  }
  if (trace.version != 2) {
    return make_error<DrcovTrace>(Status::Unsupported, "drcov.unsupported_version",
                                  "only DRCOV VERSION 2 is supported");
  }
  if (!read_line(bytes, pos, line) || !starts_with(line, "DRCOV FLAVOR: ")) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                  "missing DRCOV FLAVOR header");
  }
  trace.flavor = std::string(trim_sv(line.substr(14)));
  if (trace.flavor.empty()) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed", "empty DRCOV FLAVOR");
  }

  if (!read_line(bytes, pos, line) || !starts_with(line, "Module Table: ")) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                  "missing Module Table header");
  }
  std::string_view mod_header = trim_sv(line.substr(14));
  std::uint32_t mod_table_version = 2;
  std::uint32_t mod_count = 0;
  std::vector<std::string_view> header_columns;
  if (starts_with(mod_header, "version ")) {
    const auto parts = split_csv_bounded(mod_header, 4);
    if (parts.size() < 2 || !parse_u32_base(parts[0].substr(8), 10, mod_table_version) ||
        !starts_with(parts[1], "count ") || !parse_u32_base(parts[1].substr(6), 10, mod_count)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid versioned Module Table header");
    }
    if (mod_table_version < 2 || mod_table_version > 5) {
      return make_error<DrcovTrace>(Status::Unsupported, "drcov.unsupported_version",
                                    "only Module Table versions 2-5 are supported");
    }
    // Consume optional "Columns: ..." line.
    const std::size_t saved = pos;
    if (read_line(bytes, pos, line)) {
      if (starts_with(line, "Columns:")) {
        header_columns = split_csv_bounded(line.substr(8), 16);
      } else {
        pos = saved;
      }
    }
    if (mod_table_version == 5 && header_columns.empty()) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "Module Table version 5 requires a Columns header");
    }
  } else {
    if (!parse_u32_base(mod_header, 10, mod_count)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid Module Table count");
    }
  }
  if (mod_count > limits.max_modules) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.limit",
                                  "Module Table count exceeds max_modules limit");
  }

  // Determine fixed numeric column indices from version (and Columns: header when present).
  std::size_t path_col = (mod_table_version == 2) ? 6 : (mod_table_version == 3 ? 7 : 8);
  bool has_containing_id = (mod_table_version >= 3);
  bool has_offset = (mod_table_version == 4);
  bool has_checksum = true;
  bool has_timestamp = true;
  std::size_t id_col = 0;
  std::size_t containing_id_col = 1;
  std::size_t base_col = has_containing_id ? 2 : 1;
  std::size_t end_col = base_col + 1;
  std::size_t entry_col = base_col + 2;
  std::size_t offset_col = 5;
  std::size_t checksum_col = (mod_table_version == 4) ? 6 : (base_col + 3);
  std::size_t timestamp_col = checksum_col + 1;
  if (!header_columns.empty()) {
    has_containing_id = false;
    has_offset = false;
    has_checksum = false;
    has_timestamp = false;
    bool found_id = false;
    bool found_base = false;
    bool found_end = false;
    bool found_entry = false;
    bool found_path = false;
    for (std::size_t ci = 0; ci < header_columns.size(); ++ci) {
      const std::string col = to_lower_ascii(header_columns[ci]);
      if (col == "id") {
        id_col = ci;
        found_id = true;
      } else if (col == "containing_id") {
        containing_id_col = ci;
        has_containing_id = true;
      } else if (col == "base" || col == "start") {
        base_col = ci;
        found_base = true;
      } else if (col == "end") {
        end_col = ci;
        found_end = true;
      } else if (col == "entry") {
        entry_col = ci;
        found_entry = true;
      } else if (col == "offset") {
        offset_col = ci;
        has_offset = true;
      } else if (col == "checksum") {
        has_checksum = true;
        checksum_col = ci;
      } else if (col == "timestamp") {
        has_timestamp = true;
        timestamp_col = ci;
      } else if (col == "path") {
        path_col = ci;
        found_path = true;
      }
    }
    const bool indices_ok =
        found_id && found_base && found_end && found_entry && found_path && path_col > 0 &&
        id_col < path_col && base_col < path_col && end_col < path_col && entry_col < path_col &&
        (!has_containing_id || containing_id_col < path_col) &&
        (!has_offset || offset_col < path_col) && (!has_checksum || checksum_col < path_col) &&
        (!has_timestamp || timestamp_col < path_col);
    if (!indices_ok) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "Module Table Columns header is missing or misordered");
    }
  }

  std::unordered_map<std::uint32_t, std::size_t> module_index_by_id;
  trace.modules.reserve(mod_count);
  std::vector<std::string_view> fields;
  for (std::uint32_t i = 0; i < mod_count; ++i) {
    if (!read_line(bytes, pos, line)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.truncated",
                                    "truncated Module Table");
    }
    // Parse only the fixed numeric prefix as fields; keep the entire remaining suffix as `path`
    // (preserves commas in paths and bounds allocation strictly by `path_col`).
    std::string_view path_suffix;
    std::size_t prefix_count = path_col;
    bool ok_split = split_prefix_fields(line, prefix_count, fields, path_suffix);
    bool row_has_checksum = has_checksum;
    bool row_has_timestamp = has_timestamp;
    const bool can_try_unix_unheadered =
        header_columns.empty() && mod_table_version >= 2 && mod_table_version <= 4;
    const std::size_t unix_prefix_count = path_col >= 2 ? (path_col - 2) : 0;
    // Support Unix v2/v3/v4 rows (omitting checksum and timestamp) when no Columns: forced more.
    if (!ok_split && can_try_unix_unheadered) {
      prefix_count = unix_prefix_count;
      ok_split = split_prefix_fields(line, prefix_count, fields, path_suffix);
      row_has_checksum = false;
      row_has_timestamp = false;
    }
    if (!ok_split || path_suffix.empty() || id_col >= fields.size() || base_col >= fields.size() ||
        end_col >= fields.size() || entry_col >= fields.size()) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "malformed Module Table row");
    }
    if (can_try_unix_unheadered && prefix_count == path_col) {
      std::uint32_t probe_csum = 0;
      std::uint32_t probe_ts = 0;
      if (!parse_u32_base(fields[checksum_col], 16, probe_csum) ||
          !parse_u32_base(fields[timestamp_col], 16, probe_ts)) {
        // Unheadered row whose path contains commas (Unix layout without checksum/timestamp).
        if (!split_prefix_fields(line, unix_prefix_count, fields, path_suffix) ||
            path_suffix.empty()) {
          return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                        "malformed Module Table row");
        }
        row_has_checksum = false;
        row_has_timestamp = false;
      }
    }
    DrcovModule mod;
    if (!parse_u32_base(fields[id_col], 10, mod.id)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed", "invalid module id");
    }
    if (!module_index_by_id.emplace(mod.id, trace.modules.size()).second) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed", "duplicate module id");
    }
    if (has_containing_id) {
      std::uint32_t cid = 0;
      if (containing_id_col >= fields.size() ||
          !parse_u32_base(fields[containing_id_col], 10, cid)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "invalid module containing_id");
      }
      mod.containing_id = cid;
    }
    if (!parse_u64_base(fields[base_col], 16, mod.base) ||
        !parse_u64_base(fields[end_col], 16, mod.end) || mod.end < mod.base) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid module base/end range");
    }
    if (!parse_u64_base(fields[entry_col], 16, mod.entry)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid module entry address");
    }
    if (has_offset) {
      std::uint64_t seg_offset = 0;
      if (offset_col >= fields.size() || !parse_u64_base(fields[offset_col], 16, seg_offset)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "invalid module offset");
      }
      mod.segment_offset = seg_offset;
    }
    if (row_has_checksum) {
      if (checksum_col >= fields.size() ||
          !parse_u32_base(fields[checksum_col], 16, mod.checksum)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "invalid module checksum");
      }
    }
    if (row_has_timestamp) {
      if (timestamp_col >= fields.size() ||
          !parse_u32_base(fields[timestamp_col], 16, mod.timestamp)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "invalid module timestamp");
      }
    }
    mod.path = std::string(path_suffix);
    trace.modules.push_back(std::move(mod));
  }

  if (!read_line(bytes, pos, line) || !starts_with(line, "BB Table: ")) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                  "missing BB Table header");
  }
  std::string_view bb_rest = trim_sv(line.substr(10));
  const std::size_t space = bb_rest.find(' ');
  if (space == std::string_view::npos) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                  "malformed BB Table header");
  }
  std::uint32_t bb_count = 0;
  if (!parse_u32_base(bb_rest.substr(0, space), 10, bb_count)) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                  "invalid BB Table count");
  }
  if (bb_count > limits.max_blocks) {
    return make_error<DrcovTrace>(Status::InvalidInput, "drcov.limit",
                                  "BB Table count exceeds max_blocks limit");
  }

  // Peek whether the BB table is text (`module id, start, size:` and/or `module[  0]: ...`)
  // or binary (8 bytes per entry).
  std::size_t peek_pos = pos;
  std::string_view peek_line;
  bool looks_text = false;
  if (read_line(bytes, peek_pos, peek_line)) {
    const std::string_view trimmed_peek = trim_sv(peek_line);
    if (starts_with(trimmed_peek, "module id, start, size:")) {
      looks_text = true;
      pos = peek_pos;  // consume DynamoRIO's native text BB-table column header
    } else if (bb_count > 0 && starts_with(trimmed_peek, "module[")) {
      looks_text = true;
    }
  }
  trace.text_table = looks_text;
  const std::size_t remaining_bytes = bytes.size() - pos;
  const std::size_t min_entry_bytes = looks_text ? 14U : 8U;
  trace.blocks.reserve(std::min<std::size_t>(bb_count, remaining_bytes / min_entry_bytes));

  std::unordered_map<std::uint32_t, SegmentSpans> segments_by_container;
  for (const DrcovModule& mod : trace.modules) {
    const std::uint32_t container_id = mod.containing_id.value_or(mod.id);
    segments_by_container[container_id].add(mod);
  }
  for (auto& [container_id, spans] : segments_by_container) {
    spans.index();
  }

  auto validate_block_span = [&](const DrcovBlock& block) -> bool {
    const auto it = module_index_by_id.find(block.module_id);
    if (it == module_index_by_id.end()) {
      return false;
    }
    const DrcovModule* entry = &trace.modules[it->second];
    const std::uint32_t container_id = entry->containing_id.value_or(entry->id);
    const DrcovModule* base_mod = entry;
    // For v3/v4/v5 segments, block offsets are relative to the containing module when present.
    if (entry->containing_id.has_value()) {
      const auto cit = module_index_by_id.find(container_id);
      if (cit != module_index_by_id.end()) {
        base_mod = &trace.modules[cit->second];
      }
    }
    std::uint64_t rt_start = 0;
    std::uint64_t rt_end = 0;
    if (checked::add_overflow(base_mod->base, static_cast<std::uint64_t>(block.start_offset),
                              rt_start) ||
        checked::add_overflow(rt_start, static_cast<std::uint64_t>(block.size), rt_end)) {
      return false;
    }
    if (!entry->containing_id.has_value()) {
      return rt_start >= entry->base && rt_end <= entry->end;
    }
    const auto seg_it = segments_by_container.find(container_id);
    if (seg_it == segments_by_container.end()) {
      return false;
    }
    return seg_it->second.contains(rt_start, rt_end);
  };

  if (looks_text) {
    for (std::uint32_t i = 0; i < bb_count; ++i) {
      if (!read_line(bytes, pos, line)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.truncated",
                                      "truncated text BB Table");
      }
      if (!starts_with(line, "module[")) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "malformed text BB entry");
      }
      const std::size_t close_br = line.find("]:", 7);
      if (close_br == std::string_view::npos) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "malformed text BB module id");
      }
      std::uint32_t mod_id = 0;
      if (!parse_u32_base(line.substr(7, close_br - 7), 10, mod_id) ||
          mod_id > std::numeric_limits<std::uint16_t>::max() ||
          module_index_by_id.find(mod_id) == module_index_by_id.end()) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "unknown module id in text BB entry");
      }
      const std::size_t comma = line.find(',', close_br + 2);
      if (comma == std::string_view::npos) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "missing size in text BB entry");
      }
      DrcovBlock block;
      block.module_id = static_cast<std::uint16_t>(mod_id);
      if (!parse_u32_base(line.substr(close_br + 2, comma - (close_br + 2)), 16,
                          block.start_offset)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "invalid offset in text BB entry");
      }
      std::uint32_t size32 = 0;
      if (!parse_u32_base(line.substr(comma + 1), 10, size32) ||
          size32 > std::numeric_limits<std::uint16_t>::max()) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "invalid size in text BB entry");
      }
      block.size = static_cast<std::uint16_t>(size32);
      if (!validate_block_span(block)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "text BB entry range overflows or exceeds module span");
      }
      trace.blocks.push_back(block);
    }
  } else {
    const std::size_t remaining = bytes.size() - pos;
    const std::size_t needed = static_cast<std::size_t>(bb_count) * 8U;
    if (remaining < needed) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.truncated",
                                    "truncated binary BB Table");
    }
    const char* p = bytes.data() + pos;
    for (std::uint32_t i = 0; i < bb_count; ++i, p += 8) {
      DrcovBlock block;
      block.start_offset = read_le32(p);
      block.size = read_le16(p + 4);
      block.module_id = read_le16(p + 6);
      if (module_index_by_id.find(block.module_id) == module_index_by_id.end()) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "unknown module id in binary BB entry");
      }
      if (!validate_block_span(block)) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "binary BB entry range overflows or exceeds module span");
      }
      trace.blocks.push_back(block);
    }
  }

  return trace;
}

ImageCoverage map_drcov_to_analysis(const DrcovTrace& trace, const BinaryImage& image,
                                    const AnalysisResult& analysis,
                                    const CoverageMatchOptions& options) {
  ImageCoverage result;
  result.rebased_to = image.image_base;
  const std::string target_name = to_lower_ascii(
      options.image_name.empty() ? basename_sv(image.path) : basename_sv(options.image_name));
  const bool want_checksum = options.image_checksum.has_value() && *options.image_checksum != 0;

  std::optional<std::size_t> matched_idx;
  for (std::size_t i = 0; i < trace.modules.size(); ++i) {
    const std::string mod_name = to_lower_ascii(trace.modules[i].file_name());
    if (target_name.empty() || mod_name != target_name) {
      continue;
    }
    if (want_checksum && trace.modules[i].checksum == *options.image_checksum) {
      matched_idx = i;
      result.matched_by = "name_and_checksum";
      break;
    }
    if (!want_checksum && !matched_idx.has_value()) {
      matched_idx = i;
      result.matched_by = "name";
    }
  }
  if (!matched_idx.has_value()) {
    result.matched = false;
    result.matched_by = "none";
    result.unmatched_modules = trace.modules;
    return result;
  }

  result.matched = true;
  result.matched_module = trace.modules[*matched_idx];
  const std::uint32_t matched_id = result.matched_module->id;
  const std::uint32_t matched_containing_id =
      result.matched_module->containing_id.value_or(matched_id);
  std::unordered_set<std::uint32_t> matched_ids;
  matched_ids.insert(matched_id);
  std::unordered_map<std::uint32_t, const DrcovModule*> module_by_id;
  module_by_id.reserve(trace.modules.size());
  SegmentSpans matched_segments;
  for (std::size_t i = 0; i < trace.modules.size(); ++i) {
    module_by_id.emplace(trace.modules[i].id, &trace.modules[i]);
    const bool same_container = trace.modules[i].id == matched_containing_id ||
                                (trace.modules[i].containing_id.has_value() &&
                                 *trace.modules[i].containing_id == matched_containing_id);
    if (same_container) {
      matched_ids.insert(trace.modules[i].id);
      matched_segments.add(trace.modules[i]);
    } else if (i != *matched_idx) {
      result.unmatched_modules.push_back(trace.modules[i]);
    }
  }
  const auto container_it = module_by_id.find(matched_containing_id);
  result.rebased_from =
      container_it != module_by_id.end() ? container_it->second->base : result.matched_module->base;

  // Collect rebased [start, end) ranges for the matched module (and any v3/v4/v5 sibling segments).
  std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
  matched_segments.index();
  for (const DrcovBlock& block : trace.blocks) {
    if (matched_ids.count(block.module_id) == 0 || block.size == 0) {
      continue;
    }
    if (module_by_id.find(block.module_id) == module_by_id.end()) {
      continue;
    }
    std::uint64_t rt_start = 0;
    std::uint64_t rt_end = 0;
    if (checked::add_overflow(result.rebased_from, static_cast<std::uint64_t>(block.start_offset),
                              rt_start) ||
        checked::add_overflow(rt_start, static_cast<std::uint64_t>(block.size), rt_end)) {
      continue;
    }
    if (!matched_segments.contains(rt_start, rt_end)) {
      continue;
    }
    std::uint64_t start = 0;
    std::uint64_t end = 0;
    if (checked::add_overflow(image.image_base, static_cast<std::uint64_t>(block.start_offset),
                              start) ||
        checked::add_overflow(start, static_cast<std::uint64_t>(block.size), end)) {
      continue;
    }
    ranges.emplace_back(start, end);
  }
  std::sort(ranges.begin(), ranges.end());
  // Merge overlapping/duplicate intervals so std::lower_bound's end-based predicate is partitioned.
  std::vector<std::pair<std::uint64_t, std::uint64_t>> merged;
  for (const auto& r : ranges) {
    if (merged.empty() || r.first > merged.back().second) {
      merged.push_back(r);
    } else if (r.second > merged.back().second) {
      merged.back().second = r.second;
    }
  }
  ranges.swap(merged);

  auto range_hits = [&](std::uint64_t start, std::uint64_t end) {
    const auto it =
        std::lower_bound(ranges.begin(), ranges.end(), std::make_pair(start, std::uint64_t{0}),
                         [](const auto& a, const auto& b) { return a.second <= b.first; });
    return it != ranges.end() && it->first < end && it->second > start;
  };

  std::unordered_set<std::uint64_t> hit_block_set;
  std::unordered_set<std::uint64_t> hit_insn_set;
  for (const Instruction& insn : analysis.instructions) {
    std::uint64_t insn_end = 0;
    if (checked::add_overflow(insn.address, static_cast<std::uint64_t>(insn.length), insn_end)) {
      continue;
    }
    if (range_hits(insn.address, insn_end)) {
      hit_insn_set.insert(insn.address);
    }
  }

  std::unordered_map<std::uint32_t, FunctionCoverage> by_func;
  for (const Function& fn : analysis.functions) {
    FunctionCoverage fc;
    fc.address = fn.address;
    fc.name = fn.name;
    by_func.emplace(fn.id.value(), std::move(fc));
  }

  for (const BasicBlock& block : analysis.cfg.blocks) {
    ++result.total_blocks;
    const bool hit = range_hits(block.address, block.end_address);
    if (hit) {
      hit_block_set.insert(block.address);
      ++result.hit_blocks;
    }
    auto fn_it = by_func.find(block.function.value());
    if (fn_it != by_func.end()) {
      ++fn_it->second.total_blocks;
      if (hit) {
        ++fn_it->second.hit_blocks;
      }
      const std::size_t first = block.first_instruction;
      const std::size_t count = block.instruction_count;
      if (first <= analysis.instructions.size() && count <= analysis.instructions.size() - first) {
        fn_it->second.total_instructions += count;
        for (std::size_t i = first; i < first + count; ++i) {
          if (hit_insn_set.count(analysis.instructions[i].address) != 0) {
            ++fn_it->second.hit_instructions;
          }
        }
      }
    }
  }

  result.total_instructions = analysis.instructions.size();
  result.hit_instructions = hit_insn_set.size();
  result.hit_block_addresses.assign(hit_block_set.begin(), hit_block_set.end());
  std::sort(result.hit_block_addresses.begin(), result.hit_block_addresses.end());
  result.hit_instruction_addresses.assign(hit_insn_set.begin(), hit_insn_set.end());
  std::sort(result.hit_instruction_addresses.begin(), result.hit_instruction_addresses.end());

  result.functions.reserve(by_func.size());
  for (auto& [_, fc] : by_func) {
    if (fc.total_blocks > 0) {
      fc.block_coverage_pct =
          100.0 * static_cast<double>(fc.hit_blocks) / static_cast<double>(fc.total_blocks);
    }
    if (fc.total_instructions > 0) {
      fc.instruction_coverage_pct = 100.0 * static_cast<double>(fc.hit_instructions) /
                                    static_cast<double>(fc.total_instructions);
    }
    result.functions.push_back(std::move(fc));
  }
  std::sort(
      result.functions.begin(), result.functions.end(),
      [](const FunctionCoverage& a, const FunctionCoverage& b) { return a.address < b.address; });
  return result;
}

CoverageDiff diff_coverage(const ImageCoverage& a, const ImageCoverage& b) {
  CoverageDiff diff;
  std::set_difference(a.hit_block_addresses.begin(), a.hit_block_addresses.end(),
                      b.hit_block_addresses.begin(), b.hit_block_addresses.end(),
                      std::back_inserter(diff.blocks_only_in_a));
  std::set_difference(b.hit_block_addresses.begin(), b.hit_block_addresses.end(),
                      a.hit_block_addresses.begin(), a.hit_block_addresses.end(),
                      std::back_inserter(diff.blocks_only_in_b));
  std::set_intersection(a.hit_block_addresses.begin(), a.hit_block_addresses.end(),
                        b.hit_block_addresses.begin(), b.hit_block_addresses.end(),
                        std::back_inserter(diff.blocks_in_both));

  std::set_difference(a.hit_instruction_addresses.begin(), a.hit_instruction_addresses.end(),
                      b.hit_instruction_addresses.begin(), b.hit_instruction_addresses.end(),
                      std::back_inserter(diff.instructions_only_in_a));
  std::set_difference(b.hit_instruction_addresses.begin(), b.hit_instruction_addresses.end(),
                      a.hit_instruction_addresses.begin(), a.hit_instruction_addresses.end(),
                      std::back_inserter(diff.instructions_only_in_b));
  std::set_intersection(a.hit_instruction_addresses.begin(), a.hit_instruction_addresses.end(),
                        b.hit_instruction_addresses.begin(), b.hit_instruction_addresses.end(),
                        std::back_inserter(diff.instructions_in_both));

  std::unordered_map<std::uint64_t, const FunctionCoverage*> map_b;
  for (const auto& fc : b.functions) {
    map_b.emplace(fc.address, &fc);
  }
  std::unordered_set<std::uint64_t> seen;
  for (const auto& fa : a.functions) {
    seen.insert(fa.address);
    const auto it = map_b.find(fa.address);
    const FunctionCoverage empty{};
    const FunctionCoverage& fb = it == map_b.end() ? empty : *it->second;
    if (fa.hit_blocks != fb.hit_blocks || fa.hit_instructions != fb.hit_instructions) {
      diff.changed_functions.push_back(FunctionCoverageDelta{fa.address, fa.name, fa.hit_blocks,
                                                             fb.hit_blocks, fa.hit_instructions,
                                                             fb.hit_instructions});
    }
  }
  for (const auto& fb : b.functions) {
    if (seen.count(fb.address) == 0 && (fb.hit_blocks != 0 || fb.hit_instructions != 0)) {
      diff.changed_functions.push_back(
          FunctionCoverageDelta{fb.address, fb.name, 0, fb.hit_blocks, 0, fb.hit_instructions});
    }
  }
  std::sort(diff.changed_functions.begin(), diff.changed_functions.end(),
            [](const FunctionCoverageDelta& x, const FunctionCoverageDelta& y) {
              return x.address < y.address;
            });
  return diff;
}

ImageCoverage merge_coverage(std::span<const ImageCoverage> runs, const AnalysisResult& analysis) {
  ImageCoverage result;
  const ImageCoverage* first = nullptr;
  std::unordered_set<std::uint64_t> union_blocks;
  std::unordered_set<std::uint64_t> union_insns;
  for (const ImageCoverage& run : runs) {
    if (!run.matched) {
      continue;
    }
    if (first == nullptr) {
      first = &run;
    }
    union_blocks.insert(run.hit_block_addresses.begin(), run.hit_block_addresses.end());
    union_insns.insert(run.hit_instruction_addresses.begin(), run.hit_instruction_addresses.end());
  }
  if (first == nullptr) {
    result.matched = false;
    result.matched_by = "none";
    return result;
  }

  result.matched = true;
  result.matched_by = "merged";
  result.matched_module = first->matched_module;
  result.rebased_from = first->rebased_from;
  result.rebased_to = first->rebased_to;

  std::unordered_set<std::uint64_t> hit_block_set;
  std::unordered_set<std::uint64_t> hit_insn_set;
  for (const Instruction& insn : analysis.instructions) {
    if (union_insns.count(insn.address) != 0) {
      hit_insn_set.insert(insn.address);
    }
  }

  std::unordered_map<std::uint32_t, FunctionCoverage> by_func;
  for (const Function& fn : analysis.functions) {
    FunctionCoverage fc;
    fc.address = fn.address;
    fc.name = fn.name;
    by_func.emplace(fn.id.value(), std::move(fc));
  }

  for (const BasicBlock& block : analysis.cfg.blocks) {
    ++result.total_blocks;
    const bool hit = union_blocks.count(block.address) != 0;
    if (hit) {
      hit_block_set.insert(block.address);
      ++result.hit_blocks;
    }
    auto fn_it = by_func.find(block.function.value());
    if (fn_it != by_func.end()) {
      ++fn_it->second.total_blocks;
      if (hit) {
        ++fn_it->second.hit_blocks;
      }
      const std::size_t first_idx = block.first_instruction;
      const std::size_t count = block.instruction_count;
      if (first_idx <= analysis.instructions.size() &&
          count <= analysis.instructions.size() - first_idx) {
        fn_it->second.total_instructions += count;
        for (std::size_t i = first_idx; i < first_idx + count; ++i) {
          if (hit_insn_set.count(analysis.instructions[i].address) != 0) {
            ++fn_it->second.hit_instructions;
          }
        }
      }
    }
  }

  result.total_instructions = analysis.instructions.size();
  result.hit_instructions = hit_insn_set.size();
  result.hit_block_addresses.assign(hit_block_set.begin(), hit_block_set.end());
  std::sort(result.hit_block_addresses.begin(), result.hit_block_addresses.end());
  result.hit_instruction_addresses.assign(hit_insn_set.begin(), hit_insn_set.end());
  std::sort(result.hit_instruction_addresses.begin(), result.hit_instruction_addresses.end());

  result.functions.reserve(by_func.size());
  for (auto& [_, fc] : by_func) {
    if (fc.total_blocks > 0) {
      fc.block_coverage_pct =
          100.0 * static_cast<double>(fc.hit_blocks) / static_cast<double>(fc.total_blocks);
    }
    if (fc.total_instructions > 0) {
      fc.instruction_coverage_pct = 100.0 * static_cast<double>(fc.hit_instructions) /
                                    static_cast<double>(fc.total_instructions);
    }
    result.functions.push_back(std::move(fc));
  }
  std::sort(
      result.functions.begin(), result.functions.end(),
      [](const FunctionCoverage& a, const FunctionCoverage& b) { return a.address < b.address; });
  return result;
}

}  // namespace donkey
