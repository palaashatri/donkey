#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/binary/relocate.h"

namespace {

std::string fixture_path() {
  return std::string(DONKEY_FIXTURE_DIR) + "/objects/reloc-x86_64.o";
}

const donkey::Section* section_named(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Section& section : image.sections) {
    if (section.name == name) {
      return &section;
    }
  }
  return nullptr;
}

const donkey::Symbol* symbol_named(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.name == name && !symbol.imported) {
      return &symbol;
    }
  }
  return nullptr;
}

/// The byte offset in the analysed bytes of a laid-out address, or nullopt when no
/// section with file data holds it.
bool offset_of(const donkey::BinaryImage& image, std::uint64_t address, std::uint64_t& offset) {
  for (const donkey::Section& section : image.sections) {
    if (!section.has_file_data || address < section.address ||
        address - section.address >= section.file_size) {
      continue;
    }
    offset = section.file_offset + (address - section.address);
    return true;
  }
  return false;
}

std::uint64_t little_endian(std::span<const std::byte> bytes, std::uint64_t offset,
                            unsigned width) {
  std::uint64_t value = 0;
  for (unsigned i = 0; i < width; ++i) {
    value |= static_cast<std::uint64_t>(std::to_integer<unsigned>(bytes[offset + i])) << (8U * i);
  }
  return value;
}

}  // namespace

TEST(Relocate, LaysOutTheAllocatedSectionsAndTheSymbols) {
  auto loaded = donkey::load_binary(fixture_path());
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const donkey::BinaryImage& image = loaded.value().image;
  EXPECT_EQ(image.format, donkey::BinaryFormat::Elf);

  const donkey::Section* text = section_named(image, ".text");
  ASSERT_NE(text, nullptr);
  EXPECT_TRUE(text->executable);
  EXPECT_GE(text->address, 0x1000U);  // laid out from the object base, never at zero

  const donkey::Section* data = section_named(image, ".data");
  ASSERT_NE(data, nullptr);
  EXPECT_GT(data->address, text->address);

  const donkey::Symbol* call = symbol_named(image, "call_global");
  ASSERT_NE(call, nullptr);
  EXPECT_GE(call->address, text->address);
  EXPECT_LT(call->address, text->address + text->virtual_size);
  EXPECT_GT(call->size, 0U);

  const donkey::Symbol* value = symbol_named(image, "value");
  ASSERT_NE(value, nullptr);
  EXPECT_GE(value->address, data->address);
  EXPECT_LT(value->address, data->address + data->virtual_size);
}

TEST(Relocate, AbsoluteDataRelocationHoldsTheTargetAddress) {
  auto loaded = donkey::load_binary(fixture_path());
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const donkey::BinaryImage& image = loaded.value().image;
  const donkey::Symbol* pointer = symbol_named(image, "pointer");
  const donkey::Symbol* value = symbol_named(image, "value");
  ASSERT_NE(pointer, nullptr);
  ASSERT_NE(value, nullptr);

  // int *pointer = &value; is an R_X86_64_64 relocation: the 8 bytes hold value's address.
  std::uint64_t offset = 0;
  ASSERT_TRUE(offset_of(image, pointer->address, offset));
  EXPECT_EQ(little_endian(loaded.value().data.span(), offset, 8), value->address);
}

TEST(Relocate, CallToAGlobalFunctionReachesItsAddress) {
  auto loaded = donkey::load_binary(fixture_path());
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const donkey::BinaryImage& image = loaded.value().image;
  const donkey::Symbol* caller = symbol_named(image, "call_global");
  const donkey::Symbol* callee = symbol_named(image, "global_helper");
  ASSERT_NE(caller, nullptr);
  ASSERT_NE(callee, nullptr);

  // A call (E8 rel32) inside call_global whose displacement lands on global_helper.
  bool reached = false;
  for (std::uint64_t site = caller->address; site + 5 <= caller->address + caller->size; ++site) {
    std::uint64_t offset = 0;
    if (!offset_of(image, site, offset) ||
        std::to_integer<unsigned>(loaded.value().data.span()[offset]) != 0xE8U) {
      continue;
    }
    const auto displacement =
        static_cast<std::int32_t>(little_endian(loaded.value().data.span(), offset + 1, 4));
    const auto target =
        static_cast<std::int64_t>(site) + 5 + static_cast<std::int64_t>(displacement);
    if (target == static_cast<std::int64_t>(callee->address)) {
      reached = true;
      break;
    }
  }
  EXPECT_TRUE(reached) << "no call in call_global reaches global_helper";
}

