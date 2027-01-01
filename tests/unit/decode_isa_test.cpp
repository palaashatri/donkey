#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/decode/decode.h"

// The A32, RV64GC, MIPS32 and PPC32 decoders (G13), checked against llvm-objdump
// (tests/fixtures/isa/PROVENANCE.md). The listings are the addresses and lengths llvm-objdump gives
// for every instruction of each image.

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/isa/" + name;
}

struct Listed {
  std::uint64_t address = 0;
  std::uint64_t length = 0;
};

std::vector<Listed> read_listing(const std::string& name) {
  std::ifstream file(fixture(name + ".objdump-lengths.txt"));
  std::vector<Listed> out;
  std::string address;
  std::uint64_t length = 0;
  while (file >> address >> length) {
    out.push_back(Listed{std::stoull(address, nullptr, 16), length});
  }
  return out;
}

donkey::LoadedBinary load(const std::string& name) {
  auto loaded = donkey::load_binary(fixture(name + ".elf"));
  EXPECT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  return loaded.has_value() ? std::move(loaded.value()) : donkey::LoadedBinary{};
}

// Decodes the image's .text section from its first byte, the way the analysis does, in the image's
// own byte order.
donkey::DecodeStream decode_text(const donkey::LoadedBinary& loaded, donkey::Architecture arch) {
  const donkey::Section* text = nullptr;
  for (const donkey::Section& section : loaded.image.sections) {
    if (section.name == ".text") {
      text = &section;
    }
  }
  EXPECT_NE(text, nullptr);
  if (text == nullptr) {
    return {};
  }
  auto decoder = donkey::Decoder::create(arch, loaded.image.endian);
  EXPECT_TRUE(decoder.has_value()) << decoder.diagnostic().code;
  if (!decoder.has_value()) {
    return {};
  }
  const auto bytes = loaded.data.span().subspan(static_cast<std::size_t>(text->file_offset),
                                                static_cast<std::size_t>(text->file_size));
  auto stream = decoder.value().decode(bytes, text->address, 100'000);
  EXPECT_TRUE(stream.has_value()) << stream.diagnostic().code;
  return stream.has_value() ? stream.value() : donkey::DecodeStream{};
}

const donkey::Instruction* at(const donkey::DecodeStream& stream, std::uint64_t address) {
  for (const donkey::Instruction& instruction : stream.instructions) {
    if (instruction.address == address) {
      return &instruction;
    }
  }
  return nullptr;
}

void expect_listing_matches(const donkey::DecodeStream& stream,
                            const std::vector<Listed>& listing) {
  ASSERT_EQ(stream.instructions.size(), listing.size());
  for (std::size_t i = 0; i < listing.size(); ++i) {
    EXPECT_EQ(stream.instructions[i].address, listing[i].address) << "instruction " << i;
    EXPECT_EQ(stream.instructions[i].length, listing[i].length)
        << "at " << std::hex << listing[i].address;
  }
}

}  // namespace

TEST(DecodeIsa, ArmA32MatchesTheListingOfEveryInstruction) {
  const auto loaded = load("arm-a32");
  EXPECT_EQ(loaded.image.architecture, donkey::Architecture::Arm);
  expect_listing_matches(decode_text(loaded, donkey::Architecture::Arm), read_listing("arm-a32"));
}

TEST(DecodeIsa, RiscV64MatchesTheListingOfEveryInstruction) {
  const auto loaded = load("riscv64");
  EXPECT_EQ(loaded.image.architecture, donkey::Architecture::RiscV64);
  expect_listing_matches(decode_text(loaded, donkey::Architecture::RiscV64),
                         read_listing("riscv64"));
}

