// G24: function starts found in gaps (Function::from_gap), on a synthetic x86-64 `.text`.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"

namespace {

donkey::BinaryImage text_image(std::vector<std::byte>& data, const char* section_name) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.entry_point = 0x1000;
  image.file_size = data.size();
  donkey::Section text;
  text.name = section_name;
  text.address = 0x1000;
  text.file_offset = 0;
  text.file_size = data.size();
  text.virtual_size = data.size();
  text.executable = true;
  text.readable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  return image;
}

void put(std::vector<std::byte>& data, std::size_t at, std::initializer_list<unsigned> bytes) {
  for (const unsigned byte : bytes) {
    data[at++] = static_cast<std::byte>(byte);
  }
}

// 0x1000 entry: push rbp; pop rbp; ret.        then padding
// 0x1010: push rbp; jmp 0x1030                  no call, symbol or unwind record names it
// 0x1020: mov eax, 1; ret                       does not open a function
// 0x1030: push rbx; pop rbx; ret                a jump from 0x1010 reaches it
// 0x1040: ret                                   then int3 padding
// 0x1050: endbr64; push rbx; pop rbx; ret       a gap start after a return and padding
std::vector<std::byte> layout() {
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0x55, 0x5d, 0xc3});
  put(data, 0x10, {0x55, 0xeb, 0x1d});
  put(data, 0x20, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  put(data, 0x30, {0x53, 0x5b, 0xc3});
  put(data, 0x40, {0xc3, 0xcc, 0xcc});
  put(data, 0x50, {0xf3, 0x0f, 0x1e, 0xfa, 0x53, 0x5b, 0xc3});
  return data;
}

const donkey::Function* find(const donkey::AnalysisResult& result, std::uint64_t address) {
  const auto found = std::find_if(result.functions.begin(), result.functions.end(),
                                  [&](const donkey::Function& f) { return f.address == address; });
  return found == result.functions.end() ? nullptr : &*found;
}

}  // namespace

TEST(GapStarts, CodeNoFunctionReachesIsAStartWhenItLooksLikeOne) {
  auto data = layout();
  auto analysis = donkey::analyze(text_image(data, ".text"), data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const auto& result = analysis.value();
  const auto* entry = find(result, 0x1000);
  ASSERT_NE(entry, nullptr);
  EXPECT_FALSE(entry->from_gap);
  // After a return and padding, opening with a push.
  const auto* after_ret = find(result, 0x1010);
  ASSERT_NE(after_ret, nullptr);
  EXPECT_TRUE(after_ret->from_gap);
  // After a return and int3 padding, opening with endbr64.
  const auto* endbr = find(result, 0x1050);
  ASSERT_NE(endbr, nullptr);
  EXPECT_TRUE(endbr->from_gap);
  // Opens with mov: not a guess the rule makes.
  EXPECT_EQ(find(result, 0x1020), nullptr);
  // Reached by the jump from 0x1010: a block of that function.
  EXPECT_EQ(find(result, 0x1030), nullptr);
}

TEST(GapStarts, OnlyCodeSectionsAndOnlyWhenEnabled) {
  auto data = layout();
  auto plt = donkey::analyze(text_image(data, ".plt"), data);
  ASSERT_TRUE(plt.has_value());
  EXPECT_EQ(find(plt.value(), 0x1010), nullptr);

  donkey::AnalysisOptions off;
  off.gap_function_starts = false;
  auto disabled = donkey::analyze(text_image(data, ".text"), data, off);
  ASSERT_TRUE(disabled.has_value());
  EXPECT_EQ(find(disabled.value(), 0x1010), nullptr);
}

TEST(GapStarts, NotOnAnotherInstructionSet) {
  auto data = layout();
  auto image = text_image(data, ".text");
  image.architecture = donkey::Architecture::AArch64;
  auto analysis = donkey::analyze(image, data);
  ASSERT_TRUE(analysis.has_value());
  EXPECT_EQ(find(analysis.value(), 0x1010), nullptr);
}

// Only real no-ops are skipped between a return and a start: an `xchg [rdi], eax` writes memory,
// and `int 0x80` resumes after the call, so the code after either is not a function start. A
// `ud2` ends a path for good, so a start can follow it.
TEST(GapStarts, OnlyNopsAndTrapsPrecedeAStart) {
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put(data, 0x00, {0x55, 0x5d, 0xc3});  // entry
  put(data, 0x08, {0x87, 0x07});        // xchg [rdi], eax
  put(data, 0x0a, {0x55, 0x5d, 0xc3});  // push rbp; pop rbp; ret: not a start
  put(data, 0x10, {0xcd, 0x80});        // int 0x80
  put(data, 0x12, {0x55, 0x5d, 0xc3});  // not a start
  put(data, 0x20, {0x0f, 0x0b});        // ud2, itself not a start (no terminator)
  put(data, 0x30, {0x55, 0x5d, 0xc3});  // follows ud2 and padding: a start
  auto analysis = donkey::analyze(text_image(data, ".text"), data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_EQ(find(analysis.value(), 0x100a), nullptr);
  EXPECT_EQ(find(analysis.value(), 0x1012), nullptr);
  EXPECT_EQ(find(analysis.value(), 0x1020), nullptr);
  const auto* after_trap = find(analysis.value(), 0x1030);
  ASSERT_NE(after_trap, nullptr);
  EXPECT_TRUE(after_trap->from_gap);
}

TEST(GapStarts, NotOnMachO) {
  auto data = layout();
  auto image = text_image(data, ".text");
  image.format = donkey::BinaryFormat::MachO;
  auto analysis = donkey::analyze(image, data);
  ASSERT_TRUE(analysis.has_value());
  EXPECT_EQ(find(analysis.value(), 0x1010), nullptr);
}
