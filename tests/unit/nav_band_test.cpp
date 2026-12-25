#include "nav_band.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"

namespace donkey::ui {
namespace {

TEST(NavBand, EmptyImageReturnsEmptyModelAndSafeHelpers) {
  BinaryImage image;
  AnalysisResult analysis;
  const NavBandModel model = build_nav_band(image, analysis);
  EXPECT_TRUE(model.empty());
  EXPECT_EQ(nav_band_address_at(model, 0.5f), 0u);
  EXPECT_FLOAT_EQ(nav_band_fraction_for(model, 0x1000), 0.0f);
}

TEST(NavBand, RealElfFixtureProducesCategoriesAndRoundTripsAddresses) {
  auto loaded = load_binary(std::string(DONKEY_FIXTURE_DIR) + "/stubs/stubs_x86_64");
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const NavBandModel model = build_nav_band(loaded.value().image, analyzed.value(), 256);
  ASSERT_FALSE(model.empty());
  EXPECT_EQ(model.buckets.size(), 256u);
  EXPECT_LT(model.min_address, model.max_address);

  bool saw_import = false;
  bool saw_func = false;
  bool saw_section = false;
  for (const NavBandBucket& bucket : model.buckets) {
    if (bucket.category == NavBandCategory::ImportStub) {
      saw_import = true;
    } else if (bucket.category == NavBandCategory::Function) {
      saw_func = true;
    }
    if (!bucket.section_name.empty()) {
      saw_section = true;
    }
  }
  EXPECT_TRUE(saw_import);
  EXPECT_TRUE(saw_func);
  EXPECT_TRUE(saw_section);

  EXPECT_EQ(nav_band_address_at(model, -0.5f), model.min_address);
  EXPECT_EQ(nav_band_address_at(model, 1.5f), model.max_address);
  EXPECT_FLOAT_EQ(nav_band_fraction_for(model, model.min_address - 1), 0.0f);
  EXPECT_FLOAT_EQ(nav_band_fraction_for(model, model.max_address), 1.0f);

  std::uint64_t prev = model.min_address;
  for (int step = 0; step <= 10; ++step) {
    const float f = static_cast<float>(step) * 0.1f;
    const std::uint64_t addr = nav_band_address_at(model, f);
    EXPECT_GE(addr, prev);
    EXPECT_LE(addr, model.max_address);
    const float back = nav_band_fraction_for(model, addr);
    EXPECT_NEAR(back, f, 0.02f);
    prev = addr;
  }
}

TEST(NavBand, ClampsBucketCountHandlesHighAddressesAndAppliesPrecedence) {
  BinaryImage image;
  Section ro;
  ro.name = ".rodata";
  ro.address = 0x1000;
  ro.virtual_size = 0x100;
  ro.readable = true;
  image.sections.push_back(ro);

  Section text;
  text.name = ".text";
  text.address = 0x2000;
  text.virtual_size = 0x100;
  text.readable = true;
  text.executable = true;
  image.sections.push_back(text);

  AnalysisResult analysis;
  StringLiteral lit;
  lit.mapped = true;
  lit.address = 0x1020;
  lit.text = "hello world";
  analysis.strings.push_back(lit);

  Function fn;
  fn.address = 0x2010;
  fn.end_address = 0x2050;
  fn.has_extent = true;
  fn.name = "worker";
  analysis.functions.push_back(fn);

  Function stub;
  stub.address = 0x2020;
  stub.end_address = 0x2030;
  stub.has_extent = true;
  stub.name = "puts@plt";
  stub.import_name = "puts";
  analysis.functions.push_back(stub);

  EXPECT_EQ(build_nav_band(image, analysis, 0).buckets.size(), 1u);
  EXPECT_EQ(build_nav_band(image, analysis, 10000).buckets.size(), 2048u);

  const NavBandModel model = build_nav_band(image, analysis, 256);
  const auto bucket_at = [&](std::uint64_t addr) -> const NavBandBucket& {
    const float f = nav_band_fraction_for(model, addr);
    const std::size_t idx = std::min<std::size_t>(
        model.buckets.size() - 1,
        static_cast<std::size_t>(f * static_cast<float>(model.buckets.size())));
    return model.buckets[idx];
  };
  EXPECT_EQ(bucket_at(0x1020).category, NavBandCategory::StringData);
  EXPECT_EQ(bucket_at(0x2010).category, NavBandCategory::Function);
  EXPECT_EQ(bucket_at(0x2020).category, NavBandCategory::ImportStub);

  // High-address overflow guard near UINT64_MAX.
  BinaryImage high_img;
  Section top;
  top.name = ".high";
  top.address = std::numeric_limits<std::uint64_t>::max() - 128;
  top.virtual_size = 512;
  top.readable = true;
  top.writable = true;
  high_img.sections.push_back(top);

  const NavBandModel high_model = build_nav_band(high_img, AnalysisResult{}, 64);
  ASSERT_FALSE(high_model.empty());
  EXPECT_EQ(high_model.max_address, std::numeric_limits<std::uint64_t>::max());
}

}  // namespace
}  // namespace donkey::ui