// A32 conditions: `blt` and `bhi` are conditional branches with their absolute targets, and the
// suffix is read whole, so `lt` is a condition and not a link bit.
TEST(DecodeIsa, ArmA32ConditionalBranchesAreConditionalWithTheirTargets) {
  const auto loaded = load("arm-a32");
  const auto stream = decode_text(loaded, donkey::Architecture::Arm);
  const donkey::Instruction* blt = at(stream, 0x20150);
  ASSERT_NE(blt, nullptr);
  EXPECT_EQ(blt->mnemonic, "blt");
  EXPECT_EQ(blt->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(blt->direct_target, std::optional<std::uint64_t>(0x20170));
  const donkey::Instruction* bhi = at(stream, 0x20130);
  ASSERT_NE(bhi, nullptr);
  EXPECT_EQ(bhi->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(bhi->direct_target, std::optional<std::uint64_t>(0x2011c));
}

// RISC-V branch immediates are offsets from the instruction: a self-jump's target is its own
// address. `jalr` takes its immediate from a register, so it has no direct target.
TEST(DecodeIsa, RiscV64BranchTargetsAreAbsoluteAndJalrHasNone) {
  const auto loaded = load("riscv64");
  const auto stream = decode_text(loaded, donkey::Architecture::RiscV64);
  const donkey::Instruction* spin = at(stream, 0x111e4);
  ASSERT_NE(spin, nullptr);
  EXPECT_EQ(spin->classification, donkey::InstructionClass::Jump);
  EXPECT_EQ(spin->direct_target, std::optional<std::uint64_t>(0x111e4));
  const donkey::Instruction* bltu = at(stream, 0x1116e);
  ASSERT_NE(bltu, nullptr);
  EXPECT_EQ(bltu->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(bltu->direct_target, std::optional<std::uint64_t>(0x11166));
  for (const donkey::Instruction& instruction : stream.instructions) {
    if (instruction.mnemonic == "jalr" || instruction.mnemonic == "c.jr" ||
        instruction.mnemonic == "c.jalr") {
      EXPECT_FALSE(instruction.direct_target.has_value()) << std::hex << instruction.address;
    }
  }
}

// Big-endian A32 and RISC-V are not decoded, and the decoder says so rather than reading the bytes
// backwards.
TEST(DecodeIsa, BigEndianArmAndRiscVAreRefusedByName) {
  auto arm = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Big);
  ASSERT_FALSE(arm.has_value());
  EXPECT_EQ(arm.diagnostic().code, "decode.big_endian_arm");
  auto riscv = donkey::Decoder::create(donkey::Architecture::RiscV64, donkey::Endian::Big);
  ASSERT_FALSE(riscv.has_value());
  EXPECT_EQ(riscv.diagnostic().code, "decode.big_endian_riscv");
  auto thumb = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Big,
                                       donkey::ArmMode::Thumb);
  ASSERT_FALSE(thumb.has_value());
  EXPECT_EQ(thumb.diagnostic().code, "decode.big_endian_arm");
}

// MIPS32 in both byte orders. The branch delay slots are decoded as ordinary instructions, because
// the decoder does not model them, so the lengths and addresses still match llvm-objdump.
TEST(DecodeIsa, MipsLittleEndianMatchesTheListingOfEveryInstruction) {
  const auto loaded = load("mips32el");
  EXPECT_EQ(loaded.image.architecture, donkey::Architecture::Mips32);
  EXPECT_EQ(loaded.image.endian, donkey::Endian::Little);
  expect_listing_matches(decode_text(loaded, donkey::Architecture::Mips32),
                         read_listing("mips32el"));
}

TEST(DecodeIsa, MipsBigEndianMatchesTheListingOfEveryInstruction) {
  const auto loaded = load("mips32be");
  EXPECT_EQ(loaded.image.architecture, donkey::Architecture::Mips32);
  EXPECT_EQ(loaded.image.endian, donkey::Endian::Big);
  expect_listing_matches(decode_text(loaded, donkey::Architecture::Mips32),
                         read_listing("mips32be"));
}

// PowerPC32 in both byte orders.
TEST(DecodeIsa, PowerPc32BigEndianMatchesTheListingOfEveryInstruction) {
  const auto loaded = load("ppc32");
  EXPECT_EQ(loaded.image.architecture, donkey::Architecture::Ppc32);
  EXPECT_EQ(loaded.image.endian, donkey::Endian::Big);
  expect_listing_matches(decode_text(loaded, donkey::Architecture::Ppc32), read_listing("ppc32"));
}

TEST(DecodeIsa, PowerPc32LittleEndianMatchesTheListingOfEveryInstruction) {
  const auto loaded = load("ppc32le");
  EXPECT_EQ(loaded.image.architecture, donkey::Architecture::Ppc32);
  EXPECT_EQ(loaded.image.endian, donkey::Endian::Little);
  expect_listing_matches(decode_text(loaded, donkey::Architecture::Ppc32), read_listing("ppc32le"));
}

// MIPS32: `blez` and `bne` fall through, with absolute targets. `j` to its own address is an
// unconditional Jump, `jal` is a Call, and `jr $ra` is a Return.
TEST(DecodeIsa, MipsBranchesHaveTheirClassesAndTargets) {
  const auto loaded = load("mips32el");
  const auto stream = decode_text(loaded, donkey::Architecture::Mips32);
  const donkey::Instruction* blez = at(stream, 0x20180);
  ASSERT_NE(blez, nullptr);
  EXPECT_EQ(blez->mnemonic, "blez");
  EXPECT_EQ(blez->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(blez->direct_target, std::optional<std::uint64_t>(0x201b8));
  const donkey::Instruction* bne = at(stream, 0x201a8);
  ASSERT_NE(bne, nullptr);
  EXPECT_EQ(bne->mnemonic, "bne");
  EXPECT_EQ(bne->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(bne->direct_target, std::optional<std::uint64_t>(0x20194));
  const donkey::Instruction* jal = at(stream, 0x201cc);
  ASSERT_NE(jal, nullptr);
  EXPECT_EQ(jal->classification, donkey::InstructionClass::Call);
  EXPECT_EQ(jal->direct_target, std::optional<std::uint64_t>(0x20180));
  const donkey::Instruction* self_jump = at(stream, 0x201d4);
  ASSERT_NE(self_jump, nullptr);
  EXPECT_EQ(self_jump->classification, donkey::InstructionClass::Jump);
  EXPECT_EQ(self_jump->direct_target, std::optional<std::uint64_t>(0x201d4));
  const donkey::Instruction* ret = at(stream, 0x201b0);
  ASSERT_NE(ret, nullptr);
  EXPECT_EQ(ret->classification, donkey::InstructionClass::Return);
}

// PowerPC32 (big-endian): `bf`, `bt` and `bdnz` fall through with absolute targets, `b` to a
// nearby address and to its own address are unconditional Jumps, `bl` is a Call, and `blr` is a
// Return.
TEST(DecodeIsa, PowerPc32BranchesHaveTheirClassesAndTargets) {
  const auto loaded = load("ppc32");
  const auto stream = decode_text(loaded, donkey::Architecture::Ppc32);
  const donkey::Instruction* bf = at(stream, 0x10010150);
  ASSERT_NE(bf, nullptr);
  EXPECT_EQ(bf->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(bf->direct_target, std::optional<std::uint64_t>(0x1001018c));
  const donkey::Instruction* bt = at(stream, 0x10010168);
  ASSERT_NE(bt, nullptr);
  EXPECT_EQ(bt->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(bt->direct_target, std::optional<std::uint64_t>(0x10010174));
  const donkey::Instruction* b = at(stream, 0x10010170);
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->classification, donkey::InstructionClass::Jump);
  EXPECT_EQ(b->direct_target, std::optional<std::uint64_t>(0x10010178));
  const donkey::Instruction* bdnz = at(stream, 0x10010184);
  ASSERT_NE(bdnz, nullptr);
  EXPECT_EQ(bdnz->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(bdnz->direct_target, std::optional<std::uint64_t>(0x10010164));
  const donkey::Instruction* bl = at(stream, 0x100101a8);
  ASSERT_NE(bl, nullptr);
  EXPECT_EQ(bl->classification, donkey::InstructionClass::Call);
  EXPECT_EQ(bl->direct_target, std::optional<std::uint64_t>(0x1001014c));
  const donkey::Instruction* self_jump = at(stream, 0x100101ac);
  ASSERT_NE(self_jump, nullptr);
  EXPECT_EQ(self_jump->classification, donkey::InstructionClass::Jump);
  EXPECT_EQ(self_jump->direct_target, std::optional<std::uint64_t>(0x100101ac));
  const donkey::Instruction* ret = at(stream, 0x10010188);
  ASSERT_NE(ret, nullptr);
  EXPECT_EQ(ret->classification, donkey::InstructionClass::Return);
}

// The MIPS graph (G13-T3): a branch, call or return runs the instruction after it (its delay slot)
// first, so the slot stays in the same block as its branch. The path after a conditional branch
// starts after the slot. The image has only ordinary branches, so nothing is left unmodelled.
const donkey::BasicBlock* block_at(const donkey::ControlFlowGraph& cfg, std::uint64_t address) {
  for (const donkey::BasicBlock& block : cfg.blocks) {
    if (block.address == address) {
      return &block;
    }
  }
  return nullptr;
}

bool has_edge(const donkey::ControlFlowGraph& cfg, std::uint64_t from, std::uint64_t to,
              donkey::CfgEdgeKind kind) {
  for (const donkey::CfgEdge& edge : cfg.edges) {
    if (edge.from == from && edge.to == to && edge.kind == kind) {
      return true;
    }
  }
  return false;
}

TEST(DecodeIsa, MipsDelaySlotsStayWithTheirBranchesInTheGraph) {
  const auto loaded = load("mips32el");
  auto result = donkey::analyze(loaded.image, loaded.data.span());
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::ControlFlowGraph& cfg = result.value().cfg;
  EXPECT_FALSE(cfg.partial);

  // blez at 0x20180 and its slot (nop) at 0x20184: one block of two instructions. Taken to 0x201b8,
  // and not taken to 0x20188, which is after the slot.
  const donkey::BasicBlock* head = block_at(cfg, 0x20180);
  ASSERT_NE(head, nullptr);
  EXPECT_EQ(head->instruction_count, 2U);
  EXPECT_EQ(head->end_address, 0x20188U);
  EXPECT_TRUE(has_edge(cfg, 0x20180, 0x201b8, donkey::CfgEdgeKind::ConditionalTrue));
  EXPECT_TRUE(has_edge(cfg, 0x20180, 0x20188, donkey::CfgEdgeKind::ConditionalFalse));

  // jr $ra at 0x201b8 and its slot (addiu $2, $zero, 0) at 0x201bc: the slot belongs to the return.
  const donkey::BasicBlock* exit = block_at(cfg, 0x201b8);
  ASSERT_NE(exit, nullptr);
  EXPECT_EQ(exit->instruction_count, 2U);
  EXPECT_EQ(exit->end_address, 0x201c0U);

  // A return has no fall-through: the instruction after its slot is not an edge of the return.
  for (const donkey::CfgEdge& edge : cfg.edges) {
    if (edge.from == 0x201b0 || edge.from == 0x201b8) {
      EXPECT_NE(edge.kind, donkey::CfgEdgeKind::ConditionalFalse) << std::hex << edge.from;
    }
  }

  // The self-jump `j` at 0x201d4 and its slot at 0x201d8 are one block, and the call at 0x201cc
  // returns after its slot, at 0x201d4.
  const donkey::BasicBlock* spin = block_at(cfg, 0x201d4);
  ASSERT_NE(spin, nullptr);
  EXPECT_EQ(spin->instruction_count, 2U);
  EXPECT_TRUE(has_edge(cfg, 0x201cc, 0x20180, donkey::CfgEdgeKind::Call));
  EXPECT_TRUE(has_edge(cfg, 0x201d4, 0x201d4, donkey::CfgEdgeKind::Jump));
}

// 64-bit MIPS and PowerPC (G13): the images decode in their 64-bit modes, and the listings agree.
// They were refused before this change, when the decoder had no 64-bit modes.
TEST(DecodeIsa, SixtyFourBitMipsAndPowerPcMatchTheirListings) {
  const auto mips = load("mips64el");
  EXPECT_EQ(mips.image.architecture, donkey::Architecture::Mips64);
  expect_listing_matches(decode_text(mips, donkey::Architecture::Mips64), read_listing("mips64el"));
  const auto ppc = load("ppc64");
  EXPECT_EQ(ppc.image.architecture, donkey::Architecture::Ppc64);
  EXPECT_EQ(ppc.image.endian, donkey::Endian::Big);
  expect_listing_matches(decode_text(ppc, donkey::Architecture::Ppc64), read_listing("ppc64"));
}

// MIPS16 and microMIPS code is not decoded by the MIPS32 backend. Their e_flags say so, and the
// image is Unknown with the reason recorded, rather than read as MIPS32 code. The fixtures are a
// microMIPS build of the MIPS fixture and a small MIPS16 assembly image (their flags are checked by
// the tests through the diagnostic, not by hand-written constants).
TEST(DecodeIsa, MipsSixteenAndMicroMipsImagesAreRefusedWithTheirReason) {
  for (const char* name : {"mips32el-micromips", "mips32el-mips16"}) {
    const auto loaded = load(name);
    EXPECT_EQ(loaded.image.architecture, donkey::Architecture::Unknown) << name;
    bool recorded = false;
    for (const donkey::Diagnostic& diagnostic : loaded.image.diagnostics) {
      recorded = recorded || diagnostic.code == "elf.mips_isa_extension";
    }
    EXPECT_TRUE(recorded) << name;
  }
}

// Thumb (G13): 16-bit and 32-bit encodings are decoded by the ARM backend in Thumb mode.
TEST(DecodeIsa, ThumbSixteenAndThirtyTwoBitFormsDecode) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Little,
                                         donkey::ArmMode::Thumb);
  ASSERT_TRUE(decoder.has_value()) << decoder.diagnostic().code;
  EXPECT_EQ(decoder.value().architecture(), donkey::Architecture::Arm);
  EXPECT_EQ(decoder.value().arm_mode(), donkey::ArmMode::Thumb);
  const std::vector<std::uint8_t> code = {
      0x00, 0xBF,              // nop (16-bit)
      0x01, 0x20,              // movs r0, #1 (16-bit)
      0x70, 0x47,              // bx lr (16-bit)
      0x2D, 0xE9, 0xF0, 0x4F,  // push.w {r4-r11, lr} (32-bit)
  };
  std::vector<std::byte> bytes;
  for (const std::uint8_t byte : code) {
    bytes.push_back(static_cast<std::byte>(byte));
  }
  auto stream = decoder.value().decode(bytes, 0x1000, 100);
  ASSERT_TRUE(stream.has_value()) << stream.diagnostic().code;
  ASSERT_EQ(stream.value().instructions.size(), 4U);
  EXPECT_EQ(stream.value().invalid_bytes, 0U);
  EXPECT_EQ(stream.value().instructions[0].mnemonic, "nop");
  EXPECT_EQ(stream.value().instructions[0].length, 2U);
  EXPECT_EQ(stream.value().instructions[1].mnemonic, "movs");
  EXPECT_EQ(stream.value().instructions[1].length, 2U);
  EXPECT_EQ(stream.value().instructions[2].mnemonic, "bx");
  EXPECT_EQ(stream.value().instructions[2].length, 2U);
  EXPECT_EQ(stream.value().instructions[2].classification, donkey::InstructionClass::Return);
  EXPECT_EQ(stream.value().instructions[3].mnemonic, "push.w");
  EXPECT_EQ(stream.value().instructions[3].length, 4U);
  EXPECT_EQ(stream.value().instructions[3].address, 0x1006U);
}

// Thumb branches: `b` and `beq` to their absolute targets, `bl` is a call, and `cbz` is a
// conditional jump.
TEST(DecodeIsa, ThumbBranchesHaveTheirClassesAndTargets) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Little,
                                         donkey::ArmMode::Thumb);
  ASSERT_TRUE(decoder.has_value());
  const std::vector<std::uint8_t> code = {
      0xFE, 0xE7,              // b . (self)
      0xFE, 0xD0,              // beq . (conditional, self)
      0x00, 0xF0, 0x00, 0xF8,  // bl to the next instruction
      0x00, 0xB1,              // cbz r0 to the next instruction
      0x10, 0xBD,              // pop {r4, pc}
      0x00, 0xF0, 0x00, 0x80,  // beq.w to the next instruction
  };
  std::vector<std::byte> bytes;
  for (const std::uint8_t byte : code) {
    bytes.push_back(static_cast<std::byte>(byte));
  }
  auto stream = decoder.value().decode(bytes, 0x2000, 100);
  ASSERT_TRUE(stream.has_value());
  ASSERT_EQ(stream.value().instructions.size(), 6U);
  const donkey::Instruction& self = stream.value().instructions[0];
  EXPECT_EQ(self.classification, donkey::InstructionClass::Jump);
  EXPECT_EQ(self.direct_target, std::optional<std::uint64_t>(0x2000));
  const donkey::Instruction& conditional = stream.value().instructions[1];
  EXPECT_EQ(conditional.classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(conditional.direct_target, std::optional<std::uint64_t>(0x2002));
  const donkey::Instruction& call = stream.value().instructions[2];
  EXPECT_EQ(call.classification, donkey::InstructionClass::Call);
  EXPECT_EQ(call.direct_target, std::optional<std::uint64_t>(0x2008));
  const donkey::Instruction& compare = stream.value().instructions[3];
  EXPECT_EQ(compare.classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(compare.direct_target, std::optional<std::uint64_t>(0x200C));
  const donkey::Instruction& pop = stream.value().instructions[4];
  EXPECT_EQ(pop.mnemonic, "pop");
  EXPECT_EQ(pop.classification, donkey::InstructionClass::Return);
  const donkey::Instruction& wide = stream.value().instructions[5];
  EXPECT_EQ(wide.mnemonic, "beq.w");
  EXPECT_EQ(wide.length, 4U);
  EXPECT_EQ(wide.classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(wide.direct_target, std::optional<std::uint64_t>(0x2010));
}

namespace {

void put16(std::vector<std::byte>& bytes, std::size_t at, std::uint16_t value) {
  for (int i = 0; i < 2; ++i) {
    bytes[at + static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
  }
}

void put32(std::vector<std::byte>& bytes, std::size_t at, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    bytes[at + static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
  }
}

struct CraftedSymbol {
  std::string name;
  std::uint32_t value = 0;
  std::uint32_t size = 0;
  std::uint8_t type = 0;     // STT_*
  std::uint8_t binding = 0;  // STB_*
  std::uint16_t section = 0;
};

/// A minimal little-endian ELF32 ARM executable with one executable .text and a symbol table.
/// There are no program headers: the sections are the mapping, which is enough for the loader
/// and the analysis.
std::vector<std::byte> arm_elf(const std::vector<std::uint8_t>& text, std::uint32_t text_address,
                               std::uint32_t entry, const std::vector<CraftedSymbol>& symbols) {
  constexpr std::uint32_t kTextOffset = 0x100;
  std::vector<std::byte> bytes(kTextOffset, std::byte{0});
  for (const std::uint8_t byte : text) {
    bytes.push_back(static_cast<std::byte>(byte));
  }
  while (bytes.size() % 4 != 0) {
    bytes.push_back(std::byte{0});
  }

  const std::uint32_t symtab_offset = static_cast<std::uint32_t>(bytes.size());
  std::string strtab(1, '\0');
  std::vector<std::uint32_t> name_offsets;
  for (const CraftedSymbol& symbol : symbols) {
    name_offsets.push_back(static_cast<std::uint32_t>(strtab.size()));
    strtab += symbol.name;
    strtab.push_back('\0');
  }
  const std::uint32_t symtab_size = static_cast<std::uint32_t>((symbols.size() + 1) * 16);
  bytes.resize(bytes.size() + symtab_size, std::byte{0});
  std::uint32_t local_count = 1;  // the null symbol
  for (std::size_t i = 0; i < symbols.size(); ++i) {
    const std::size_t at = symtab_offset + (i + 1) * 16;
    put32(bytes, at, name_offsets[i]);
    put32(bytes, at + 4, symbols[i].value);
    put32(bytes, at + 8, symbols[i].size);
    bytes[at + 12] = static_cast<std::byte>((symbols[i].binding << 4U) | symbols[i].type);
    bytes[at + 13] = std::byte{0};
    put16(bytes, at + 14, symbols[i].section);
    if (symbols[i].binding == 0) {
      ++local_count;
    }
  }

  const std::uint32_t strtab_offset = static_cast<std::uint32_t>(bytes.size());
  for (const char c : strtab) {
    bytes.push_back(static_cast<std::byte>(c));
  }
  const std::string shstr("\0.text\0.symtab\0.strtab\0.shstrtab", 33);
  const std::uint32_t shstrtab_offset = static_cast<std::uint32_t>(bytes.size());
  for (const char c : shstr) {
    bytes.push_back(static_cast<std::byte>(c));
  }

  const std::uint32_t shoff = (static_cast<std::uint32_t>(bytes.size()) + 3U) & ~3U;
  bytes.resize(shoff, std::byte{0});
  const auto append_shdr = [&bytes](std::uint32_t name, std::uint32_t type, std::uint32_t flags,
                                    std::uint32_t address, std::uint32_t offset, std::uint32_t size,
                                    std::uint32_t link, std::uint32_t info, std::uint32_t alignment,
                                    std::uint32_t entry_size) {
    const std::size_t at = bytes.size();
    bytes.resize(at + 40, std::byte{0});
    put32(bytes, at + 0, name);
    put32(bytes, at + 4, type);
    put32(bytes, at + 8, flags);
    put32(bytes, at + 12, address);
    put32(bytes, at + 16, offset);
    put32(bytes, at + 20, size);
    put32(bytes, at + 24, link);
    put32(bytes, at + 28, info);
    put32(bytes, at + 32, alignment);
    put32(bytes, at + 36, entry_size);
  };
  append_shdr(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);  // null
  append_shdr(1, 1, 6, text_address, kTextOffset, static_cast<std::uint32_t>(text.size()), 0, 0, 4,
              0);  // .text, SHF_ALLOC | SHF_EXECINSTR
  append_shdr(7, 2, 0, 0, symtab_offset, symtab_size, 3, local_count, 4,
              16);  // .symtab, linked to .strtab
  append_shdr(15, 3, 0, 0, strtab_offset, static_cast<std::uint32_t>(strtab.size()), 0, 0, 1, 0);
  append_shdr(23, 3, 0, 0, shstrtab_offset, static_cast<std::uint32_t>(shstr.size()), 0, 0, 1, 0);

  bytes[0] = std::byte{0x7F};
  bytes[1] = std::byte{'E'};
  bytes[2] = std::byte{'L'};
  bytes[3] = std::byte{'F'};
  bytes[4] = std::byte{1};  // ELFCLASS32
  bytes[5] = std::byte{1};  // ELFDATA2LSB
  bytes[6] = std::byte{1};  // EV_CURRENT
  put16(bytes, 16, 2);      // ET_EXEC
  put16(bytes, 18, 40);     // EM_ARM
  put32(bytes, 20, 1);      // e_version
  put32(bytes, 24, entry);
  put32(bytes, 28, 0);      // e_phoff
  put32(bytes, 32, shoff);  // e_shoff
  put32(bytes, 36, 0);      // e_flags
  put16(bytes, 40, 52);     // e_ehsize
  put16(bytes, 42, 0);      // e_phentsize
  put16(bytes, 44, 0);      // e_phnum
  put16(bytes, 46, 40);     // e_shentsize
  put16(bytes, 48, 5);      // e_shnum
  put16(bytes, 50, 4);      // e_shstrndx
  return bytes;
}

const donkey::Instruction* instruction_at(const std::vector<donkey::Instruction>& instructions,
                                          std::uint64_t address) {
  for (const donkey::Instruction& instruction : instructions) {
    if (instruction.address == address) {
      return &instruction;
    }
  }
  return nullptr;
}

}  // namespace

// Thumb detection from ELF mapping symbols (G13): $t selects Thumb, $a goes back to A32, and
// the analysis decodes each range in its own state.
TEST(DecodeIsa, ElfMappingSymbolsSelectTheArmStatePerRange) {
  constexpr std::uint32_t kBase = 0x1000;
  const std::vector<std::uint8_t> text = {
      0x00, 0xBF,              // nop (Thumb)
      0x00, 0x00, 0xA0, 0xE1,  // mov r0, r0 (A32)
      0x70, 0x47,              // bx lr (Thumb)
  };
  const std::vector<std::byte> elf = arm_elf(
      text, kBase, 0,
      {{"$t", kBase, 0, 0, 0, 1}, {"$a", kBase + 2, 0, 0, 0, 1}, {"$t", kBase + 6, 0, 0, 0, 1}});
  auto parsed = donkey::parse_binary(elf, "arm-thumb-mapping");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().architecture, donkey::Architecture::Arm);
  ASSERT_EQ(parsed.value().thumb_ranges.size(), 2U);
  EXPECT_TRUE(parsed.value().is_thumb_address(kBase));
  EXPECT_FALSE(parsed.value().is_thumb_address(kBase + 2));
  EXPECT_TRUE(parsed.value().is_thumb_address(kBase + 6));

  auto result = donkey::analyze(parsed.value(), elf);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Instruction* first = instruction_at(result.value().instructions, kBase);
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(first->mnemonic, "nop");
  EXPECT_EQ(first->length, 2U);
  const donkey::Instruction* a32 = instruction_at(result.value().instructions, kBase + 2);
  ASSERT_NE(a32, nullptr);
  EXPECT_EQ(a32->mnemonic, "mov");
  EXPECT_EQ(a32->length, 4U);
  const donkey::Instruction* second = instruction_at(result.value().instructions, kBase + 6);
  ASSERT_NE(second, nullptr);
  EXPECT_EQ(second->mnemonic, "bx");
  EXPECT_EQ(second->length, 2U);
}

// The entry point's low bit is the Thumb state, not part of the address: it is cleared and the
// entry section decodes as Thumb when no mapping symbol says otherwise.
TEST(DecodeIsa, ElfEntryPointLowBitSelectsThumb) {
  constexpr std::uint32_t kBase = 0x2000;
  const std::vector<std::uint8_t> text = {0x01, 0x20,   // movs r0, #1
                                          0x70, 0x47};  // bx lr
  const std::vector<std::byte> elf = arm_elf(text, kBase, kBase + 1, {});
  auto parsed = donkey::parse_binary(elf, "arm-thumb-entry");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().entry_point, kBase);
  ASSERT_EQ(parsed.value().thumb_ranges.size(), 1U);
  EXPECT_EQ(parsed.value().thumb_ranges[0].address, kBase);
  EXPECT_EQ(parsed.value().thumb_ranges[0].size, text.size());

  auto result = donkey::analyze(parsed.value(), elf);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Instruction* first = instruction_at(result.value().instructions, kBase);
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(first->mnemonic, "movs");
  EXPECT_EQ(first->length, 2U);
  const donkey::Instruction* second = instruction_at(result.value().instructions, kBase + 2);
  ASSERT_NE(second, nullptr);
  EXPECT_EQ(second->mnemonic, "bx");
}

// A Thumb function symbol: its low bit is cleared from the address and its size bounds the
// Thumb range, so the A32 code after it is not read as Thumb.
TEST(DecodeIsa, ElfThumbFunctionSymbolKeepsItsRealAddress) {
  constexpr std::uint32_t kBase = 0x3000;
  const std::vector<std::uint8_t> text = {0x01, 0x20, 0x70, 0x47, 0x00, 0x00, 0xA0, 0xE1};
  const std::vector<std::byte> elf = arm_elf(text, kBase, 0, {{"thumb_fn", kBase + 1, 2, 2, 1, 1}});
  auto parsed = donkey::parse_binary(elf, "arm-thumb-symbol");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().symbols.size(), 1U);
  EXPECT_EQ(parsed.value().symbols[0].name, "thumb_fn");
  EXPECT_EQ(parsed.value().symbols[0].address, kBase);
  EXPECT_EQ(parsed.value().symbols[0].kind, donkey::SymbolKind::Function);
  ASSERT_EQ(parsed.value().thumb_ranges.size(), 1U);
  EXPECT_TRUE(parsed.value().is_thumb_address(kBase));
  EXPECT_FALSE(parsed.value().is_thumb_address(kBase + 2));
}

// The CLI fixture (tests/fixtures/isa/arm-thumb-mixed.elf) is the same crafted image the
// tests above build in memory: this keeps the committed bytes and the builder in step.
TEST(DecodeIsa, ThumbMixedFixtureMatchesTheCraftedImage) {
  const std::vector<std::uint8_t> text = {0x00, 0xBF, 0x00, 0x00, 0xA0, 0xE1, 0x70, 0x47};
  const std::vector<std::byte> expected =
      arm_elf(text, 0x1000, 0,
              {{"$t", 0x1000, 0, 0, 0, 1}, {"$a", 0x1002, 0, 0, 0, 1}, {"$t", 0x1006, 0, 0, 0, 1}});
  std::ifstream file(fixture("arm-thumb-mixed.elf"), std::ios::binary);
  ASSERT_TRUE(file.good());
  const std::vector<char> chars((std::istreambuf_iterator<char>(file)),
                                std::istreambuf_iterator<char>());
  std::vector<std::byte> actual(chars.size());
  std::memcpy(actual.data(), chars.data(), chars.size());
  EXPECT_EQ(actual, expected);
}

// A Thumb state that has no size of its own (the entry point's low bit, a size-0 function
// symbol) stops at the next known function start, not at the end of the section: A32 code
// after a Thumb entry is not painted Thumb.
TEST(DecodeIsa, ElfThumbHintsStopAtTheNextFunctionStart) {
  constexpr std::uint32_t kBase = 0x4000;
  const std::vector<std::uint8_t> text(16, 0x00);
  const std::vector<std::byte> elf = arm_elf(text, kBase, kBase + 1,
                                             {{"a32_fn", kBase + 4, 0, 2, 1, 1},
                                              {"thumb_fn", kBase + 9, 0, 2, 1, 1},
                                              {"last_fn", kBase + 12, 0, 2, 1, 1}});
  auto parsed = donkey::parse_binary(elf, "arm-thumb-bounded");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().entry_point, kBase);
  ASSERT_EQ(parsed.value().thumb_ranges.size(), 2U);
  // The entry's Thumb range ends at a32_fn.
  EXPECT_EQ(parsed.value().thumb_ranges[0].address, kBase);
  EXPECT_EQ(parsed.value().thumb_ranges[0].size, 4U);
  // The size-0 Thumb symbol at kBase + 8 ends at last_fn.
  EXPECT_EQ(parsed.value().thumb_ranges[1].address, kBase + 8);
  EXPECT_EQ(parsed.value().thumb_ranges[1].size, 4U);
  EXPECT_FALSE(parsed.value().is_thumb_address(kBase + 4));
  EXPECT_TRUE(parsed.value().is_thumb_address(kBase + 8));
  EXPECT_FALSE(parsed.value().is_thumb_address(kBase + 12));
}

// A register shift names its register, and a subtracted index carries a negative scale.
TEST(DecodeIsa, ArmKeepsRegisterShiftsAndSubtractedIndexes) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Little,
                                         donkey::ArmMode::Arm);
  ASSERT_TRUE(decoder.has_value());
  std::vector<std::byte> bytes;
  for (const std::uint8_t b : {0x12, 0x03, 0x81, 0xE0,     // add r0, r1, r2, lsl r3
                               0x02, 0x00, 0x11, 0xE7}) {  // ldr r0, [r1, -r2]
    bytes.push_back(static_cast<std::byte>(b));
  }
  auto stream = decoder.value().decode(bytes, 0x1000, 8);
  ASSERT_TRUE(stream.has_value());
  ASSERT_EQ(stream.value().instructions.size(), 2U);
  const auto& add = stream.value().instructions[0].structured_operands;
  ASSERT_EQ(add.size(), 3U);
  EXPECT_EQ(add[2].shift, donkey::ShiftKind::Lsl);
  EXPECT_EQ(add[2].shift_register, "r3");
  EXPECT_EQ(add[2].shift_amount, 0U);
  const auto& load = stream.value().instructions[1].structured_operands;
  ASSERT_EQ(load.size(), 2U);
  EXPECT_EQ(load[1].memory.index, "r2");
  EXPECT_EQ(load[1].memory.scale, -1);
}

