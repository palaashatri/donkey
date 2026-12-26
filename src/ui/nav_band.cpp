#include "nav_band.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

namespace donkey::ui {
namespace {

std::uint64_t saturating_add(std::uint64_t a, std::uint64_t b) noexcept {
  constexpr std::uint64_t kMax = std::numeric_limits<std::uint64_t>::max();
  return a > kMax - b ? kMax : a + b;
}

std::string truncate_hint(const std::string& text) {
  constexpr std::size_t kMaxLen = 40;
  if (text.size() <= kMaxLen) {
    return text;
  }
  return text.substr(0, kMaxLen - 3) + "...";
}

std::size_t bucket_index_for(std::uint64_t address, std::uint64_t min_address, double span,
                             std::size_t count) noexcept {
  if (address <= min_address || count <= 1 || span <= 0.0) {
    return 0;
  }
  const double rel = static_cast<double>(address - min_address) / span;
  const double scaled = rel * static_cast<double>(count);
  if (!(scaled >= 0.0)) {
    return 0;
  }
  if (scaled >= static_cast<double>(count - 1)) {
    return count - 1;
  }
  return static_cast<std::size_t>(scaled);
}

}  // namespace

const char* nav_band_category_name(NavBandCategory category) noexcept {
  switch (category) {
    case NavBandCategory::Unmapped:
      return "Unmapped";
    case NavBandCategory::WritableData:
      return "Data";
    case NavBandCategory::ReadOnlyData:
      return "R/O Data";
    case NavBandCategory::StringData:
      return "String";
    case NavBandCategory::Code:
      return "Code";
    case NavBandCategory::Function:
      return "Function";
    case NavBandCategory::ImportStub:
      return "Import Stub";
  }
  return "Unknown";
}

NavBandModel build_nav_band(const BinaryImage& image, const AnalysisResult& analysis,
                            std::size_t bucket_count) {
  NavBandModel model;
  bool have_section = false;
  for (const Section& section : image.sections) {
    if (section.address == 0 || section.virtual_size == 0) {
      continue;
    }
    const std::uint64_t end = saturating_add(section.address, section.virtual_size);
    if (end <= section.address) {
      continue;
    }
    if (!have_section) {
      model.min_address = section.address;
      model.max_address = end;
      have_section = true;
    } else {
      model.min_address = std::min(model.min_address, section.address);
      model.max_address = std::max(model.max_address, end);
    }
  }
  if (!have_section || model.max_address <= model.min_address) {
    return NavBandModel{};
  }

  const std::size_t count = std::clamp<std::size_t>(bucket_count, 1, 2048);
  const std::uint64_t total_span = model.max_address - model.min_address;
  const double span = static_cast<double>(total_span);
  model.buckets.resize(count);
  for (std::size_t i = 0; i < count; ++i) {
    NavBandBucket& bucket = model.buckets[i];
    const double f0 = static_cast<double>(i) / static_cast<double>(count);
    const double f1 = static_cast<double>(i + 1) / static_cast<double>(count);
    const std::uint64_t off0 =
        i == 0 ? 0 : static_cast<std::uint64_t>(std::min(span, std::floor(f0 * span)));
    const std::uint64_t off1 =
        (i + 1 == count) ? total_span
                         : static_cast<std::uint64_t>(std::min(span, std::floor(f1 * span)));
    bucket.start_address = saturating_add(model.min_address, off0);
    bucket.end_address = std::max(bucket.start_address, saturating_add(model.min_address, off1));
  }

  auto project_range = [&](std::uint64_t raw_start, std::uint64_t raw_end, NavBandCategory category,
                           const std::string& section_name, const std::string& symbol_hint) {
    if (raw_end <= raw_start || raw_end <= model.min_address || raw_start >= model.max_address) {
      return;
    }
    const std::uint64_t start = std::max(raw_start, model.min_address);
    const std::uint64_t end = std::min(raw_end, model.max_address);
    if (end <= start) {
      return;
    }
    const std::size_t first = bucket_index_for(start, model.min_address, span, count);
    const std::size_t last = bucket_index_for(end - 1, model.min_address, span, count);
    for (std::size_t i = first; i <= last; ++i) {
      NavBandBucket& bucket = model.buckets[i];
      if (!section_name.empty() && bucket.section_name.empty()) {
        bucket.section_name = section_name;
      }
      const bool upgrade = static_cast<int>(category) > static_cast<int>(bucket.category);
      if (upgrade) {
        bucket.category = category;
        if (!symbol_hint.empty()) {
          bucket.symbol_hint = symbol_hint;
        }
      } else if (!symbol_hint.empty() && bucket.symbol_hint.empty()) {
        bucket.symbol_hint = symbol_hint;
      }
    }
  };

  for (const Section& section : image.sections) {
    if (section.address == 0 || section.virtual_size == 0) {
      continue;
    }
    const std::uint64_t end = saturating_add(section.address, section.virtual_size);
    const NavBandCategory category = section.executable ? NavBandCategory::Code
                                     : section.writable ? NavBandCategory::WritableData
                                                        : NavBandCategory::ReadOnlyData;
    project_range(section.address, end, category, section.name, "");
  }

  for (const StringLiteral& literal : analysis.strings) {
    if (!literal.mapped || literal.address == 0 || literal.text.empty()) {
      continue;
    }
    const std::uint64_t end = saturating_add(literal.address, literal.text.size());
    project_range(literal.address, end, NavBandCategory::StringData, "",
                  truncate_hint(literal.text));
  }

  for (const Function& function : analysis.functions) {
    if (function.address == 0) {
      continue;
    }
    const std::uint64_t end = (function.has_extent && function.end_address > function.address)
                                  ? function.end_address
                                  : saturating_add(function.address, 1);
    const bool is_stub = !function.import_name.empty() || !function.stub_target.empty();
    const NavBandCategory category =
        is_stub ? NavBandCategory::ImportStub : NavBandCategory::Function;
    project_range(function.address, end, category, "", truncate_hint(function.name));
  }

  return model;
}

std::uint64_t nav_band_address_at(const NavBandModel& model, float fraction) noexcept {
  if (model.empty()) {
    return 0;
  }
  if (!(fraction > 0.0f)) {
    return model.min_address;
  }
  if (fraction >= 1.0f) {
    return model.max_address;
  }
  const std::uint64_t total_span = model.max_address - model.min_address;
  const double scaled = static_cast<double>(total_span) * static_cast<double>(fraction);
  if (scaled >= static_cast<double>(total_span)) {
    return model.max_address;
  }
  return saturating_add(model.min_address, static_cast<std::uint64_t>(scaled));
}

float nav_band_fraction_for(const NavBandModel& model, std::uint64_t address) noexcept {
  if (model.empty() || address <= model.min_address) {
    return 0.0f;
  }
  if (address >= model.max_address) {
    return 1.0f;
  }
  const double span = static_cast<double>(model.max_address - model.min_address);
  if (span <= 0.0) {
    return 0.0f;
  }
  return static_cast<float>(static_cast<double>(address - model.min_address) / span);
}

}  // namespace donkey::ui
