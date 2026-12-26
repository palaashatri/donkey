// G24-T2: function starts from code addresses stored in data (Function::from_data_pointer),
// on synthetic x86-64 images: a raw pointer table, ELF relative relocations and PE base
// relocations.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/code_pointers.h"
#include "donkey/binary/image.h"

namespace {

void put(std::vector<std::byte>& data, std::size_t at, std::initializer_list<unsigned> bytes) {
  for (const unsigned byte : bytes) {
    data[at++] = static_cast<std::byte>(byte);
  }
}

void put16(std::vector<std::byte>& data, std::size_t at, std::uint16_t value) {
  for (std::size_t i = 0; i < 2; ++i) {
    data[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xffU);
  }
}

void put32(std::vector<std::byte>& data, std::size_t at, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    data[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xffU);
  }
}

void put64(std::vector<std::byte>& data, std::size_t at, std::uint64_t value) {
  for (std::size_t i = 0; i < 8; ++i) {
    data[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xffU);
  }
}

donkey::Section section(const char* name, std::uint64_t address, std::uint64_t offset,
                        std::uint64_t size, bool executable) {
  donkey::Section out;
  out.name = name;
  out.address = address;
  out.file_offset = offset;
  out.file_size = size;
  out.virtual_size = size;
  out.executable = executable;
  out.readable = true;
  out.has_file_data = true;
  return out;
}

struct Fixture {
  donkey::BinaryImage image;
  std::vector<std::byte> data;
};

// ELF x86-64: .text at 0x1000 (file 0), .data at `data_address` (file `data_offset`), .rela.dyn
// at 0x3000 (file 0x2000).
Fixture make_elf(std::size_t text_size, std::size_t data_size, std::size_t rela_entries,
                 std::uint64_t data_address = 0x2000, std::size_t data_offset = 0x1000) {
  Fixture out;
  const std::size_t end =
      std::max<std::size_t>(data_offset + data_size, 0x2000 + rela_entries * 24);
  out.data.assign(end, std::byte{0});
  out.image.format = donkey::BinaryFormat::Elf;
  out.image.architecture = donkey::Architecture::X86_64;
  out.image.bits = 64;
  out.image.entry_point = 0x1000;
  out.image.file_size = out.data.size();
  out.image.sections.push_back(section(".text", 0x1000, 0, text_size, true));
  if (data_size != 0) {
    out.image.sections.push_back(section(".data", data_address, data_offset, data_size, false));
  }
  if (rela_entries != 0) {
    out.image.sections.push_back(section(".rela.dyn", 0x3000, 0x2000, rela_entries * 24, false));
  }
  return out;
}