// The shift register is part of an instruction's identity when two images are compared.
TEST(DecodeIsa, ArmShiftRegistersGiveDifferentOperands) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Little,
                                         donkey::ArmMode::Arm);
  ASSERT_TRUE(decoder.has_value());
  std::vector<std::byte> bytes;
  for (const std::uint8_t b : {0x12, 0x03, 0x81, 0xE0,     // add r0, r1, r2, lsl r3
                               0x12, 0x04, 0x81, 0xE0}) {  // add r0, r1, r2, lsl r4
    bytes.push_back(static_cast<std::byte>(b));
  }
  auto stream = decoder.value().decode(bytes, 0x1000, 8);
  ASSERT_TRUE(stream.has_value());
  ASSERT_EQ(stream.value().instructions.size(), 2U);
  EXPECT_NE(stream.value().instructions[0].structured_operands[2].shift_register,
            stream.value().instructions[1].structured_operands[2].shift_register);
}

// A32 unconditional return forms (`bx lr`, `pop {..., pc}`, `mov pc, lr`) are classified as
// Return, while conditional `bxeq lr` / `bxlt lr` stay non-return jumps.
TEST(DecodeIsa, ArmA32ReturnsAndConditionalBxStayDistinct) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Little,
                                         donkey::ArmMode::Arm);
  ASSERT_TRUE(decoder.has_value());
  const std::vector<std::uint8_t> code = {
      0x1E, 0xFF, 0x2F, 0xE1,  // bx lr
      0x1E, 0xFF, 0x2F, 0x01,  // bxeq lr
      0x10, 0x80, 0xBD, 0xE8,  // pop {r4, pc}
      0x0E, 0xF0, 0xA0, 0xE1,  // mov pc, lr
      0x30, 0x00, 0xBD, 0xE8,  // pop {r4, r5} (not a return)
  };
  std::vector<std::byte> bytes;
  for (const std::uint8_t b : code) {
    bytes.push_back(static_cast<std::byte>(b));
  }
  auto stream = decoder.value().decode(bytes, 0x1000, 32);
  ASSERT_TRUE(stream.has_value());
  ASSERT_EQ(stream.value().instructions.size(), 5U);
  EXPECT_EQ(stream.value().instructions[0].classification, donkey::InstructionClass::Return);
  EXPECT_NE(stream.value().instructions[1].classification, donkey::InstructionClass::Return);
  EXPECT_EQ(stream.value().instructions[1].classification,
            donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(stream.value().instructions[2].classification, donkey::InstructionClass::Return);
  EXPECT_EQ(stream.value().instructions[3].classification, donkey::InstructionClass::Return);
  EXPECT_EQ(stream.value().instructions[4].classification, donkey::InstructionClass::Other);

  const auto loaded = load("arm-a32");
  const auto elf_stream = decode_text(loaded, donkey::Architecture::Arm);
  const donkey::Instruction* bxlt = at(elf_stream, 0x2010c);
  ASSERT_NE(bxlt, nullptr);
  EXPECT_NE(bxlt->classification, donkey::InstructionClass::Return);
  const donkey::Instruction* bxlr = at(elf_stream, 0x20134);
  ASSERT_NE(bxlr, nullptr);
  EXPECT_EQ(bxlr->classification, donkey::InstructionClass::Return);
  const donkey::Instruction* pop_pc = at(elf_stream, 0x201d8);
  ASSERT_NE(pop_pc, nullptr);
  EXPECT_EQ(pop_pc->classification, donkey::InstructionClass::Return);
}

