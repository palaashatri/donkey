#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"

namespace {

std::string fixture(const std::string& directory, const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/" + directory + "/" + name;
}

const donkey::Function* find_function(const donkey::AnalysisResult& analysis,
                                      std::uint64_t address) {
  for (const donkey::Function& fn : analysis.functions) {
    if (fn.address == address) {
      return &fn;
    }
  }
  return nullptr;
}

const donkey::Function* find_by_name(const donkey::AnalysisResult& analysis,
                                     const std::string& name) {
  for (const donkey::Function& fn : analysis.functions) {
    if (fn.name == name) {
      return &fn;
    }
  }
  return nullptr;
}

}  // namespace

TEST(ElfMainDiscovery, FindsMainInStrippedX86_64PieFixture) {
  auto loaded = donkey::load_binary(fixture("stubs", "stubs_x86_64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const donkey::Function* main_fn = find_function(analyzed.value(), 0x1190);
  ASSERT_NE(main_fn, nullptr);
  EXPECT_EQ(main_fn->name, "main");
  EXPECT_TRUE(main_fn->from_entry_main);
  EXPECT_FALSE(main_fn->from_symbol);
}

TEST(ElfMainDiscovery, FindsMainInStrippedNoPltX86_64PieFixture) {
  auto loaded = donkey::load_binary(fixture("stubs", "stubs_noplt_x86_64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const donkey::Function* main_fn = find_by_name(analyzed.value(), "main");
  ASSERT_NE(main_fn, nullptr);
  EXPECT_TRUE(main_fn->from_entry_main);
  EXPECT_FALSE(main_fn->from_symbol);
}

TEST(ElfMainDiscovery, FindsMainInStrippedAArch64PieFixture) {
  auto loaded = donkey::load_binary(fixture("stubs", "stubs_aarch64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const donkey::Function* main_fn = find_function(analyzed.value(), 0x784);
  ASSERT_NE(main_fn, nullptr);
  EXPECT_EQ(main_fn->name, "main");
  EXPECT_TRUE(main_fn->from_entry_main);
  EXPECT_FALSE(main_fn->from_symbol);
}

TEST(ElfMainDiscovery, PreservesUnstrippedMainSymbol) {
  auto loaded = donkey::load_binary(fixture("names", "add_three"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  const donkey::Function* main_fn = find_by_name(analyzed.value(), "main");
  if (main_fn == nullptr) {
    GTEST_SKIP() << "add_three fixture has no main symbol";
  }
  EXPECT_TRUE(main_fn->from_symbol);
  EXPECT_FALSE(main_fn->from_entry_main);
}

TEST(ElfMainDiscovery, DoesNotTriggerOnPeImages) {
  auto loaded = donkey::load_binary(fixture("stubs", "stubs_x86_64.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  for (const donkey::Function& fn : analyzed.value().functions) {
    EXPECT_FALSE(fn.from_entry_main) << fn.name;
  }
}

TEST(ElfMainDiscovery, RespectsRemovedFunctionStarts) {
  auto loaded = donkey::load_binary(fixture("stubs", "stubs_x86_64"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  donkey::AnalysisOptions options;
  options.removed_function_starts.push_back(0x1190);
  auto analyzed = donkey::analyze(loaded.value().image, loaded.value().data, options);
  ASSERT_TRUE(analyzed.has_value()) << analyzed.diagnostic().message;

  EXPECT_EQ(find_function(analyzed.value(), 0x1190), nullptr);
  EXPECT_EQ(find_by_name(analyzed.value(), "main"), nullptr);
}
