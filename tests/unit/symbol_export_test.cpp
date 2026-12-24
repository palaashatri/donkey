#include "donkey/project/symbol_export.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace donkey {
namespace {

std::uint16_t read_u16_le(const std::vector<std::byte>& bytes, std::size_t off) {
  return static_cast<std::uint16_t>(
      static_cast<std::uint8_t>(bytes[off]) |
      (static_cast<std::uint16_t>(static_cast<std::uint8_t>(bytes[off + 1])) << 8U));
}

std::uint32_t read_u32_le(const std::vector<std::byte>& bytes, std::size_t off) {
  std::uint32_t value = 0;
  for (unsigned i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(static_cast<std::uint8_t>(bytes[off + i])) << (8U * i);
  }
  return value;
}

std::uint64_t read_u64_le(const std::vector<std::byte>& bytes, std::size_t off) {
  std::uint64_t value = 0;
  for (unsigned i = 0; i < 8; ++i) {
    value |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(bytes[off + i])) << (8U * i);
  }
  return value;
}

TEST(SymbolExport, EmitsValidDeterministicElf64WithRelativeOffsets) {
  std::vector<DebugSymbolInput> inputs = {
      {0x401100, 0x40, "helper_fn", "rename"},
      {0x401000, 0x20, "entry_fn", "symbol"},
      {0x3ff000, 0x10, "below_base", "analysis"},
      {0x401200, 0x10, "", "analysis"},
  };
  SymbolExportOptions opts;
  opts.base_address = 0x400000;
  opts.architecture = Architecture::X86_64;
  opts.producer = "donkey-test";

  auto first = export_elf64_symbols(inputs, opts);
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  auto second = export_elf64_symbols(inputs, opts);
  ASSERT_TRUE(second.has_value()) << second.diagnostic().message;

  EXPECT_EQ(first.value().elf_bytes, second.value().elf_bytes);
  EXPECT_EQ(first.value().skipped, 2U);
  ASSERT_EQ(first.value().exported.size(), 2U);
  EXPECT_EQ(first.value().exported[0].name, "entry_fn");
  EXPECT_EQ(first.value().exported[0].offset, 0x1000U);
  EXPECT_EQ(first.value().exported[0].provenance, "symbol");
  EXPECT_EQ(first.value().exported[1].name, "helper_fn");
  EXPECT_EQ(first.value().exported[1].offset, 0x1100U);
  EXPECT_EQ(first.value().exported[1].provenance, "rename");

  const auto& elf = first.value().elf_bytes;
  ASSERT_GE(elf.size(), 64U);
  EXPECT_EQ(static_cast<char>(elf[0]), 0x7f);
  EXPECT_EQ(static_cast<char>(elf[1]), 'E');
  EXPECT_EQ(static_cast<char>(elf[2]), 'L');
  EXPECT_EQ(static_cast<char>(elf[3]), 'F');
  EXPECT_EQ(static_cast<std::uint8_t>(elf[4]), 2U);  // ELFCLASS64
  EXPECT_EQ(static_cast<std::uint8_t>(elf[5]), 1U);  // ELFDATA2LSB
  EXPECT_EQ(read_u16_le(elf, 16), 1U);               // ET_REL
  EXPECT_EQ(read_u16_le(elf, 18), 62U);              // EM_X86_64
  EXPECT_EQ(read_u16_le(elf, 60), 6U);               // e_shnum
  EXPECT_EQ(read_u16_le(elf, 62), 4U);               // e_shstrndx

  const std::uint64_t shoff = read_u64_le(elf, 40);
  ASSERT_EQ(shoff + 6U * 64U, elf.size());

  // Check .symtab (index 2) and .strtab (index 3).
  const std::uint64_t symtab_off = read_u64_le(elf, shoff + 2U * 64U + 24U);
  const std::uint64_t symtab_size = read_u64_le(elf, shoff + 2U * 64U + 32U);
  const std::uint32_t symtab_info = read_u32_le(elf, shoff + 2U * 64U + 44U);
  EXPECT_EQ(symtab_size, 4U * 24U);  // NULL + .text section + 2 functions
  EXPECT_EQ(symtab_info, 2U);

  const std::uint64_t strtab_off = read_u64_le(elf, shoff + 3U * 64U + 24U);
  const std::uint32_t fn0_name_off = read_u32_le(elf, symtab_off + 2U * 24U);
  const std::uint64_t fn0_val = read_u64_le(elf, symtab_off + 2U * 24U + 8U);
  const std::uint64_t fn0_size = read_u64_le(elf, symtab_off + 2U * 24U + 16U);
  EXPECT_EQ(fn0_val, 0x1000U);
  EXPECT_EQ(fn0_size, 0x20U);
  std::string fn0_name;
  for (std::size_t i = strtab_off + fn0_name_off; i < elf.size() && elf[i] != std::byte{0}; ++i) {
    fn0_name.push_back(static_cast<char>(elf[i]));
  }
  EXPECT_EQ(fn0_name, "entry_fn");
}

TEST(SymbolExport, RejectsExcessiveSymbolCount) {
  std::vector<DebugSymbolInput> inputs(3, {0x1000, 4, "fn", "analysis"});
  SymbolExportOptions opts;
  opts.max_symbols = 2;
  auto res = export_elf64_symbols(inputs, opts);
  ASSERT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "symbol_export.too_many_symbols");
}

TEST(SymbolExport, Rejects32BitAndUnknownArchitecturesAndOverflowingZeroSizeSymbol) {
  std::vector<DebugSymbolInput> inputs = {{0x1000, 4, "fn", "analysis"}};
  for (Architecture arch : {Architecture::X86, Architecture::Arm, Architecture::Mips32,
                            Architecture::Ppc32, Architecture::Unknown}) {
    SymbolExportOptions opts;
    opts.architecture = arch;
    auto res = export_elf64_symbols(inputs, opts);
    EXPECT_FALSE(res.has_value());
    EXPECT_EQ(res.status(), Status::Unsupported);
  }

  SymbolExportOptions zero_base;
  zero_base.base_address = 0;
  std::vector<DebugSymbolInput> edge = {
      {std::numeric_limits<std::uint64_t>::max(), 0, "edge", "a"}};
  auto res = export_elf64_symbols(edge, zero_base);
  ASSERT_TRUE(res.has_value());
  EXPECT_EQ(res.value().skipped, 1U);
  EXPECT_TRUE(res.value().exported.empty());
}

}  // namespace
}  // namespace donkey