// A32 and Thumb PC-relative literal-pool loads resolve exact data_references (and Data xrefs
// through analyze()).
TEST(DecodeIsa, ArmAndThumbLiteralLoadsRecordPcRelativeDataReferences) {
  {
    auto a32 = donkey::Decoder::create(donkey::Architecture::Arm, donkey::Endian::Little,
                                       donkey::ArmMode::Arm);
    ASSERT_TRUE(a32.has_value());
    const std::vector<std::uint8_t> code = {
        0x10, 0x00, 0x9F, 0xE5,  // ldr r0, [pc, #0x10]  -> 0x1000 + 8 + 0x10 = 0x1018
        0x10, 0x00, 0x1F, 0xE5,  // ldr r0, [pc, #-0x10] -> 0x1004 + 8 - 0x10 = 0x0FFC
        0x00, 0x00, 0x91, 0xE5,  // ldr r0, [r1]         -> no PC-relative data ref
    };
    std::vector<std::byte> bytes;
    for (const std::uint8_t b : code) {
      bytes.push_back(static_cast<std::byte>(b));
    }
    auto stream = a32.value().decode(bytes, 0x1000, 16);
    ASSERT_TRUE(stream.has_value());
    ASSERT_EQ(stream.value().instructions.size(), 3U);
    EXPECT_EQ(stream.value().instructions[0].data_references,
              (std::vector<std::uint64_t>{0x1018U}));
    EXPECT_EQ(stream.value().instructions[1].data_references,
              (std::vector<std::uint64_t>{0x0FFCU}));
    EXPECT_TRUE(stream.value().instructions[2].data_references.empty());
  }
  {
    const std::vector<std::uint8_t> text = {
        0x02, 0x48,              // ldr r0, [pc, #8]     at 0x2002 -> Align4(0x2006) + 8 = 0x200C
        0x5F, 0xF8, 0x10, 0x10,  // ldr.w r1, [pc, #-16] at 0x2004 -> Align4(0x2008) - 16 = 0x1FF8
        0x70, 0x47,              // bx lr
    };
    const std::vector<std::byte> elf = arm_elf(text, 0x2002, 0x2003, {});
    auto parsed = donkey::parse_binary(elf, "arm-thumb-lit");
    ASSERT_TRUE(parsed.has_value());
    auto analysis = donkey::analyze(parsed.value(), elf);
    ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
    const donkey::Instruction* l0 = instruction_at(analysis.value().instructions, 0x2002);
    ASSERT_NE(l0, nullptr);
    EXPECT_EQ(l0->data_references, (std::vector<std::uint64_t>{0x200CU}));
    const donkey::Instruction* l1 = instruction_at(analysis.value().instructions, 0x2004);
    ASSERT_NE(l1, nullptr);
    EXPECT_EQ(l1->data_references, (std::vector<std::uint64_t>{0x1FF8U}));
    bool found_xref = false;
    for (const auto& xref : analysis.value().xrefs) {
      if (xref.kind == donkey::XrefKind::Data && xref.from == 0x2002U && xref.to == 0x200CU) {
        found_xref = true;
      }
    }
    EXPECT_TRUE(found_xref);
  }
}

