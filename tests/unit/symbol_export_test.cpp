#include "donkey/project/symbol_export.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/image.h"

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

TEST(SymbolExport, EmitsValidDeterministicElf32WithRelativeOffsets) {
  std::vector<DebugSymbolInput> inputs = {
      {0x08049100, 0x40, "helper_fn", "rename"},
      {0x08049000, 0x20, "entry_fn", "symbol"},
      {0x08047000, 0x10, "below_base", "analysis"},
      {0x08049200, 0x10, "", "analysis"},
  };
  SymbolExportOptions opts;
  opts.base_address = 0x08048000;
  opts.architecture = Architecture::X86;
  opts.producer = "donkey-test";

  auto first = export_elf32_symbols(inputs, opts);
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  auto second = export_elf32_symbols(inputs, opts);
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
  ASSERT_GE(elf.size(), 52U);
  EXPECT_EQ(static_cast<char>(elf.at(0)), 0x7f);
  EXPECT_EQ(static_cast<char>(elf.at(1)), 'E');
  EXPECT_EQ(static_cast<char>(elf.at(2)), 'L');
  EXPECT_EQ(static_cast<char>(elf.at(3)), 'F');
  EXPECT_EQ(static_cast<std::uint8_t>(elf.at(4)), 1U);  // ELFCLASS32
  EXPECT_EQ(static_cast<std::uint8_t>(elf.at(5)), 1U);  // ELFDATA2LSB
  EXPECT_EQ(read_u16_le(elf, 16), 1U);                  // ET_REL
  EXPECT_EQ(read_u16_le(elf, 18), 3U);                  // EM_386
  EXPECT_EQ(read_u16_le(elf, 40), 52U);                 // e_ehsize
  EXPECT_EQ(read_u16_le(elf, 42), 0U);                  // e_phentsize
  EXPECT_EQ(read_u16_le(elf, 46), 40U);                 // e_shentsize
  EXPECT_EQ(read_u16_le(elf, 48), 6U);                  // e_shnum
  EXPECT_EQ(read_u16_le(elf, 50), 4U);                  // e_shstrndx

  const std::uint32_t shoff = read_u32_le(elf, 32);
  ASSERT_EQ(static_cast<std::size_t>(shoff) + 6U * 40U, elf.size());

  // Check .symtab (index 2) and .strtab (index 3).
  const std::uint32_t symtab_off = read_u32_le(elf, shoff + 2U * 40U + 16U);
  const std::uint32_t symtab_size = read_u32_le(elf, shoff + 2U * 40U + 20U);
  const std::uint32_t symtab_info = read_u32_le(elf, shoff + 2U * 40U + 28U);
  EXPECT_EQ(symtab_size, 4U * 16U);  // NULL + .text section + 2 functions
  EXPECT_EQ(symtab_info, 2U);

  const std::uint32_t strtab_off = read_u32_le(elf, shoff + 3U * 40U + 16U);
  const std::uint32_t fn0_name_off = read_u32_le(elf, symtab_off + 2U * 16U);
  const std::uint32_t fn0_val = read_u32_le(elf, symtab_off + 2U * 16U + 4U);
  const std::uint32_t fn0_size = read_u32_le(elf, symtab_off + 2U * 16U + 8U);
  EXPECT_EQ(fn0_val, 0x1000U);
  EXPECT_EQ(fn0_size, 0x20U);
  std::string fn0_name;
  for (std::size_t i = static_cast<std::size_t>(strtab_off) + fn0_name_off;
       i < elf.size() && elf.at(i) != std::byte{0}; ++i) {
    fn0_name.push_back(static_cast<char>(elf.at(i)));
  }
  EXPECT_EQ(fn0_name, "entry_fn");

  // Round-trip through Donkey's own bounded ELF parser.
  auto parsed = parse_binary(elf, "exported-elf32.o");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().format, BinaryFormat::Elf);
  EXPECT_EQ(parsed.value().bits, 32U);
  EXPECT_EQ(parsed.value().architecture, Architecture::X86);
  bool found_entry = false;
  bool found_helper = false;
  for (const Symbol& sym : parsed.value().symbols) {
    if (sym.name == "entry_fn" && sym.address == 0x1000U && sym.size == 0x20U) {
      found_entry = true;
    }
    if (sym.name == "helper_fn" && sym.address == 0x1100U && sym.size == 0x40U) {
      found_helper = true;
    }
  }
  EXPECT_TRUE(found_entry);
  EXPECT_TRUE(found_helper);
}

