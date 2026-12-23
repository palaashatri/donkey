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

std::vector<std::string_view> split_csv(std::string_view line) {
  std::vector<std::string_view> parts;
  std::size_t start = 0;
  while (start <= line.size()) {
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
  if (starts_with(mod_header, "version ")) {
    const auto parts = split_csv(mod_header);
    if (parts.size() < 2 || !parse_u32_base(parts[0].substr(8), 10, mod_table_version) ||
        !starts_with(parts[1], "count ") || !parse_u32_base(parts[1].substr(6), 10, mod_count)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid versioned Module Table header");
    }
    if (mod_table_version < 2 || mod_table_version > 4) {
      return make_error<DrcovTrace>(Status::Unsupported, "drcov.unsupported_version",
                                    "only Module Table versions 2-4 are supported");
    }
    // Consume optional "Columns: ..." line.
    const std::size_t saved = pos;
    if (read_line(bytes, pos, line) && !starts_with(line, "Columns:")) {
      pos = saved;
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

  std::unordered_set<std::uint32_t> module_ids;
  trace.modules.reserve(mod_count);
  for (std::uint32_t i = 0; i < mod_count; ++i) {
    if (!read_line(bytes, pos, line)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.truncated",
                                    "truncated Module Table");
    }
    const auto parts = split_csv(line);
    // Minimum columns: v2 = id, base, end, entry, checksum, timestamp, path (7)
    // v3/v4 add containing_id / preferred_base / etc.; path is always the last field.
    const std::size_t min_cols = (mod_table_version == 2) ? 7 : 6;
    if (parts.size() < min_cols) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "malformed Module Table row");
    }
    DrcovModule mod;
    if (!parse_u32_base(parts[0], 10, mod.id)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed", "invalid module id");
    }
    if (!module_ids.insert(mod.id).second) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed", "duplicate module id");
    }
    const std::size_t base_col = (mod_table_version >= 3 && parts.size() >= 8) ? 2 : 1;
    if (base_col + 2 >= parts.size() || !parse_u64_base(parts[base_col], 16, mod.base) ||
        !parse_u64_base(parts[base_col + 1], 16, mod.end) || mod.end < mod.base) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid module base/end range");
    }
    if (!parse_u64_base(parts[base_col + 2], 16, mod.entry)) {
      return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                    "invalid module entry address");
    }
    if (base_col + 4 < parts.size()) {
      std::uint32_t csum = 0;
      std::uint32_t ts = 0;
      if (parse_u32_base(parts[base_col + 3], 16, csum)) {
        mod.checksum = csum;
      }
      if (parse_u32_base(parts[base_col + 4], 16, ts)) {
        mod.timestamp = ts;
      }
    }
    mod.path = std::string(parts.back());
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

  // Peek whether the BB table is text (`module[  0]: 0x...,   N`) or binary (8 bytes per entry).
  std::size_t peek_pos = pos;
  std::string_view peek_line;
  const bool looks_text =
      bb_count > 0 && read_line(bytes, peek_pos, peek_line) && starts_with(peek_line, "module[");
  trace.text_table = looks_text;
  trace.blocks.reserve(bb_count);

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
          module_ids.find(mod_id) == module_ids.end()) {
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
      if (module_ids.find(block.module_id) == module_ids.end()) {
        return make_error<DrcovTrace>(Status::InvalidInput, "drcov.malformed",
                                      "unknown module id in binary BB entry");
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
  result.rebased_from = result.matched_module->base;
  const std::uint32_t matched_id = result.matched_module->id;
  for (std::size_t i = 0; i < trace.modules.size(); ++i) {
    if (i != *matched_idx) {
      result.unmatched_modules.push_back(trace.modules[i]);
    }
  }

  // Collect rebased [start, end) ranges for the matched module.
  std::vector<std::pair<std::uint64_t, std::uint64_t>> ranges;
  for (const DrcovBlock& block : trace.blocks) {
    if (block.module_id != matched_id || block.size == 0) {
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

}  // namespace donkey