// RV64GC pseudo-branches, returns, jumps and indirect calls classify cleanly without inventing
// direct targets for indirect transfers.
TEST(DecodeIsa, RiscV64RefinesReturnsJumpsCallsAndPseudoBranches) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::RiscV64, donkey::Endian::Little);
  ASSERT_TRUE(decoder.has_value());
  const std::vector<std::uint8_t> code = {
      0x82, 0x80,              // c.jr ra
      0x67, 0x80, 0x00, 0x00,  // ret (jalr zero, 0(ra))
      0xE7, 0x80, 0x82, 0x00,  // jalr ra, 8(t0)
      0x67, 0x00, 0x02, 0x00,  // jr tp (jalr zero, 0(tp))
      0xEF, 0x00, 0x80, 0x00,  // jal ra, +8
      0x6F, 0x00, 0x80, 0x00,  // j +8 (jal zero, +8)
      0x82, 0x92,              // c.jalr t0
      0x63, 0x04, 0x05, 0x00,  // beqz a0, +8
      0x63, 0x14, 0x05, 0x00,  // bnez a0, +8
      0x67, 0x80, 0x82, 0x00,  // jalr zero, t0, 8 (indirect jump, not call/return)
      0x67, 0x80, 0x40, 0x00,  // jalr zero, ra, 4 (non-zero offset: jump, not return)
      0x67, 0x85, 0x00, 0x00,  // jalr a0, ra, 0 (links to a0: call, not return)
  };
  std::vector<std::byte> bytes;
  for (const std::uint8_t b : code) {
    bytes.push_back(static_cast<std::byte>(b));
  }
  auto stream = decoder.value().decode(bytes, 0x4000, 32);
  ASSERT_TRUE(stream.has_value());
  const auto& ins = stream.value().instructions;
  ASSERT_EQ(ins.size(), 12U);
  EXPECT_EQ(ins[0].classification, donkey::InstructionClass::Return);
  EXPECT_FALSE(ins[0].direct_target.has_value());
  EXPECT_EQ(ins[1].classification, donkey::InstructionClass::Return);
  EXPECT_FALSE(ins[1].direct_target.has_value());
  EXPECT_EQ(ins[2].classification, donkey::InstructionClass::Call);
  EXPECT_FALSE(ins[2].direct_target.has_value());
  EXPECT_EQ(ins[3].classification, donkey::InstructionClass::Jump);
  EXPECT_FALSE(ins[3].direct_target.has_value());
  EXPECT_EQ(ins[4].classification, donkey::InstructionClass::Call);
  EXPECT_EQ(ins[4].direct_target, std::optional<std::uint64_t>(0x4016U));
  EXPECT_EQ(ins[5].classification, donkey::InstructionClass::Jump);
  EXPECT_EQ(ins[5].direct_target, std::optional<std::uint64_t>(0x401AU));
  EXPECT_EQ(ins[6].classification, donkey::InstructionClass::Call);
  EXPECT_FALSE(ins[6].direct_target.has_value());
  EXPECT_EQ(ins[7].classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(ins[7].direct_target, std::optional<std::uint64_t>(0x4020U));
  EXPECT_EQ(ins[8].classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(ins[8].direct_target, std::optional<std::uint64_t>(0x4024U));
  EXPECT_EQ(ins[9].classification, donkey::InstructionClass::Jump);
  EXPECT_FALSE(ins[9].direct_target.has_value());
  EXPECT_EQ(ins[10].classification, donkey::InstructionClass::Jump);
  EXPECT_FALSE(ins[10].direct_target.has_value());
  EXPECT_EQ(ins[11].classification, donkey::InstructionClass::Call);
  EXPECT_FALSE(ins[11].direct_target.has_value());

  const auto loaded = load("riscv64");
  const auto elf_stream = decode_text(loaded, donkey::Architecture::RiscV64);
  const donkey::Instruction* blez = at(elf_stream, 0x11158);
  ASSERT_NE(blez, nullptr);
  EXPECT_EQ(blez->classification, donkey::InstructionClass::ConditionalJump);
  EXPECT_EQ(blez->direct_target, std::optional<std::uint64_t>(0x11174U));
  const donkey::Instruction* cjr_ra = at(elf_stream, 0x11172);
  ASSERT_NE(cjr_ra, nullptr);
  EXPECT_EQ(cjr_ra->classification, donkey::InstructionClass::Return);
}

// Structured operands are populated for ARM32, Thumb, RV64GC, MIPS32/64 and PPC32/64.
TEST(DecodeIsa, StructuredOperandsArePopulatedAcrossDecodedArchitectures) {
  auto decode_one_vec = [](donkey::Architecture arch, donkey::Endian endian, donkey::ArmMode mode,
                           const std::vector<std::uint8_t>& raw,
                           std::uint64_t addr) -> donkey::Instruction {
    auto d = donkey::Decoder::create(arch, endian, mode);
    EXPECT_TRUE(d.has_value());
    std::vector<std::byte> bytes;
    for (const std::uint8_t b : raw) {
      bytes.push_back(static_cast<std::byte>(b));
    }
    auto ins = d.value().decode_one(bytes, addr);
    EXPECT_TRUE(ins.has_value());
    return ins.has_value() ? ins.value() : donkey::Instruction{};
  };

  const auto a32 = decode_one_vec(donkey::Architecture::Arm, donkey::Endian::Little,
                                  donkey::ArmMode::Arm, {0x10, 0x00, 0x9F, 0xE5}, 0x1000);
  ASSERT_EQ(a32.structured_operands.size(), 2U);
  EXPECT_EQ(a32.structured_operands[0].kind, donkey::OperandKind::Register);
  EXPECT_EQ(a32.structured_operands[0].reg, "r0");
  EXPECT_EQ(a32.structured_operands[1].kind, donkey::OperandKind::Memory);
  EXPECT_EQ(a32.structured_operands[1].memory.base, "pc");
  EXPECT_EQ(a32.structured_operands[1].memory.displacement, 16);

  const auto thumb = decode_one_vec(donkey::Architecture::Arm, donkey::Endian::Little,
                                    donkey::ArmMode::Thumb, {0x02, 0x48}, 0x2002);
  ASSERT_EQ(thumb.structured_operands.size(), 2U);
  EXPECT_EQ(thumb.structured_operands[0].reg, "r0");
  EXPECT_EQ(thumb.structured_operands[1].kind, donkey::OperandKind::Memory);
  EXPECT_EQ(thumb.structured_operands[1].memory.displacement, 8);

  const auto rv = decode_one_vec(donkey::Architecture::RiscV64, donkey::Endian::Little,
                                 donkey::ArmMode::Arm, {0x83, 0x35, 0x81, 0x00}, 0x4000);
  ASSERT_EQ(rv.structured_operands.size(), 2U);
  EXPECT_EQ(rv.structured_operands[0].kind, donkey::OperandKind::Register);
  EXPECT_EQ(rv.structured_operands[0].reg, "a1");
  EXPECT_EQ(rv.structured_operands[1].kind, donkey::OperandKind::Memory);
  EXPECT_EQ(rv.structured_operands[1].memory.base, "sp");
  EXPECT_EQ(rv.structured_operands[1].memory.displacement, 8);

  const auto mips = decode_one_vec(donkey::Architecture::Mips32, donkey::Endian::Little,
                                   donkey::ArmMode::Arm, {0x04, 0x00, 0xA2, 0x8F}, 0x5000);
  ASSERT_EQ(mips.structured_operands.size(), 2U);
  EXPECT_EQ(mips.structured_operands[0].reg, "v0");
  EXPECT_EQ(mips.structured_operands[1].kind, donkey::OperandKind::Memory);
  EXPECT_EQ(mips.structured_operands[1].memory.base, "sp");
  EXPECT_EQ(mips.structured_operands[1].memory.displacement, 4);

  const auto ppc = decode_one_vec(donkey::Architecture::Ppc32, donkey::Endian::Big,
                                  donkey::ArmMode::Arm, {0x80, 0x61, 0x00, 0x08}, 0x6000);
  ASSERT_EQ(ppc.structured_operands.size(), 2U);
  EXPECT_EQ(ppc.structured_operands[0].reg, "r3");
  EXPECT_EQ(ppc.structured_operands[1].kind, donkey::OperandKind::Memory);
  EXPECT_EQ(ppc.structured_operands[1].memory.base, "r1");
  EXPECT_EQ(ppc.structured_operands[1].memory.displacement, 8);
}