TEST(SymbolExport, SupportsAllElf32ArchitecturesAndRejects64BitAnd32BitOverflow) {
  std::vector<DebugSymbolInput> inputs = {{0x1000, 4, "fn", "analysis"}};
  const std::pair<Architecture, std::uint16_t> expected[] = {
      {Architecture::X86, 3U},
      {Architecture::Arm, 40U},
      {Architecture::Mips32, 8U},
      {Architecture::Ppc32, 20U},
  };
  for (const auto& [arch, machine] : expected) {
    SymbolExportOptions opts;
    opts.architecture = arch;
    auto res = export_elf32_symbols(inputs, opts);
    ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
    EXPECT_EQ(read_u16_le(res.value().elf_bytes, 18), machine);
  }

  for (Architecture arch : {Architecture::X86_64, Architecture::AArch64, Architecture::RiscV64,
                            Architecture::Mips64, Architecture::Ppc64, Architecture::Unknown}) {
    SymbolExportOptions opts;
    opts.architecture = arch;
    auto res = export_elf32_symbols(inputs, opts);
    EXPECT_FALSE(res.has_value());
    EXPECT_EQ(res.status(), Status::Unsupported);
    EXPECT_EQ(res.diagnostic().code, "symbol_export.unsupported_architecture");
  }

  SymbolExportOptions limit_opts;
  limit_opts.architecture = Architecture::X86;
  limit_opts.max_symbols = 2;
  std::vector<DebugSymbolInput> too_many(3, {0x1000, 4, "fn", "analysis"});
  auto capped = export_elf32_symbols(too_many, limit_opts);
  ASSERT_FALSE(capped.has_value());
  EXPECT_EQ(capped.diagnostic().code, "symbol_export.too_many_symbols");

  SymbolExportOptions zero_base;
  zero_base.base_address = 0;
  zero_base.architecture = Architecture::X86;
  constexpr std::uint64_t kMaxU32 = std::numeric_limits<std::uint32_t>::max();
  std::vector<DebugSymbolInput> edge = {
      {kMaxU32 + 1ULL, 4, "offset_over_u32", "a"},
      {0x1000, kMaxU32 + 1ULL, "size_over_u32", "a"},
      {kMaxU32, 0, "end_over_u32", "a"},
      {0x2000, 8, "fits", "rename"},
  };
  auto res = export_elf32_symbols(edge, zero_base);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_EQ(res.value().skipped, 3U);
  ASSERT_EQ(res.value().exported.size(), 1U);
  EXPECT_EQ(res.value().exported[0].name, "fits");
}

TEST(SymbolExport, Elf32BreaksSortTiesBySizeDeterministically) {
  SymbolExportOptions opts;
  opts.base_address = 0x08048000;
  opts.architecture = Architecture::X86;
  const std::vector<DebugSymbolInput> order_a = {
      {0x08049000, 0x40, "same_fn", "rename"},
      {0x08049000, 0x20, "same_fn", "rename"},
  };
  const std::vector<DebugSymbolInput> order_b = {
      {0x08049000, 0x20, "same_fn", "rename"},
      {0x08049000, 0x40, "same_fn", "rename"},
  };
  auto res_a = export_elf32_symbols(order_a, opts);
  auto res_b = export_elf32_symbols(order_b, opts);
  ASSERT_TRUE(res_a.has_value()) << res_a.diagnostic().message;
  ASSERT_TRUE(res_b.has_value()) << res_b.diagnostic().message;
  EXPECT_EQ(res_a.value().elf_bytes, res_b.value().elf_bytes);
  ASSERT_EQ(res_a.value().exported.size(), 2U);
  EXPECT_EQ(res_a.value().exported[0].size, 0x20U);
  EXPECT_EQ(res_a.value().exported[1].size, 0x40U);
}

}  // namespace
}  // namespace donkey
