#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"

namespace donkey::ui {

enum class NavBandCategory : std::uint8_t {
  Unmapped = 0,
  WritableData,
  ReadOnlyData,
  StringData,
  Code,
  Function,
  ImportStub,
};

[[nodiscard]] const char* nav_band_category_name(NavBandCategory category) noexcept;

struct NavBandBucket {
  std::uint64_t start_address = 0;
  std::uint64_t end_address = 0;
  NavBandCategory category = NavBandCategory::Unmapped;
  std::string section_name;
  std::string symbol_hint;
};

struct NavBandModel {
  std::uint64_t min_address = 0;
  std::uint64_t max_address = 0;
  std::vector<NavBandBucket> buckets;

  [[nodiscard]] bool empty() const noexcept {
    return buckets.empty() || max_address <= min_address;
  }
};

[[nodiscard]] NavBandModel build_nav_band(const BinaryImage& image, const AnalysisResult& analysis,
                                          std::size_t bucket_count = 256);

[[nodiscard]] std::uint64_t nav_band_address_at(const NavBandModel& model, float fraction) noexcept;

[[nodiscard]] float nav_band_fraction_for(const NavBandModel& model,
                                          std::uint64_t address) noexcept;

}  // namespace donkey::ui
