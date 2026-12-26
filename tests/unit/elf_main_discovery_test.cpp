#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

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

// Whether `_start` (at 0x401000) is read as passing 0x401080 to `__libc_start_main`. The bytes
// from 0x401000 are `start`; 0x401060 is a helper that writes edi, 0x401070 stands for
// `__libc_start_main` and 0x401080 is the candidate.
bool finds_main(donkey::Architecture architecture, std::vector<std::uint8_t> start) {
  std::vector<std::byte> data(0x90, std::byte{0xcc});
  const auto place = [&](std::size_t at, const std::vector<std::uint8_t>& bytes) {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
      data[at + i] = static_cast<std::byte>(bytes[i]);
    }
  };
  place(0, start);
  place(0x60, {0xbf, 0x60, 0x10, 0x40, 0x00, 0xc3});  // mov edi, 0x401060; ret
  place(0x70, {0xc3});
  place(0x80, {0xc3});
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = architecture;
  image.bits = architecture == donkey::Architecture::X86_64 ? 64 : 32;
  image.entry_point = 0x401000;
  donkey::Section text;
  text.name = ".text";
  text.address = 0x401000;
  text.file_size = data.size();
  text.virtual_size = data.size();
  text.executable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  donkey::Symbol start_main;
  start_main.name = "__libc_start_main";
  start_main.address = 0x401070;
  start_main.kind = donkey::SymbolKind::Function;
  image.symbols.push_back(start_main);
  auto analyzed = donkey::analyze(image, data);
  EXPECT_TRUE(analyzed.has_value());
  if (!analyzed.has_value()) {
    return false;
  }
  const donkey::Function* candidate = find_function(analyzed.value(), 0x401080);
  return candidate != nullptr && candidate->from_entry_main;
}

}  // namespace

// The tracked argument is dropped when anything may have changed it.
TEST(ElfMainDiscovery, DropsAnArgumentThatMayHaveChanged) {
  using donkey::Architecture;
  // mov edi, 0x401080; call 0x401070
  EXPECT_TRUE(finds_main(Architecture::X86_64,
                         {0xbf, 0x80, 0x10, 0x40, 0x00, 0xe8, 0x66, 0x00, 0x00, 0x00, 0xc3}));
  // mov edi, 0x401080; call 0x401060 (writes edi); call 0x401070
  EXPECT_FALSE(finds_main(Architecture::X86_64, {0xbf, 0x80, 0x10, 0x40, 0x00, 0xe8, 0x56, 0x00,
                                                 0x00, 0x00, 0xe8, 0x61, 0x00, 0x00, 0x00, 0xc3}));
  // mov edi, 0x401080; mov dil, 0; call 0x401070
  EXPECT_FALSE(finds_main(Architecture::X86_64, {0xbf, 0x80, 0x10, 0x40, 0x00, 0x40, 0xb7, 0x00,
                                                 0xe8, 0x63, 0x00, 0x00, 0x00, 0xc3}));
  // push 0x401080; call 0x401070
  EXPECT_TRUE(finds_main(Architecture::X86,
                         {0x68, 0x80, 0x10, 0x40, 0x00, 0xe8, 0x66, 0x00, 0x00, 0x00, 0xc3}));
  // push 0x401080; mov dword ptr [esp], 0x401060; call 0x401070
  EXPECT_FALSE(
      finds_main(Architecture::X86, {0x68, 0x80, 0x10, 0x40, 0x00, 0xc7, 0x04, 0x24, 0x60, 0x10,
                                     0x40, 0x00, 0xe8, 0x5f, 0x00, 0x00, 0x00, 0xc3}));
  // mov eax, 0x401080; xor al, al; push eax; call 0x401070
  EXPECT_FALSE(finds_main(Architecture::X86, {0xb8, 0x80, 0x10, 0x40, 0x00, 0x30, 0xc0, 0x50, 0xe8,
                                              0x63, 0x00, 0x00, 0x00, 0xc3}));
}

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
  ASSERT_NE(main_fn, nullptr) << "add_three fixture has no main symbol";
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