TEST(Relocate, UndefinedCalleeIsReportedAndTheObjectStillLoads) {
  auto loaded = donkey::load_binary(fixture_path());
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const donkey::BinaryImage& image = loaded.value().image;
  EXPECT_TRUE(image.partial);

  bool reported = false;
  for (const donkey::Diagnostic& diagnostic : image.diagnostics) {
    // The .eh_frame PC32 relocations are applied, so only the external call is reported.
    EXPECT_NE(diagnostic.code, "elf.relocation_type") << diagnostic.message;
    if (diagnostic.code == "elf.relocation_unresolved" &&
        diagnostic.message.find("external_function") != std::string::npos) {
      reported = true;
    }
  }
  EXPECT_TRUE(reported);
}

TEST(Relocate, HugeSectionAlignmentRefusesWithLayoutOverflow) {
  auto put16 = [](std::vector<std::byte>& buf, std::size_t at, std::uint16_t v) {
    for (std::size_t i = 0; i < 2; ++i) {
      buf[at + i] = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  auto put32 = [](std::vector<std::byte>& buf, std::size_t at, std::uint32_t v) {
    for (std::size_t i = 0; i < 4; ++i) {
      buf[at + i] = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };
  auto put64 = [](std::vector<std::byte>& buf, std::size_t at, std::uint64_t v) {
    for (std::size_t i = 0; i < 8; ++i) {
      buf[at + i] = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
    }
  };

  // Minimal 64-bit LE ET_REL x86-64 ELF: ehdr (64) + 2 shdrs (128) + .text (4).
  std::vector<std::byte> elf(256, std::byte{0});
  elf[0] = std::byte{0x7F};
  elf[1] = std::byte{'E'};
  elf[2] = std::byte{'L'};
  elf[3] = std::byte{'F'};
  elf[4] = std::byte{2};  // ELFCLASS64
  elf[5] = std::byte{1};  // ELFDATA2LSB
  elf[6] = std::byte{1};  // EV_CURRENT
  put16(elf, 16, 1);      // ET_REL
  put16(elf, 18, 62);     // EM_X86_64
  put64(elf, 40, 64);     // e_shoff
  put16(elf, 58, 64);     // e_shentsize
  put16(elf, 60, 2);      // e_shnum

  // Section 1 (.text): SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, overflowing sh_addralign.
  constexpr std::size_t kSh1 = 64 + 64;
  put32(elf, kSh1 + 4, 1);                   // SHT_PROGBITS
  put64(elf, kSh1 + 8, 0x6);                 // SHF_ALLOC | SHF_EXECINSTR
  put64(elf, kSh1 + 24, 192);                // sh_offset
  put64(elf, kSh1 + 32, 4);                  // sh_size
  put64(elf, kSh1 + 48, ~std::uint64_t{0});  // sh_addralign

  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  donkey::Section null_sec;
  null_sec.id = donkey::SectionId{1};
  donkey::Section text_sec;
  text_sec.id = donkey::SectionId{2};
  text_sec.name = ".text";
  text_sec.executable = true;
  text_sec.has_file_data = true;
  text_sec.file_offset = 192;
  text_sec.file_size = 4;
  text_sec.virtual_size = 4;
  image.sections.push_back(null_sec);
  image.sections.push_back(text_sec);

  const auto linked = donkey::link_relocatable_object(elf, image);
  ASSERT_FALSE(linked.has_value());
  EXPECT_EQ(linked.diagnostic().code, "elf.layout_overflow");
}
