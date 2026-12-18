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

namespace {

void append_u32(std::vector<std::byte>& out, std::uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) {
    out.push_back(static_cast<std::byte>((value >> shift) & 0xFFU));
  }
}

// A 32-bit `.eh_frame` with one CIE (augmentation "zR", sdata4 absolute FDE pointers, encoding
// 0x0b) and one FDE for [`start`, `start` + `size`). The CIE is 17 bytes, so the FDE starts at
// offset 17 and its CIE-pointer id field (at 21) holds 21.
std::vector<std::byte> eh_frame_with_one_fde(std::uint32_t start, std::uint32_t size) {
  std::vector<std::byte> out;
  append_u32(out, 0);                                       // length, patched below
  for (const unsigned value : {0x00U, 0x00U, 0x00U, 0x00U,  // CIE id
                               0x01U,                       // version
                               0x7AU, 0x52U, 0x00U,         // augmentation "zR"
                               0x01U,                       // code alignment
                               0x78U,                       // data alignment
                               0x10U,                       // return register
                               0x01U,                       // augmentation data length
                               0x0BU}) {                    // FDE pc_begin encoding: absptr sdata4
    out.push_back(static_cast<std::byte>(value & 0xFFU));
  }
  const auto cie_length = static_cast<std::uint32_t>(out.size() - 4);
  for (std::size_t i = 0; i < 4; ++i) {
    out[i] = static_cast<std::byte>((cie_length >> (8 * i)) & 0xFFU);
  }
  append_u32(out, 4 + 4 + 4 + 1);  // FDE length: id, pc_begin, pc_range, augmentation length
  append_u32(out, 21);             // CIE pointer: id field at offset 21 back to the CIE at 0
  append_u32(out, start);
  append_u32(out, size);
  out.push_back(std::byte{0});  // augmentation data length
  return out;
}

}  // namespace

// Regression (G16-T2, #179): collect_seeds gathered the unwind ranges into a local but never
// handed them to SeedCollection, so gap_function_starts saw an empty set in both analyze_pass
// and analyze_incremental and invented starts inside FDE ranges. The FDE here covers
// [0x1000, 0x1040): the candidate at 0x1010 lies inside it (part of that function, not a start),
// while the candidate at 0x1050 lies outside it and must still be found by the gap rule.
TEST(GapStarts, CandidateInsideAnUnwindRangeIsNotAStart) {
  auto data = layout();
  auto image = text_image(data, ".text");
  const auto eh_frame = eh_frame_with_one_fde(0x1000, 0x40);
  donkey::Section eh;
  eh.name = ".eh_frame";
  eh.address = 0x2000;
  eh.file_offset = data.size();
  eh.file_size = eh_frame.size();
  eh.virtual_size = eh_frame.size();
  eh.readable = true;
  eh.has_file_data = true;
  data.insert(data.end(), eh_frame.begin(), eh_frame.end());
  image.file_size = data.size();
  image.sections.push_back(eh);

  auto analysis = donkey::analyze(image, data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const auto& result = analysis.value();
  const auto* entry = find(result, 0x1000);
  ASSERT_NE(entry, nullptr);
  EXPECT_TRUE(entry->from_unwind);
  EXPECT_FALSE(entry->from_gap);
  // Inside the FDE range [0x1000, 0x1040): not a start, however function-like its bytes look.
  EXPECT_EQ(find(result, 0x1010), nullptr);
  // Outside the range: the gap rule still finds it.
  const auto* outside = find(result, 0x1050);
  ASSERT_NE(outside, nullptr);
  EXPECT_TRUE(outside->from_gap);
}

namespace {

// A PE-style `.text` at 0x1000 with an import address table at 0x2000, laid out as a MinGW link
// leaves one: the entry, then a run of 6-byte `jmp *slot(%rip)` stubs, one per imported name,
// that no call in the image reaches.
//   0x1000: push rbp; pop rbp; ret           the entry
//   0x1008: jmp *0x2000(%rip)  (Foo)         the first stub, after the entry's return
//   0x1010: jmp *0x2008(%rip)  (Bar)         not 16-aligned: stubs are packed at 8
//   0x1016: jmp *0x2010(%rip)  (Baz)
//   0x101c: jmp *0x2018(%rip)                a slot no import owns: not a stub
std::vector<std::byte> thunk_run_layout() {
  std::vector<std::byte> data(0x1100, std::byte{0xcc});
  put(data, 0x00, {0x55, 0x5d, 0xc3});
  const auto jump_through = [&](std::size_t at, std::uint64_t slot) {
    const auto rel = static_cast<std::uint32_t>(slot - (0x1000 + at + 6));
    put(data, at,
        {0xff, 0x25, rel & 0xffU, (rel >> 8) & 0xffU, (rel >> 16) & 0xffU, (rel >> 24) & 0xffU});
  };
  jump_through(0x08, 0x2000);
  jump_through(0x10, 0x2008);
  jump_through(0x16, 0x2010);
  jump_through(0x1c, 0x2018);
  return data;
}

donkey::BinaryImage thunk_run_image(std::vector<std::byte>& data) {
  donkey::BinaryImage image = text_image(data, ".text");
  image.format = donkey::BinaryFormat::Pe;
  image.sections[0].file_size = 0x100;
  image.sections[0].virtual_size = 0x100;
  donkey::Section idata;
  idata.name = ".idata";
  idata.address = 0x2000;
  idata.file_offset = 0x1000;
  idata.file_size = 0x100;
  idata.virtual_size = 0x100;
  idata.readable = true;
  idata.has_file_data = true;
  image.sections.push_back(idata);
  const std::pair<const char*, std::uint64_t> imports[] = {
      {"Foo", 0x2000}, {"Bar", 0x2008}, {"Baz", 0x2010}};
  for (const auto& [name, slot] : imports) {
    donkey::Symbol symbol;
    symbol.name = name;
    symbol.address = slot;
    symbol.imported = true;
    image.symbols.push_back(symbol);
  }
  return image;
}

}  // namespace

// IDA and Ghidra list every import stub of a MinGW image as a function, called or not. An
// uncalled stub opens with no frame and is 8-aligned, so the layout rule for gap starts did not
// see it; it has its own: a lone jump through an import's slot after a return or another jump.
TEST(GapStarts, UncalledImportThunksAreFunctionsNamedByTheirImport) {
  auto data = thunk_run_layout();
  auto analysis = donkey::analyze(thunk_run_image(data), data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const auto& result = analysis.value();
  const std::pair<std::uint64_t, const char*> stubs[] = {
      {0x1008, "Foo"}, {0x1010, "Bar"}, {0x1016, "Baz"}};
  for (const auto& [address, name] : stubs) {
    const auto* stub = find(result, address);
    ASSERT_NE(stub, nullptr) << std::hex << address;
    EXPECT_TRUE(stub->from_gap) << std::hex << address;
    EXPECT_EQ(stub->import_name, name) << std::hex << address;
    EXPECT_EQ(stub->name, name) << std::hex << address;
  }
  // A jump through a slot that is not an import is not a stub.
  EXPECT_EQ(find(result, 0x101c), nullptr);
}

TEST(GapStarts, ImportThunkRunIsNotSeededWhenGapStartsAreOff) {
  auto data = thunk_run_layout();
  donkey::AnalysisOptions off;
  off.gap_function_starts = false;
  auto analysis = donkey::analyze(thunk_run_image(data), data, off);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_EQ(find(analysis.value(), 0x1008), nullptr);
}