// 0x1000: ret (the entry). 0x1010: mov eax, 1; ret (0x1010-0x1015), so 0x1012 is inside an
// instruction. Everything else is nop padding.
void code(std::vector<std::byte>& data) {
  std::fill(data.begin(), data.begin() + 0x20, std::byte{0x90});
  data[0] = std::byte{0xc3};
  put(data, 0x10, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
}

const donkey::Function* find(const donkey::AnalysisResult& result, std::uint64_t address) {
  const auto found = std::find_if(result.functions.begin(), result.functions.end(),
                                  [&](const donkey::Function& f) { return f.address == address; });
  return found == result.functions.end() ? nullptr : &*found;
}

TEST(DataPointers, RawPointerTableSeedsOnlyInstructionBoundaries) {
  Fixture fixture = make_elf(0x20, 0x20, 0);
  code(fixture.data);
  put64(fixture.data, 0x1000, 0x1010);  // an instruction boundary, in no function: seeded
  put64(fixture.data, 0x1008, 0x1012);  // inside `mov eax, 1`: rejected
  put64(fixture.data, 0x1010, 0x2000);  // an address in data, not code: rejected
  put64(fixture.data, 0x1018, ~std::uint64_t{0});  // not mapped: rejected
  auto analysis = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::AnalysisResult& result = analysis.value();
  const donkey::Function* seeded = find(result, 0x1010);
  ASSERT_NE(seeded, nullptr);
  EXPECT_TRUE(seeded->from_data_pointer);
  EXPECT_FALSE(seeded->from_gap);
  EXPECT_EQ(seeded->data_pointer_evidence.rfind("word at 0x", 0), 0);
  EXPECT_EQ(find(result, 0x1012), nullptr);
  EXPECT_EQ(find(result, 0x2000), nullptr);
}

TEST(DataPointers, ElfRelativeRelocationNamesACodeAddress) {
  Fixture fixture = make_elf(0x20, 0x10, 2);
  code(fixture.data);
  // .rela.dyn entry 0: place 0x2000, R_X86_64_RELATIVE, addend 0x1010.
  put64(fixture.data, 0x2000, 0x2000);
  put64(fixture.data, 0x2008, 8);
  put64(fixture.data, 0x2010, 0x1010);
  // entry 1: place 0x2008, addend 0x1012 (inside an instruction): rejected.
  put64(fixture.data, 0x2018, 0x2008);
  put64(fixture.data, 0x2020, 8);
  put64(fixture.data, 0x2028, 0x1012);
  auto analysis = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::AnalysisResult& result = analysis.value();
  const donkey::Function* seeded = find(result, 0x1010);
  ASSERT_NE(seeded, nullptr);
  EXPECT_TRUE(seeded->from_data_pointer);
  EXPECT_EQ(seeded->data_pointer_evidence, "relocation at 0x2000");
  EXPECT_EQ(find(result, 0x1012), nullptr);
}

TEST(DataPointers, ARelocationIsStrongerEvidenceThanAWord) {
  Fixture fixture = make_elf(0x20, 0x10, 1);
  code(fixture.data);
  put64(fixture.data, 0x1000, 0x1010);  // a raw word names it first
  put64(fixture.data, 0x2000, 0x2008);
  put64(fixture.data, 0x2008, 8);
  put64(fixture.data, 0x2010, 0x1010);  // the relocation names it too
  auto analysis = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::Function* seeded = find(analysis.value(), 0x1010);
  ASSERT_NE(seeded, nullptr);
  EXPECT_EQ(seeded->data_pointer_evidence, "relocation at 0x2008");
}

TEST(DataPointers, PeBaseRelocationNamesACodeAddress) {
  constexpr std::uint64_t kBase = 0x140000000;
  Fixture fixture;
  fixture.data.assign(0x220, std::byte{0});
  donkey::BinaryImage& image = fixture.image;
  image.format = donkey::BinaryFormat::Pe;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.image_base = kBase;
  image.entry_point = kBase + 0x1000;
  image.file_size = fixture.data.size();
  image.sections.push_back(section(".text", kBase + 0x1000, 0, 0x20, true));
  image.sections.push_back(section(".data", kBase + 0x2000, 0x100, 0x10, false));
  image.sections.push_back(section(".reloc", kBase + 0x3000, 0x200, 0x10, false));
  code(fixture.data);
  put64(fixture.data, 0x100, kBase + 0x1010);  // place kBase + 0x2000
  put64(fixture.data, 0x108, kBase + 0x1012);  // place kBase + 0x2008: inside an instruction
  // A block for page RVA 0x2000 with two DIR64 entries.
  put32(fixture.data, 0x200, 0x2000);
  put32(fixture.data, 0x204, 12);
  put16(fixture.data, 0x208, static_cast<std::uint16_t>((10U << 12U) | 0U));
  put16(fixture.data, 0x20a, static_cast<std::uint16_t>((10U << 12U) | 8U));
  auto analysis = donkey::analyze(image, fixture.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::AnalysisResult& result = analysis.value();
  const donkey::Function* seeded = find(result, kBase + 0x1010);
  ASSERT_NE(seeded, nullptr);
  EXPECT_TRUE(seeded->from_data_pointer);
  EXPECT_EQ(seeded->data_pointer_evidence, "relocation at 0x140002000");
  EXPECT_EQ(find(result, kBase + 0x1012), nullptr);
}

TEST(DataPointers, APointerIntoAKnownFunctionDoesNotSplitIt) {
  Fixture fixture = make_elf(0x20, 0x10, 1);
  put(fixture.data, 0, {0x90, 0x90, 0xc3});  // 0x1000: nop; nop; ret
  put64(fixture.data, 0x1000, 0x1001);       // a word into the function
  put64(fixture.data, 0x2000, 0x2000);
  put64(fixture.data, 0x2008, 8);
  put64(fixture.data, 0x2010, 0x1001);  // and a relocation into it
  auto analysis = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::AnalysisResult& result = analysis.value();
  EXPECT_EQ(find(result, 0x1001), nullptr);
  const donkey::Function* entry = find(result, 0x1000);
  ASSERT_NE(entry, nullptr);
  EXPECT_EQ(entry->end_address, 0x1003u);
}

TEST(DataPointers, NoSeedsWhenDisabled) {
  Fixture fixture = make_elf(0x20, 0x10, 0);
  code(fixture.data);
  put64(fixture.data, 0x1000, 0x1010);
  donkey::AnalysisOptions options;
  options.data_pointer_function_starts = false;
  auto analysis = donkey::analyze(fixture.image, fixture.data, options);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  EXPECT_EQ(find(analysis.value(), 0x1010), nullptr);
}

TEST(DataPointers, TheReaderCapKeepsAPrefix) {
  Fixture fixture = make_elf(0x20, 0x20, 0);
  code(fixture.data);
  put64(fixture.data, 0x1000, 0x1010);
  put64(fixture.data, 0x1008, 0x1015);
  put64(fixture.data, 0x1010, 0x1000);
  const donkey::CodePointerScan scan = donkey::read_code_pointers(fixture.image, fixture.data, 2);
  EXPECT_TRUE(scan.capped);
  ASSERT_EQ(scan.pointers.size(), 2U);
  EXPECT_EQ(scan.pointers[0].address, 0x1010U);
  EXPECT_EQ(scan.pointers[1].address, 0x1015U);
  EXPECT_EQ(scan.pointers[0].source, donkey::CodePointerSource::Word);
}

TEST(DataPointers, TheAnalysisCapStopsWithADiagnostic) {
  // 4098 `ret`s: the entry at 0x1000 covers the first, and 4097 more are uncovered starts.
  constexpr std::size_t kRets = 4098;
  Fixture fixture = make_elf(kRets, 4097 * 8, 0, 0x10000, 0x2000);
  std::fill(fixture.data.begin(), fixture.data.begin() + static_cast<std::ptrdiff_t>(kRets),
            std::byte{0xc3});
  for (std::size_t i = 0; i < 4097; ++i) {
    put64(fixture.data, 0x2000 + i * 8, 0x1001 + i);
  }
  auto analysis = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  const donkey::AnalysisResult& result = analysis.value();
  EXPECT_TRUE(result.partial);
  EXPECT_TRUE(std::any_of(result.diagnostics.begin(), result.diagnostics.end(),
                          [](const donkey::Diagnostic& diagnostic) {
                            return diagnostic.code == "analysis.data_pointer_limit";
                          }));
  EXPECT_EQ(result.functions.size(), 4097U);  // the entry and the capped 4096
  EXPECT_NE(find(result, 0x1001), nullptr);
  EXPECT_EQ(find(result, 0x1001 + 4096), nullptr);  // the first one past the cap
}

TEST(DataPointers, OverflowingSectionAndRelocBoundsDoNotCrashOrWrap) {
  Fixture fixture;
  fixture.data.assign(0x40, std::byte{0});
  fixture.image.format = donkey::BinaryFormat::Elf;
  fixture.image.architecture = donkey::Architecture::X86_64;
  fixture.image.bits = 64;
  fixture.image.sections.push_back(section(".text", 0x1000, 0x0, 0x10, true));
  // .data sits 4 bytes below UINT64_MAX with 16 bytes, so the second word wraps past 0.
  fixture.image.sections.push_back(section(".data", ~std::uint64_t{0} - 3U, 0x10, 16, false));
  put64(fixture.data, 0x10, 0x1000);
  put64(fixture.data, 0x18, 0x1004);
  const auto elf_scan = donkey::read_code_pointers(fixture.image, fixture.data, 16);
  EXPECT_EQ(elf_scan.pointers.size(), 1U);
  EXPECT_EQ(elf_scan.pointers.at(0).place, ~std::uint64_t{0} - 3U);

  // PE .reloc with overflowing block size is flagged unreadable without reading out of bounds.
  Fixture pe;
  pe.data.assign(0x20, std::byte{0});
  pe.image.format = donkey::BinaryFormat::Pe;
  pe.image.architecture = donkey::Architecture::X86_64;
  pe.image.bits = 64;
  pe.image.image_base = 0x140000000;
  pe.image.sections.push_back(section(".reloc", 0x140002000, 0x0, 0x10, false));
  put32(pe.data, 0, 0x1000);
  put32(pe.data, 4, 0xFFFFFFFFU);
  const auto pe_scan = donkey::read_code_pointers(pe.image, pe.data, 16);
  EXPECT_TRUE(pe_scan.unreadable);
}

}  // namespace
