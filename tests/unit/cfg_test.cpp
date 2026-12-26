#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/binary/plt.h"
#include "donkey/ir/lift.h"
#include "test_io.h"

namespace {

using donkey::AnalysisOptions;
using donkey::Architecture;
using donkey::BasicBlock;
using donkey::BinaryImage;
using donkey::CfgEdge;
using donkey::CfgEdgeKind;
using donkey::Section;

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

/// Small x86-64 function with a forward conditional branch:
///   push rbp; mov rbp, rsp; test rax, rax; je 0x100c; xor eax, eax; ret;
///   0x100c: mov eax, 1; ret
std::vector<std::byte> branchy_function() {
  const std::uint8_t bytes[] = {
      0x55,                          // push rbp
      0x48, 0x89, 0xe5,              // mov rbp, rsp
      0x48, 0x85, 0xc0,              // test rax, rax
      0x74, 0x03,                    // je 0x100c
      0x31, 0xc0,                    // xor eax, eax
      0xc3,                          // ret
      0xb8, 0x01, 0x00, 0x00, 0x00,  // mov eax, 1
      0xc3,                          // ret
  };
  std::vector<std::byte> out(sizeof(bytes));
  for (std::size_t i = 0; i < sizeof(bytes); ++i) {
    out[i] = static_cast<std::byte>(bytes[i]);
  }
  return out;
}

BinaryImage synthetic_image(std::size_t size) {
  BinaryImage image;
  image.path = "<synthetic>";
  image.architecture = Architecture::X86_64;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = size;
  image.entry_point = 0x1000;
  Section section;
  section.id = donkey::SectionId{1};
  section.name = ".text";
  section.type = "synthetic";
  section.file_offset = 0;
  section.file_size = size;
  section.address = 0x1000;
  section.virtual_size = size;
  section.readable = true;
  section.executable = true;
  section.has_file_data = true;
  image.sections.push_back(section);
  donkey::Segment segment;
  segment.index = 0;
  segment.name = ".text";
  segment.file_offset = 0;
  segment.file_size = size;
  segment.virtual_address = 0x1000;
  segment.virtual_size = size;
  segment.readable = true;
  segment.executable = true;
  image.segments.push_back(segment);
  return image;
}

const BasicBlock* block_at(const donkey::ControlFlowGraph& cfg, std::uint64_t address) {
  for (const BasicBlock& block : cfg.blocks) {
    if (block.address == address) {
      return &block;
    }
  }
  return nullptr;
}

const CfgEdge* edge_between(const donkey::ControlFlowGraph& cfg, std::uint64_t from,
                            std::uint64_t to) {
  for (const CfgEdge& edge : cfg.edges) {
    if (edge.from == from && edge.to == to) {
      return &edge;
    }
  }
  return nullptr;
}

TEST(Cfg, BuildsBlocksAndConditionalEdges) {
  const auto data = branchy_function();
  const auto image = synthetic_image(data.size());
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;

  const auto& analysis = result.value();
  ASSERT_EQ(analysis.functions.size(), 1U);
  const auto& function = analysis.functions.front();
  EXPECT_EQ(function.address, 0x1000U);
  EXPECT_TRUE(function.has_extent);
  EXPECT_EQ(function.end_address, 0x1012U);
  EXPECT_EQ(function.block_count, 3U);
  EXPECT_FALSE(function.estimated);

  const auto* entry = block_at(analysis.cfg, 0x1000);
  ASSERT_NE(entry, nullptr);
  EXPECT_EQ(entry->end_address, 0x1009U);
  EXPECT_EQ(entry->instruction_count, 4U);

  const auto* taken = block_at(analysis.cfg, 0x100c);
  ASSERT_NE(taken, nullptr);
  EXPECT_EQ(taken->end_address, 0x1012U);
  EXPECT_EQ(taken->instruction_count, 2U);

  const auto* fallthrough = block_at(analysis.cfg, 0x1009);
  ASSERT_NE(fallthrough, nullptr);
  EXPECT_EQ(fallthrough->end_address, 0x100cU);

  const CfgEdge* conditional = edge_between(analysis.cfg, 0x1007, 0x100c);
  ASSERT_NE(conditional, nullptr);
  EXPECT_EQ(conditional->kind, CfgEdgeKind::ConditionalTrue);
  const CfgEdge* other = edge_between(analysis.cfg, 0x1007, 0x1009);
  ASSERT_NE(other, nullptr);
  EXPECT_EQ(other->kind, CfgEdgeKind::ConditionalFalse);

  EXPECT_EQ(analysis.cfg.edges.size(), 2U);
}

TEST(Cfg, LinearFunctionHasOneBlockAndNoBranches) {
  auto loaded = donkey::load_binary_file(fixture_path("tiny-elf-x86_64"));
  ASSERT_TRUE(loaded.has_value());
  auto data = [&]() {
    std::ifstream file(fixture_path("tiny-elf-x86_64"), std::ios::binary);
    const auto chars = donkey_test::read_stream<std::vector<char>>(file);
    std::vector<std::byte> bytes(chars.size());
    for (std::size_t i = 0; i < chars.size(); ++i) {
      bytes[i] = static_cast<std::byte>(static_cast<unsigned char>(chars[i]));
    }
    return bytes;
  }();
  auto result = donkey::analyze(loaded.value(), data);
  ASSERT_TRUE(result.has_value());

  const auto& analysis = result.value();
  // Entry plus the call target 0x400109.
  ASSERT_EQ(analysis.functions.size(), 2U);
  EXPECT_EQ(analysis.functions[0].address, 0x400100U);
  EXPECT_EQ(analysis.functions[0].end_address, 0x40010cU);
  EXPECT_EQ(analysis.functions[0].block_count, 1U);

  const CfgEdge* call = edge_between(analysis.cfg, 0x400104, 0x400109);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->kind, CfgEdgeKind::Call);
}

TEST(Cfg, TruncatedInputsNeverHangOrCrash) {
  std::ifstream file(fixture_path("tiny-elf-x86_64"), std::ios::binary);
  const auto chars = donkey_test::read_stream<std::vector<char>>(file);
  std::vector<std::byte> full(chars.size());
  for (std::size_t i = 0; i < chars.size(); ++i) {
    full[i] = static_cast<std::byte>(static_cast<unsigned char>(chars[i]));
  }

  for (std::size_t length = 0; length <= full.size(); ++length) {
    const std::vector<std::byte> prefix(full.begin(),
                                        full.begin() + static_cast<std::ptrdiff_t>(length));
    auto loaded = donkey::parse_binary(prefix, fixture_path("tiny-elf-x86_64"));
    if (!loaded) {
      continue;  // Rejection is a valid outcome; the point is not to crash.
    }
    AnalysisOptions options;
    options.max_instructions = 10'000;
    options.max_strings = 1'000;
    auto result = donkey::analyze(loaded.value(), prefix, options);
    ASSERT_TRUE(result.has_value()) << "length " << length;
    for (const auto& function : result.value().functions) {
      if (function.has_extent) {
        EXPECT_GE(function.end_address, function.address) << "length " << length;
      }
    }
    for (const auto& block : result.value().cfg.blocks) {
      EXPECT_GT(block.end_address, block.address) << "length " << length;
      EXPECT_LE(block.first_instruction + block.instruction_count,
                result.value().instructions.size())
          << "length " << length;
    }
  }
}

/// An AArch64 image for jump-table tests: `.text` at 0x1000 holds `words`, and
/// a read-only `.rodata` at 0x2000 holds `table` at 0x2010, which is the
/// address the code's `adrp` and `add` reach.
struct AArch64DispatchImage {
  BinaryImage image;
  std::vector<std::byte> data;
};

/// `table` is the table's bytes in memory order, so the caller chooses the entry
/// size and byte order; `endian` orders the instruction words.
AArch64DispatchImage aarch64_dispatch_image(const std::vector<std::uint32_t>& words,
                                            const std::vector<std::uint8_t>& table,
                                            donkey::Endian endian = donkey::Endian::Little) {
  AArch64DispatchImage out;
  out.data.assign(0x100, std::byte{0});
  std::size_t at = 0;
  for (const std::uint32_t word : words) {
    for (std::size_t i = 0; i < 4; ++i) {
      const std::size_t significance = endian == donkey::Endian::Big ? 3 - i : i;
      out.data[at++] = static_cast<std::byte>((word >> (8U * significance)) & 0xffU);
    }
  }
  at = 0x90;
  for (const std::uint8_t byte : table) {
    out.data[at++] = static_cast<std::byte>(byte);
  }
  BinaryImage& image = out.image;
  image.path = "<synthetic>";
  image.architecture = Architecture::AArch64;
  image.endian = endian;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = out.data.size();
  image.entry_point = 0x1000;
  Section text;
  text.id = donkey::SectionId{1};
  text.name = ".text";
  text.type = "synthetic";
  text.file_offset = 0;
  text.file_size = 0x80;
  text.address = 0x1000;
  text.virtual_size = 0x80;
  text.readable = true;
  text.executable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  Section rodata = text;
  rodata.id = donkey::SectionId{2};
  rodata.name = ".rodata";
  rodata.file_offset = 0x80;
  rodata.address = 0x2000;
  rodata.executable = false;
  image.sections.push_back(rodata);
  donkey::Segment code_segment;
  code_segment.index = 0;
  code_segment.name = ".text";
  code_segment.file_offset = 0;
  code_segment.file_size = 0x80;
  code_segment.virtual_address = 0x1000;
  code_segment.virtual_size = 0x80;
  code_segment.readable = true;
  code_segment.executable = true;
  image.segments.push_back(code_segment);
  donkey::Segment data_segment = code_segment;
  data_segment.index = 1;
  data_segment.name = ".rodata";
  data_segment.file_offset = 0x80;
  data_segment.virtual_address = 0x2000;
  data_segment.executable = false;
  image.segments.push_back(data_segment);
  return out;
}

/// What GCC emits at -O2 for a dense 4-case switch on AArch64, placed at
/// 0x1000 (assembled with llvm-mc). The bounds check is `b.ls`, whose taken
/// edge enters the table block; `bounds_branch` can replace it.
std::vector<std::uint32_t> gcc_dispatch(std::uint32_t bounds_branch = 0x54000069U) {
  return {0x71000c1fU, bounds_branch, 0x12800000U, 0xd65f03c0U, 0xb0000002U, 0x91004042U,
          0x38604842U, 0x10000060U,   0x8b228802U, 0xd61f0040U, 0x11000420U, 0xd65f03c0U,
          0x11000820U, 0xd65f03c0U,   0x11000c20U, 0xd65f03c0U, 0x11001020U, 0xd65f03c0U};
}

/// What Clang emits at -O2 for the same switch: the bounds check is `b.hi`
/// whose fall-through enters the table block.
std::vector<std::uint32_t> clang_dispatch() {
  return {0x71000c1fU, 0x54000208U, 0x2a0003e8U, 0xb0000009U, 0x91004129U, 0x1000008aU, 0x3868692bU,
          0x8b0b094aU, 0xd61f0140U, 0x11000420U, 0xd65f03c0U, 0x11000820U, 0xd65f03c0U, 0x11000c20U,
          0xd65f03c0U, 0x11001020U, 0xd65f03c0U, 0x12800000U, 0xd65f03c0U};
}

TEST(Cfg, AArch64GccShapedJumpTableIsRecovered) {
  const auto dispatch = aarch64_dispatch_image(gcc_dispatch(), {0x00, 0x02, 0x04, 0x06});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& cfg = result.value().cfg;
  ASSERT_EQ(cfg.jump_tables.size(), 1U);
  const auto& table = cfg.jump_tables.front();
  EXPECT_EQ(table.jump_address, 0x1024U);
  EXPECT_EQ(table.check_address, 0x1000U);
  EXPECT_EQ(table.default_target, 0x1008U);
  EXPECT_EQ(table.targets, (std::vector<std::uint64_t>{0x1028U, 0x1030U, 0x1038U, 0x1040U}));
  for (const std::uint64_t target : table.targets) {
    const CfgEdge* edge = edge_between(cfg, 0x1024, target);
    ASSERT_NE(edge, nullptr) << "no jump-table edge to " << target;
    EXPECT_EQ(edge->kind, CfgEdgeKind::JumpTable);
  }
}

/// gcc_dispatch() with 16-bit entries: `ldrh w2, [x2, w0, uxtw #1]` and
/// `add x2, x0, w2, sxth #2` replace the byte load and the sxtb add.
std::vector<std::uint32_t> gcc_halfword_dispatch() {
  std::vector<std::uint32_t> words = gcc_dispatch();
  words[6] = 0x78605842U;
  words[8] = 0x8b22a802U;
  return words;
}

/// The four targets of gcc_dispatch(), from a table at 0x2010 read with the
/// image's byte order.
void expect_four_target_table(const AArch64DispatchImage& dispatch) {
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& cfg = result.value().cfg;
  ASSERT_EQ(cfg.jump_tables.size(), 1U);
  const auto& table = cfg.jump_tables.front();
  EXPECT_EQ(table.targets, (std::vector<std::uint64_t>{0x1028U, 0x1030U, 0x1038U, 0x1040U}));
  for (const std::uint64_t target : table.targets) {
    const CfgEdge* edge = edge_between(cfg, 0x1024, target);
    ASSERT_NE(edge, nullptr) << "no jump-table edge to " << target;
    EXPECT_EQ(edge->kind, CfgEdgeKind::JumpTable);
  }
}

TEST(Cfg, AArch64HalfwordTableIsRecoveredInLittleEndian) {
  expect_four_target_table(aarch64_dispatch_image(
      gcc_halfword_dispatch(), {0x00, 0x00, 0x02, 0x00, 0x04, 0x00, 0x06, 0x00}));
}

TEST(Cfg, AArch64HalfwordTableIsRecoveredInBigEndian) {
  // Big-endian image: the instruction words and the 16-bit entries are both
  // big-endian. Reading the entries little-endian would give 0x0200 for the second
  // entry, which is not an instruction start, so no table would be recovered.
  expect_four_target_table(aarch64_dispatch_image(gcc_halfword_dispatch(),
                                                  {0x00, 0x00, 0x00, 0x02, 0x00, 0x04, 0x00, 0x06},
                                                  donkey::Endian::Big));
}

TEST(Cfg, AArch64ClangShapedJumpTableIsRecovered) {
  const auto dispatch = aarch64_dispatch_image(clang_dispatch(), {0x00, 0x02, 0x04, 0x06});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& cfg = result.value().cfg;
  ASSERT_EQ(cfg.jump_tables.size(), 1U);
  const auto& table = cfg.jump_tables.front();
  EXPECT_EQ(table.jump_address, 0x1020U);
  EXPECT_EQ(table.check_address, 0x1000U);
  EXPECT_EQ(table.default_target, 0x1044U);
  EXPECT_EQ(table.targets, (std::vector<std::uint64_t>{0x1024U, 0x102cU, 0x1034U, 0x103cU}));
}

/// clang_dispatch() as LLD links it. LLD relaxes the `adrp` and the `add` that
/// form the table address into a `nop` and an `adr` that reaches the same address,
/// because the table is within 1 MiB of the code. FreeBSD arm64 links this way.
std::vector<std::uint32_t> lld_clang_dispatch() {
  std::vector<std::uint32_t> words = clang_dispatch();
  words[3] = 0xd503201fU;  // nop, in place of `adrp x9`
  words[4] = 0x10008009U;  // adr x9, 0x2010, at 0x1010, in place of `add x9, x9, #...`
  return words;
}

// The same table and targets as the Clang-shaped test: relaxation changes the
// instructions that compute the base, not the code's addresses or the table.
TEST(Cfg, AArch64LinkerRelaxedClangTableIsRecovered) {
  const auto dispatch = aarch64_dispatch_image(lld_clang_dispatch(), {0x00, 0x02, 0x04, 0x06});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& cfg = result.value().cfg;
  ASSERT_EQ(cfg.jump_tables.size(), 1U);
  const auto& table = cfg.jump_tables.front();
  EXPECT_EQ(table.jump_address, 0x1020U);
  EXPECT_EQ(table.check_address, 0x1000U);
  EXPECT_EQ(table.default_target, 0x1044U);
  EXPECT_EQ(table.targets, (std::vector<std::uint64_t>{0x1024U, 0x102cU, 0x1034U, 0x103cU}));
}

// `b.hi` takes its branch when the selector is out of range, so a table behind
// its taken edge is on the wrong side and must not be recovered.
TEST(Cfg, AArch64TableOnTheOutOfRangeSideIsNotRecovered) {
  const auto dispatch = aarch64_dispatch_image(gcc_dispatch(0x54000068U), {0x00, 0x02, 0x04, 0x06});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().cfg.jump_tables.empty());
}

// An entry that lands outside the code is not an instruction start, so the
// whole table is unproven and no table is recovered.
TEST(Cfg, AArch64TableEntryOutsideTheCodeIsNotRecovered) {
  const auto dispatch = aarch64_dispatch_image(gcc_dispatch(), {0x00, 0x02, 0x04, 0x40});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().cfg.jump_tables.empty());
}

/// An x86-64 two-case switch at 0x1000 in one 0x100-byte section. `slice` is the 8 bytes at
/// 0x1005 between `cmp edi, 1; ja 0x1020` and the cases, ending in an indirect jump. The cases
/// are at 0x1013 and 0x1019, the default at 0x1020, and the table of two 8-byte addresses at
/// 0x1080.
struct X86Dispatch {
  BinaryImage image;
  std::vector<std::byte> data;
};

X86Dispatch x86_dispatch(std::initializer_list<std::uint8_t> slice) {
  X86Dispatch out;
  out.data.assign(0x100, std::byte{0x90});
  std::vector<std::uint8_t> code = {0x83, 0xff, 0x01, 0x77, 0x1b};  // cmp edi, 1; ja 0x1020
  code.insert(code.end(), slice.begin(), slice.end());
  const std::uint8_t cases[] = {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3,   // 0x1013: mov eax, 1; ret
                                0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3};  // 0x1019: mov eax, 2; ret
  code.insert(code.end(), std::begin(cases), std::end(cases));
  EXPECT_EQ(code.size(), 0x1fU);
  code.push_back(0x90);                         // 0x101f: nop
  code.insert(code.end(), {0x31, 0xc0, 0xc3});  // 0x1020: xor eax, eax; ret
  for (std::size_t i = 0; i < code.size(); ++i) {
    out.data[i] = static_cast<std::byte>(code[i]);
  }
  for (const std::uint64_t entry : {0x1013ULL, 0x1019ULL}) {
    const std::size_t at = entry == 0x1013 ? 0x80 : 0x88;
    for (std::size_t i = 0; i < 8; ++i) {
      out.data[at + i] = static_cast<std::byte>((entry >> (8U * i)) & 0xffU);
    }
  }
  out.image = synthetic_image(out.data.size());
  return out;
}

std::vector<std::uint64_t> x86_table_targets(const X86Dispatch& dispatch) {
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
  if (!result.has_value() || result.value().cfg.jump_tables.size() != 1) {
    return {};
  }
  return result.value().cfg.jump_tables.front().targets;
}

// On x86, a 32-bit shift masks the count by 31 (not 63): `shl eax, 32` and `shr eax, 32` leave
// `eax` unchanged instead of shifting all bits out.
TEST(Cfg, X86TableSliceMasks32BitShiftCountsBy31) {
  const std::vector<std::uint64_t> expected = {0x1013, 0x1019};
  // mov eax, edi; shl eax, 32; jmp [rax*8+0x1080]; nop; nop
  EXPECT_EQ(x86_table_targets(x86_dispatch({0x89, 0xf8, 0xc1, 0xe0, 0x20, 0xff, 0x24, 0xc5, 0x80,
                                            0x10, 0x00, 0x00, 0x90, 0x90})),
            expected);
  // mov eax, edi; shr eax, 32; jmp [rax*8+0x1080]; nop; nop
  EXPECT_EQ(x86_table_targets(x86_dispatch({0x89, 0xf8, 0xc1, 0xe8, 0x20, 0xff, 0x24, 0xc5, 0x80,
                                            0x10, 0x00, 0x00, 0x90, 0x90})),
            expected);
}

// `lea` ignores a segment override, so `lea rdx, fs:[rip+table]` still gives the table's
// address, as the unprefixed `lea` does.
TEST(Cfg, X86SegmentPrefixedLeaStillAddressesTheTable) {
  const std::vector<std::uint64_t> expected = {0x1013, 0x1019};
  // nop; lea rdx, [rip+0x73]; jmp [rdx+rdi*8]. Either lea ends at 0x100d, so a displacement
  // of 0x73 reaches 0x1080.
  EXPECT_EQ(x86_table_targets(x86_dispatch({0x90, 0x48, 0x8d, 0x15, 0x73, 0x00, 0x00, 0x00, 0xff,
                                            0x24, 0xfa, 0x90, 0x90, 0x90})),
            expected);
  // lea rdx, fs:[rip+0x73]; jmp [rdx+rdi*8]
  EXPECT_EQ(x86_table_targets(x86_dispatch({0x64, 0x48, 0x8d, 0x15, 0x73, 0x00, 0x00, 0x00, 0xff,
                                            0x24, 0xfa, 0x90, 0x90, 0x90})),
            expected);
}

// A spilled index read back through fs is thread-block memory, not the stack slot it was
// spilled to: its value is unknown, so no table is recovered.
TEST(Cfg, X86SegmentedReloadIsNotTheSpilledStackSlot) {
  // mov [rbp-8], edi; nop; mov eax, [rbp-8]; jmp [rax*8+0x1080]
  EXPECT_EQ(x86_table_targets(x86_dispatch({0x89, 0x7d, 0xf8, 0x90, 0x8b, 0x45, 0xf8, 0xff, 0x24,
                                            0xc5, 0x80, 0x10, 0x00, 0x00})),
            (std::vector<std::uint64_t>{0x1013, 0x1019}));
  // mov [rbp-8], edi; mov eax, fs:[rbp-8]; jmp [rax*8+0x1080]
  auto segmented = x86_dispatch(
      {0x89, 0x7d, 0xf8, 0x64, 0x8b, 0x45, 0xf8, 0xff, 0x24, 0xc5, 0x80, 0x10, 0x00, 0x00});
  auto result = donkey::analyze(segmented.image, segmented.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().cfg.jump_tables.empty());
}

/// An x86-64 switch at 0x1000 whose two-entry jump table sits in `.text` after the function, at
/// 0x1080 (G24-T5). Case 0 is at 0x1055, so the table's first bytes are `55 10 ...`, which decode
/// as `push rbp`: the gap-start heuristic would seed a function at 0x1080, because the table
/// follows the default block's `ret` and padding. A plain function follows the table at 0x1090,
/// which gives that walk a terminator. Case 1 is at 0x10b0, so its entry starts with a valid
/// opcode (`b0` is `mov al, imm8`) and the run through the table is contiguous.
struct X86TextTable {
  BinaryImage image;
  std::vector<std::byte> data;
};

/// An x86-64 indirect call at 0x100c through a four-entry table at 0x1080, indexed by the
/// `cmp edi, 3; ja 0x1040` bounds check, with the base in rax from a `lea`.
struct X86IndirectCall {
  BinaryImage image;
  std::vector<std::byte> data;
};

constexpr std::uint64_t kTextTableAddress = 0x1080;
constexpr std::uint64_t kTextTableEnd = 0x1090;

X86TextTable x86_text_table() {
  X86TextTable out;
  out.data.assign(0x100, std::byte{0x90});
  const auto put = [&](std::size_t at, std::initializer_list<std::uint8_t> bytes) {
    for (const std::uint8_t byte : bytes) {
      out.data[at++] = static_cast<std::byte>(byte);
    }
  };
  put(0x00, {0x83, 0xff, 0x01});                          // 0x1000: cmp edi, 1
  put(0x03, {0x77, 0x6b});                                // 0x1003: ja 0x1070
  put(0x05, {0x48, 0x8d, 0x15, 0x74, 0x00, 0x00, 0x00});  // 0x1005: lea rdx, [rip+0x74]
  put(0x0c, {0xff, 0x24, 0xfa});                          // 0x100c: jmp [rdx+rdi*8]
  put(0x55, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // 0x1055: mov eax, 1; ret
  put(0x70, {0x31, 0xc0, 0xc3});                          // 0x1070: xor eax, eax; ret
  const std::uint64_t entries[] = {0x1055, 0x10b0};
  for (std::size_t i = 0; i < 2; ++i) {
    for (std::size_t b = 0; b < 8; ++b) {
      out.data[kTextTableAddress - 0x1000 + i * 8 + b] =
          static_cast<std::byte>((entries[i] >> (8 * b)) & 0xff);
    }
  }
  put(0x90, {0x55, 0x48, 0x89, 0xe5, 0xb8, 0x07, 0x00, 0x00, 0x00, 0x5d, 0xc3});
  put(0xb0, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});  // 0x10b0: mov eax, 2; ret
  out.image = synthetic_image(out.data.size());
  return out;
}

X86IndirectCall x86_indirect_call(std::initializer_list<std::uint64_t> entries) {
  X86IndirectCall out;
  out.data.assign(0x100, std::byte{0x90});
  const auto put = [&out](std::size_t offset, std::initializer_list<std::uint8_t> bytes) {
    std::size_t i = 0;
    for (const std::uint8_t byte : bytes) {
      out.data[offset + i++] = static_cast<std::byte>(byte);
    }
  };
  put(0x000, {0x83, 0xff, 0x03});                          // cmp edi, 3
  put(0x003, {0x77, 0x3b});                                // ja 0x1040
  put(0x005, {0x48, 0x8d, 0x05, 0x74, 0x00, 0x00, 0x00});  // lea rax, [rip+0x74]
  put(0x00c, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  put(0x00f, {0xc3});                                      // ret
  put(0x020, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // mov eax, 1; ret
  put(0x030, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // mov eax, 2; ret
  put(0x040, {0x31, 0xc0, 0xc3});                          // xor eax, eax; ret
  std::size_t index = 0;
  for (const std::uint64_t entry : entries) {
    for (std::size_t i = 0; i < 8; ++i) {
      out.data[0x80 + index * 8 + i] = static_cast<std::byte>((entry >> (8U * i)) & 0xffU);
    }
    ++index;
  }
  out.image = synthetic_image(out.data.size());
  // The table's entries are function starts, as real entries are: a target is only a target
  // when the analysis found a function there (G21-T6-S2). An entry outside the image is not.
  for (const std::uint64_t entry : std::set<std::uint64_t>(entries.begin(), entries.end())) {
    if (entry < 0x1000 || entry >= 0x1000 + out.data.size()) {
      continue;
    }
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(entry);
    symbol.address = entry;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    out.image.symbols.push_back(symbol);
  }
  return out;
}

/// The measurement G24-T5 is about: how many functions have a block that includes any byte of
/// [begin, end).
std::size_t functions_covering(const donkey::AnalysisResult& result, std::uint64_t begin,
                               std::uint64_t end) {
  std::size_t count = 0;
  for (const donkey::Function& function : result.functions) {
    bool covers = false;
    for (const BasicBlock& block : result.cfg.blocks) {
      if (block.function == function.id && block.address < end && begin < block.end_address) {
        covers = true;
      }
    }
    if (covers) {
      ++count;
    }
  }
  return count;
}

// A jump table placed in .text after its function is data (G24-T5). Its bytes are not decoded as
// instructions, and no function's blocks include them: in particular the gap-start heuristic does
// not seed a function at `push rbp` read from the first table entry.
TEST(Cfg, X86JumpTableInTextIsDataNotCode) {
  const X86TextTable fixture = x86_text_table();
  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_EQ(analysis.cfg.jump_tables.size(), 1U);
  const donkey::JumpTable& table = analysis.cfg.jump_tables.front();
  EXPECT_EQ(table.targets, (std::vector<std::uint64_t>{0x1055, 0x10b0}));
  EXPECT_EQ(table.table_address, kTextTableAddress);
  EXPECT_EQ(table.entry_size, 8U);

  EXPECT_EQ(functions_covering(analysis, kTextTableAddress, kTextTableEnd), 0U);
  for (const donkey::Instruction& instruction : analysis.instructions) {
    EXPECT_TRUE(instruction.address >= kTextTableEnd ||
                instruction.address + instruction.length <= kTextTableAddress)
        << "instruction at 0x" << std::hex << instruction.address << " overlaps the jump table";
  }
}

/// An AArch64 image whose GCC-shaped dispatch is `gcc_dispatch()`, but whose byte table is in
/// `.text` at 0x1080 (G24-T5): the `adrp`/`add` that form the table address are adjusted from
/// 0x2010 to 0x1000 + 0x80. On AArch64 the compiler embeds the table in the code section.
struct AArch64TextTable {
  BinaryImage image;
  std::vector<std::byte> data;
};

AArch64TextTable aarch64_text_table() {
  AArch64TextTable out;
  out.data.assign(0x100, std::byte{0});
  std::vector<std::uint32_t> words = gcc_dispatch();
  words[4] = 0x90000002U;  // adrp x2, 0x1000
  words[5] = 0x91020042U;  // add x2, x2, #0x80
  for (std::size_t i = 0; i < words.size(); ++i) {
    for (std::size_t b = 0; b < 4; ++b) {
      out.data[i * 4 + b] = static_cast<std::byte>((words[i] >> (8 * b)) & 0xff);
    }
  }
  const std::uint8_t table[] = {0x00, 0x02, 0x04, 0x06};
  for (std::size_t i = 0; i < sizeof(table); ++i) {
    out.data[0x80 + i] = static_cast<std::byte>(table[i]);
  }
  BinaryImage& image = out.image;
  image.path = "<synthetic>";
  image.architecture = Architecture::AArch64;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = out.data.size();
  image.entry_point = 0x1000;
  Section text;
  text.id = donkey::SectionId{1};
  text.name = ".text";
  text.type = "synthetic";
  text.file_offset = 0;
  text.file_size = out.data.size();
  text.address = 0x1000;
  text.virtual_size = out.data.size();
  text.readable = true;
  text.executable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  donkey::Segment segment;
  segment.index = 0;
  segment.name = ".text";
  segment.file_offset = 0;
  segment.file_size = out.data.size();
  segment.virtual_address = 0x1000;
  segment.virtual_size = out.data.size();
  segment.readable = true;
  segment.executable = true;
  image.segments.push_back(segment);
  return out;
}

// The AArch64 reader records the entries it loads, so a table in .text is excluded there too.
TEST(Cfg, AArch64JumpTableInTextIsDataNotCode) {
  const AArch64TextTable fixture = aarch64_text_table();
  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_EQ(analysis.cfg.jump_tables.size(), 1U);
  const donkey::JumpTable& table = analysis.cfg.jump_tables.front();
  EXPECT_EQ(table.targets, (std::vector<std::uint64_t>{0x1028, 0x1030, 0x1038, 0x1040}));
  EXPECT_EQ(table.table_address, 0x1080U);
  EXPECT_EQ(table.entry_size, 1U);
  for (const donkey::Instruction& instruction : analysis.instructions) {
    EXPECT_TRUE(instruction.address >= 0x1084 || instruction.address + instruction.length <= 0x1080)
        << "instruction at 0x" << std::hex << instruction.address << " overlaps the jump table";
  }
}

/// An image whose one executable section is `size` bytes at 0x1000, filled with `fill`.
struct CodeImage {
  BinaryImage image;
  std::vector<std::byte> data;
};

CodeImage code_image(Architecture architecture, std::size_t size, std::uint8_t fill) {
  CodeImage out;
  out.data.assign(size, static_cast<std::byte>(fill));
  BinaryImage& image = out.image;
  image.path = "<synthetic>";
  image.architecture = architecture;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = 64;
  image.file_size = size;
  image.entry_point = 0x1000;
  Section text;
  text.id = donkey::SectionId{1};
  text.name = ".text";
  text.type = "synthetic";
  text.file_offset = 0;
  text.file_size = size;
  text.address = 0x1000;
  text.virtual_size = size;
  text.readable = true;
  text.executable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  donkey::Segment segment;
  segment.index = 0;
  segment.name = ".text";
  segment.file_offset = 0;
  segment.file_size = size;
  segment.virtual_address = 0x1000;
  segment.virtual_size = size;
  segment.readable = true;
  segment.executable = true;
  image.segments.push_back(segment);
  return out;
}

CodeImage aarch64_code_image(std::size_t size) {
  CodeImage out = code_image(Architecture::AArch64, size, 0);
  for (std::size_t offset = 0; offset + 4 <= size; offset += 4) {
    const std::uint32_t nop = 0xd503201fU;  // nop
    for (std::size_t i = 0; i < 4; ++i) {
      out.data[offset + i] = static_cast<std::byte>((nop >> (8 * i)) & 0xff);
    }
  }
  return out;
}

void put_bytes(std::vector<std::byte>& data, std::size_t offset,
               std::initializer_list<std::uint8_t> bytes) {
  for (const std::uint8_t byte : bytes) {
    data[offset++] = static_cast<std::byte>(byte);
  }
}

void put_word(std::vector<std::byte>& data, std::size_t offset, std::uint32_t word) {
  for (std::size_t i = 0; i < 4; ++i) {
    data[offset + i] = static_cast<std::byte>((word >> (8 * i)) & 0xff);
  }
}

void put_qword(std::vector<std::byte>& data, std::size_t offset, std::uint64_t word) {
  for (std::size_t i = 0; i < 8; ++i) {
    data[offset + i] = static_cast<std::byte>((word >> (8 * i)) & 0xff);
  }
}

/// True when [begin, end) holds no function start, in the seed list or the CFG.
bool no_function_start_in(const donkey::AnalysisResult& result, std::uint64_t begin,
                          std::uint64_t end) {
  for (const donkey::Function& function : result.functions) {
    if (function.address >= begin && function.address < end) {
      return false;
    }
  }
  for (const donkey::Function& function : result.cfg.functions) {
    if (function.address >= begin && function.address < end) {
      return false;
    }
  }
  return true;
}

/// True when no decoded instruction overlaps [begin, end).
bool no_instruction_in(const donkey::AnalysisResult& result, std::uint64_t begin,
                       std::uint64_t end) {
  for (const donkey::Instruction& instruction : result.instructions) {
    if (instruction.address < end && begin < instruction.address + instruction.length) {
      return false;
    }
  }
  return true;
}

// A rip-relative load reads a constant word embedded after its function (G24-T5). The word is
// data: its bytes are not decoded as instructions, and the function seeded at 0x1044 by the call
// is refused, because a start inside the pool does not survive.
TEST(Cfg, X86RipRelativeConstantIsDataNotCode) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x50, 0x90);
  put_bytes(fixture.data, 0x00, {0x48, 0x8b, 0x05, 0x39, 0x00, 0x00, 0x00});  // mov rax, [rip+0x39]
  put_bytes(fixture.data, 0x07, {0xe8, 0x38, 0x00, 0x00, 0x00});              // call 0x1044
  put_bytes(fixture.data, 0x0c, {0xc3});                                      // ret
  put_bytes(fixture.data, 0x40, {0x55, 0x48, 0x89, 0xe5, 0xc3, 0x90, 0x90, 0x90});  // pool
  put_bytes(fixture.data, 0x48, {0xc3});                                            // ret

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_FALSE(analysis.cfg.literal_pools.empty());
  EXPECT_EQ(analysis.cfg.literal_pools.front().address, 0x1040U);
  EXPECT_EQ(analysis.cfg.literal_pools.front().size, 8U);
  EXPECT_TRUE(no_instruction_in(analysis, 0x1040, 0x1048));
  EXPECT_TRUE(no_function_start_in(analysis, 0x1040, 0x1048));
  // The call still proposes 0x1044 as a target; only the pool keeps a function from starting there.
  const CfgEdge* call = edge_between(analysis.cfg, 0x1007, 0x1044);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->kind, CfgEdgeKind::Call);
}

// A `lea` only computes an address; it reads nothing. The function at the address it names stays
// code, unlike the pool of the test above.
TEST(Cfg, X86LeaTargetStaysCode) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x50, 0x90);
  put_bytes(fixture.data, 0x00, {0x48, 0x8d, 0x05, 0x39, 0x00, 0x00, 0x00});  // lea rax, [rip+0x39]
  put_bytes(fixture.data, 0x07, {0xe8, 0x34, 0x00, 0x00, 0x00});              // call 0x1040
  put_bytes(fixture.data, 0x0c, {0xc3});                                      // ret
  put_bytes(fixture.data, 0x40, {0xb8, 0x2a, 0x00, 0x00, 0x00, 0xc3});        // mov eax, 42; ret

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  EXPECT_TRUE(analysis.cfg.literal_pools.empty());
  bool function_at_target = false;
  for (const donkey::Function& function : analysis.functions) {
    function_at_target = function_at_target || function.address == 0x1040;
  }
  EXPECT_TRUE(function_at_target);
  bool decoded_at_target = false;
  for (const donkey::Instruction& instruction : analysis.instructions) {
    decoded_at_target = decoded_at_target || instruction.address == 0x1040;
  }
  EXPECT_TRUE(decoded_at_target);
}

// A `lea` of a pool address followed by a load through that register proves the word too.
TEST(Cfg, X86LeaThenLoadIsDataNotCode) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x50, 0x90);
  put_bytes(fixture.data, 0x00, {0x48, 0x8d, 0x05, 0x39, 0x00, 0x00, 0x00});  // lea rax, [rip+0x39]
  put_bytes(fixture.data, 0x07, {0x8b, 0x10});                                // mov edx, [rax]
  put_bytes(fixture.data, 0x09, {0xc3});                                      // ret
  put_bytes(fixture.data, 0x40, {0xb8, 0x2a, 0x00, 0x00});                    // pool

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_FALSE(analysis.cfg.literal_pools.empty());
  EXPECT_EQ(analysis.cfg.literal_pools.front().address, 0x1040U);
  EXPECT_EQ(analysis.cfg.literal_pools.front().size, 4U);
  EXPECT_TRUE(no_instruction_in(analysis, 0x1040, 0x1044));
}

// `adr` names a nearby constant directly; the load through the register proves the word.
TEST(Cfg, AArch64AdrRelativeConstantIsDataNotCode) {
  CodeImage fixture = aarch64_code_image(0x50);
  put_word(fixture.data, 0x00, 0x10000240U);  // adr x0, 0x1048
  put_word(fixture.data, 0x04, 0xb9400001U);  // ldr w1, [x0]
  put_word(fixture.data, 0x08, 0xd65f03c0U);  // ret
  put_word(fixture.data, 0x48, 0xd503201fU);  // pool: nop

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_FALSE(analysis.cfg.literal_pools.empty());
  EXPECT_EQ(analysis.cfg.literal_pools.front().address, 0x1048U);
  EXPECT_EQ(analysis.cfg.literal_pools.front().size, 4U);
  EXPECT_TRUE(no_instruction_in(analysis, 0x1048, 0x104c));
}

// A word decoded from a pool that reads real code must not delete that code: the read is
// dropped when the range proving it holds the instruction itself (G24-T5).
TEST(Cfg, AMisdecodedPoolWordDoesNotDeleteCodeItReads) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x50, 0x90);
  // mov eax, [rip+0x3a]: reads the 4-byte pool at 0x1040.
  put_bytes(fixture.data, 0x00, {0x8b, 0x05, 0x3a, 0x00, 0x00, 0x00});
  put_bytes(fixture.data, 0x06, {0x75, 0x38});  // jne 0x1040: the walk enters the pool
  put_bytes(fixture.data, 0x08, {0xc3});        // ret
  put_bytes(fixture.data, 0x20, {0xb8, 0x07, 0x00, 0x00, 0x00, 0xc3});  // mov eax, 7; ret
  // 0x1040: mov rax, [rip-0x27] - it reads 0x1020, real code, but the instruction itself
  // starts inside the pool, so its read is dropped.
  put_bytes(fixture.data, 0x40, {0x48, 0x8b, 0x05, 0xd9, 0xff, 0xff, 0xff});

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_FALSE(analysis.cfg.literal_pools.empty());
  EXPECT_EQ(analysis.cfg.literal_pools.front().address, 0x1040U);
  // The real code the misdecoded word read is still decoded.
  bool decoded_at_target = false;
  for (const donkey::Instruction& instruction : analysis.instructions) {
    decoded_at_target = decoded_at_target || instruction.address == 0x1020;
  }
  EXPECT_TRUE(decoded_at_target);
}

// A read whose word crosses the end of its section is not a pool: the bytes stay code and the
// result says the reference could not be bounded.
TEST(Cfg, X86UnboundedConstantReferenceStaysCode) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x40, 0x90);
  // mov rax, [rip+0x33]: target 0x1007 + 0x33 = 0x103a, an 8-byte read past the section end.
  put_bytes(fixture.data, 0x00, {0x48, 0x8b, 0x05, 0x33, 0x00, 0x00, 0x00});
  put_bytes(fixture.data, 0x07, {0xc3});  // ret

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  EXPECT_TRUE(analysis.cfg.literal_pools.empty());
  EXPECT_TRUE(analysis.partial);
  bool reported = false;
  for (const donkey::Diagnostic& diagnostic : analysis.diagnostics) {
    reported = reported || diagnostic.code == "analysis.literal_pool_ambiguous";
  }
  EXPECT_TRUE(reported);
}

// `ldr x0, #literal` reads the pool after the function (G24-T5): its bytes are data and the
// function seeded at 0x1044 by the `bl` is refused.
TEST(Cfg, AArch64LiteralLoadIsDataNotCode) {
  CodeImage fixture = aarch64_code_image(0x50);
  put_word(fixture.data, 0x00, 0x58000200U);  // ldr x0, #0x1040
  put_word(fixture.data, 0x04, 0x94000010U);  // bl 0x1044
  put_word(fixture.data, 0x08, 0xd65f03c0U);  // ret
  put_word(fixture.data, 0x40, 0xd65f03c0U);  // pool: ret
  put_word(fixture.data, 0x44, 0xd503201fU);  // nop
  put_word(fixture.data, 0x48, 0xd65f03c0U);  // ret

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_FALSE(analysis.cfg.literal_pools.empty());
  EXPECT_EQ(analysis.cfg.literal_pools.front().address, 0x1040U);
  EXPECT_EQ(analysis.cfg.literal_pools.front().size, 8U);
  EXPECT_TRUE(no_instruction_in(analysis, 0x1040, 0x1048));
  EXPECT_TRUE(no_function_start_in(analysis, 0x1040, 0x1048));
}

// The `adrp`/`ldr` pair names the pool through the page register (G24-T5): the 4-byte word at
// 0x1048 is data.
TEST(Cfg, AArch64AdrpRelativeConstantIsDataNotCode) {
  CodeImage fixture = aarch64_code_image(0x50);
  put_word(fixture.data, 0x00, 0x90000001U);  // adrp x1, 0x1000
  put_word(fixture.data, 0x04, 0xb9404821U);  // ldr w1, [x1, #0x48]
  put_word(fixture.data, 0x08, 0xd65f03c0U);  // ret
  put_word(fixture.data, 0x48, 0xd503201fU);  // pool: nop

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  ASSERT_FALSE(analysis.cfg.literal_pools.empty());
  EXPECT_EQ(analysis.cfg.literal_pools.front().address, 0x1048U);
  EXPECT_EQ(analysis.cfg.literal_pools.front().size, 4U);
  EXPECT_TRUE(no_instruction_in(analysis, 0x1048, 0x104c));
}

std::vector<std::uint64_t> indirect_call_edges(const donkey::AnalysisResult& analysis,
                                               std::uint64_t site) {
  std::vector<std::uint64_t> targets;
  for (const donkey::CfgEdge& edge : analysis.cfg.edges) {
    if (edge.from == site && edge.kind == donkey::CfgEdgeKind::Call) {
      targets.push_back(edge.to);
    }
  }
  return targets;
}

std::vector<std::uint64_t> indirect_call_targets(const X86IndirectCall& dispatch) {
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
  if (!result.has_value()) {
    return {};
  }
  return indirect_call_edges(result.value(), 0x100c);
}

/// The joined record at `site`, if the analysis made one.
std::optional<donkey::IndirectCallTargets> joined_record(const donkey::AnalysisResult& analysis,
                                                         std::uint64_t site) {
  const donkey::IndirectCallTargets* record = analysis.cfg.indirect_call_at(site);
  if (record == nullptr) {
    return std::nullopt;
  }
  return *record;
}

TEST(Cfg, X86IndirectCallThroughABoundedTableGetsItsTargets) {
  const X86IndirectCall dispatch = x86_indirect_call({0x1020, 0x1030, 0x1040, 0x1040});
  EXPECT_EQ(indirect_call_targets(dispatch), (std::vector<std::uint64_t>{0x1020, 0x1030, 0x1040}));
  // The lift's census says the call's targets were proven, and lists them as functions
  // (G21-T6-S1).
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* entry = nullptr;
  for (const donkey::Function& function : result.value().functions) {
    if (function.address == 0x1000) {
      entry = &function;
    }
  }
  ASSERT_NE(entry, nullptr);
  auto lifted = donkey::lift_function(dispatch.image, result.value(), *entry);
  ASSERT_TRUE(lifted.has_value()) << lifted.diagnostic().message;
  // G21-T6-S3: when the record is complete and every target's summary agrees, the
  // call resolves: it leaves the unresolved census and carries the proven set and an
  // inferred signature (its operand is never rewritten to a direct one).
  EXPECT_TRUE(lifted.value().unresolved_calls.empty());
  const donkey::IrStatement* resolved = nullptr;
  for (const donkey::IrBlock& block : lifted.value().blocks) {
    for (const donkey::IrStatement& statement : block.statements) {
      if (!statement.indirect_targets.empty()) {
        resolved = &statement;
      }
    }
  }
  ASSERT_NE(resolved, nullptr);
  EXPECT_TRUE(resolved->signature_inferred);
  EXPECT_EQ(resolved->indirect_targets, (std::vector<std::uint64_t>{0x1020, 0x1030, 0x1040}));
  // The join-aware record (G21-T6-S2) agrees with the proven targets.
  auto record_result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(record_result.has_value()) << record_result.diagnostic().message;
  const auto record = joined_record(record_result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1020, 0x1030, 0x1040}));
}

TEST(Cfg, X86IndirectCallWithOneBadEntryIsNotComplete) {
  // The second entry is outside the image: the record keeps the proven targets as a lower
  // bound, but an incomplete record resolves no edge (G21-T6-S2), and the function is
  // marked estimated.
  const X86IndirectCall dispatch = x86_indirect_call({0x1020, 0x2000, 0x1040, 0x1040});
  EXPECT_TRUE(indirect_call_targets(dispatch).empty());
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1020, 0x1040}));
  bool estimated = false;
  for (const donkey::Function& function : result.value().cfg.functions) {
    if (function.address == 0x1000) {
      estimated = function.estimated;
    }
  }
  EXPECT_TRUE(estimated);
}

/// An AArch64 image whose `.text` is `words` at 0x1000 (padded with `ret`) and whose table at
/// 0x2010 holds `entries` as `entry_size`-byte values, for the indirect-call tests (G24-T7).
AArch64DispatchImage aarch64_call_image(const std::vector<std::uint32_t>& words,
                                        std::initializer_list<std::uint64_t> entries,
                                        std::size_t entry_size = 8) {
  std::vector<std::uint32_t> text = words;
  // ret: every table entry address is a decoded instruction. Never truncates a dispatch.
  text.resize(std::max<std::size_t>(text.size(), 32), 0xd65f03c0U);
  std::vector<std::uint8_t> table;
  for (const std::uint64_t entry : entries) {
    for (std::size_t i = 0; i < entry_size; ++i) {
      table.push_back(static_cast<std::uint8_t>((entry >> (8U * i)) & 0xffU));
    }
  }
  return aarch64_dispatch_image(text, table);
}

std::vector<std::uint64_t> aarch64_call_targets(
    const AArch64DispatchImage& dispatch, std::uint64_t call_address,
    const std::vector<std::uint64_t>& function_starts = {}) {
  donkey::AnalysisOptions options;
  options.user_function_starts = function_starts;
  auto result = donkey::analyze(dispatch.image, dispatch.data, options);
  EXPECT_TRUE(result.has_value()) << result.diagnostic().message;
  std::vector<std::uint64_t> targets;
  if (!result.has_value()) {
    return targets;
  }
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    if (edge.from == call_address && edge.kind == donkey::CfgEdgeKind::Call) {
      targets.push_back(edge.to);
    }
  }
  return targets;
}

bool function_estimated(const donkey::AnalysisResult& analysis, std::uint64_t address) {
  for (const donkey::Function& function : analysis.cfg.functions) {
    if (function.address == address) {
      return function.estimated;
    }
  }
  return false;
}

// cmp w0, #3; b.hi 0x1018; adrp x2, 0x2000; add x2, x2, #0x10;
// ldr x1, [x2, w0, uxtw #3]; blr x1; ret
TEST(Cfg, AArch64IndirectCallThroughABoundedTableGetsItsTargets) {
  const AArch64DispatchImage dispatch = aarch64_call_image(
      {0x71000c1fU, 0x540000a8U, 0xb0000002U, 0x91004042U, 0xf8605841U, 0xd63f0020U},
      {0x1020, 0x1030, 0x1040, 0x1040});
  EXPECT_EQ(aarch64_call_targets(dispatch, 0x1014),
            (std::vector<std::uint64_t>{0x1020, 0x1030, 0x1040}));
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_FALSE(function_estimated(result.value(), 0x1000));
}

// cmp w0, #3; b.hi 0x1020; adrp x2, 0x2000; add x2, x2, #0x10; adrp x3, 0x1000;
// ldrsw x1, [x2, w0, uxtw #2]; add x1, x3, x1; blr x1: the table holds signed 32-bit offsets.
TEST(Cfg, AArch64IndirectCallThroughASignedOffsetTableGetsItsTargets) {
  const AArch64DispatchImage dispatch =
      aarch64_call_image({0x71000c1fU, 0x540000e8U, 0xb0000002U, 0x91004042U, 0x90000003U,
                          0xb8a05841U, 0x8b010061U, 0xd63f0020U},
                         {0x20, 0x30, 0x40, 0x40}, 4);
  // The offsets are not pointers, so the targets are function starts only by the user's word:
  // a value that is not a function start is no target (G21-T6-S2).
  EXPECT_EQ(aarch64_call_targets(dispatch, 0x101c, {0x1020, 0x1030, 0x1040}),
            (std::vector<std::uint64_t>{0x1020, 0x1030, 0x1040}));
  EXPECT_TRUE(aarch64_call_targets(dispatch, 0x101c).empty());
}

TEST(Cfg, AArch64IndirectCallWithOneBadEntryKeepsTheProvenOnes) {
  // The second entry is in .rodata, not code: it is dropped and the record keeps the others as
  // a lower bound. The joined record is then incomplete, so no Call edge is added (G21-T6-S2),
  // and the function is marked estimated.
  const AArch64DispatchImage dispatch = aarch64_call_image(
      {0x71000c1fU, 0x540000a8U, 0xb0000002U, 0x91004042U, 0xf8605841U, 0xd63f0020U},
      {0x1020, 0x2000, 0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1014);
  ASSERT_TRUE(record.has_value());
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1020, 0x1040, 0x1050}));
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1014).empty());
  EXPECT_TRUE(function_estimated(result.value(), 0x1000));
}

TEST(Cfg, AArch64IndirectCallWithoutABoundGetsNoTargets) {
  // adrp x2, 0x2000; add x2, x2, #0x10; ldr x1, [x2, w0, uxtw #3]; blr x1: no bounds check.
  EXPECT_EQ(
      aarch64_call_targets(aarch64_call_image({0xb0000002U, 0x91004042U, 0xf8605841U, 0xd63f0020U},
                                              {0x1020, 0x1030}),
                           0x100c),
      (std::vector<std::uint64_t>{}));
  // cmp w0, #3; b.hi 0x101c; adrp x2, 0x2000; add x2, x2, #0x10;
  // ldr x1, [x2, w0, uxtw #3]; mov w0, #1; blr x1: the index is rewritten before the call. The
  // table has all four bounded entries, valid code, so only the rewrite guard keeps edges out.
  const AArch64DispatchImage rewritten = aarch64_call_image(
      {0x71000c1fU, 0x540000c8U, 0xb0000002U, 0x91004042U, 0xf8605841U, 0x52800020U, 0xd63f0020U},
      {0x1020, 0x1030, 0x1040, 0x1040});
  EXPECT_TRUE(aarch64_call_targets(rewritten, 0x1018).empty());
  auto result = donkey::analyze(rewritten.image, rewritten.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1018);
  ASSERT_TRUE(record.has_value());
  EXPECT_TRUE(record->targets.empty());
}

// A `br` that is not a table dispatch stays unresolved: the block keeps its Indirect edge with
// no target, and no jump table is invented.
// The compare bounds w0 only, so an x0 index (all 64 bits, which the compare does not bound)
// must not be read as the bounded table index.
TEST(Cfg, AArch64IndirectCallIndexWiderThanTheComparedRegisterGetsNoTargets) {
  // cmp w0, #3; b.hi 0x1018; adrp x2, 0x2000; add x2, x2, #0x10; ldr x1, [x2, x0, lsl #3]; blr x1
  const AArch64DispatchImage dispatch = aarch64_call_image(
      {0x71000c1fU, 0x540000a8U, 0xb0000002U, 0x91004042U, 0xf8607841U, 0xd63f0020U},
      {0x1020, 0x1030, 0x1040, 0x1040});
  EXPECT_TRUE(aarch64_call_targets(dispatch, 0x1014).empty());
}

TEST(Cfg, AArch64IndirectJumpThroughANonTableStaysUnresolved) {
  // adrp x2, 0x2000; add x2, x2, #0x10; cmp w0, #3; b.hi 0x1010; br x2; ret
  const AArch64DispatchImage dispatch =
      aarch64_call_image({0xb0000002U, 0x91004042U, 0x71000c1fU, 0x54000028U, 0xd61f0040U}, {});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().cfg.jump_tables.empty());
  bool indirect = false;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    EXPECT_FALSE(edge.from == 0x1010 && edge.kind == donkey::CfgEdgeKind::JumpTable);
    if (edge.from == 0x1010 && edge.kind == donkey::CfgEdgeKind::Indirect) {
      indirect = true;
      EXPECT_EQ(edge.to, 0U);
    }
  }
  EXPECT_TRUE(indirect);
}

// A table in a writable section is a guess: a runtime store could change it. PT_GNU_RELRO
// does not remove that doubt for the file bytes: the loader applies relocations the reader
// never saw, so a slot's file value can name the wrong function (G21-T6-S2 review).
TEST(Cfg, AWritableTableIsNotReadEvenWhenRelro) {
  X86IndirectCall dispatch = x86_indirect_call({0x1020, 0x1030, 0x1040, 0x1040});
  for (donkey::Section& section : dispatch.image.sections) {
    section.writable = true;
  }
  EXPECT_TRUE(indirect_call_targets(dispatch).empty());
  for (donkey::Section& section : dispatch.image.sections) {
    section.read_only_after_relocation = true;
  }
  EXPECT_TRUE(indirect_call_targets(dispatch).empty());
}

/// An x86-64 function at 0x1000 with two paths to the indirect call at 0x1011: the fall-through
/// path loads table A, the taken path (`ja` at 0x1003) loads table B, leaves the base unknown, or
/// loops back. `cmp edi, 3; ja 0x1030` bounds the call's index on either path.
struct X86JoinedCall {
  BinaryImage image;
  std::vector<std::byte> data;
};

enum class JoinedPath : std::uint8_t { TableB, Unknown, Loop };

X86JoinedCall x86_joined_call(std::initializer_list<std::uint64_t> table_a,
                              std::initializer_list<std::uint64_t> table_b, JoinedPath path) {
  X86JoinedCall out;
  out.data.assign(0x100, std::byte{0x90});
  put_bytes(out.data, 0x000, {0x83, 0xff, 0x01});                          // cmp edi, 1
  put_bytes(out.data, 0x003, {0x77, 0x1b});                                // ja 0x1020
  put_bytes(out.data, 0x005, {0x48, 0x8d, 0x05, 0x74, 0x00, 0x00, 0x00});  // lea rax, [rip+0x74]
  put_bytes(out.data, 0x00c, {0x83, 0xff, 0x03});                          // cmp edi, 3
  put_bytes(out.data, 0x00f, {0x77, 0x1f});                                // ja 0x1030
  put_bytes(out.data, 0x011, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  put_bytes(out.data, 0x014, {0xc3});                                      // ret
  if (path == JoinedPath::Unknown) {
    put_bytes(out.data, 0x020, {0x48, 0x89, 0xf8});  // mov rax, rdi
    put_bytes(out.data, 0x023, {0xeb, 0xe7});        // jmp 0x100c
  } else if (path == JoinedPath::Loop) {
    put_bytes(out.data, 0x020, {0xeb, 0xfe});  // jmp 0x1020
  } else {
    put_bytes(out.data, 0x020, {0x48, 0x8d, 0x05, 0x79, 0x00, 0x00, 0x00});  // lea rax, [rip+0x79]
    put_bytes(out.data, 0x027, {0xeb, 0xe3});                                // jmp 0x100c
  }
  put_bytes(out.data, 0x030, {0x31, 0xc0, 0xc3});                    // xor eax, eax; ret
  put_bytes(out.data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});  // 0x1040: mov eax, 1; ret
  put_bytes(out.data, 0x050, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});  // 0x1050: mov eax, 2; ret
  std::size_t index = 0;
  for (const std::uint64_t entry : table_a) {
    put_qword(out.data, 0x80 + index * 8, entry);
    ++index;
  }
  index = 0;
  for (const std::uint64_t entry : table_b) {
    put_qword(out.data, 0xa0 + index * 8, entry);
    ++index;
  }
  out.image = synthetic_image(out.data.size());
  for (const std::uint64_t address : {0x1040, 0x1050}) {
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(address);
    symbol.address = address;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    out.image.symbols.push_back(symbol);
  }
  return out;
}

// Two paths prove the same set: the record is the agreement, and it is complete.
TEST(Cfg, JoinedPathsThatAgreeMakeOneCompleteSet) {
  const X86JoinedCall dispatch = x86_joined_call(
      {0x1040, 0x1050, 0x1040, 0x1050}, {0x1050, 0x1040, 0x1050, 0x1040}, JoinedPath::TableB);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1011);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1011),
            (std::vector<std::uint64_t>{0x1040, 0x1050}));
}

// Two paths prove different sets: the record keeps the union as a lower bound, and being
// incomplete it resolves no edge.
TEST(Cfg, JoinedPathsThatDisagreeKeepTheUnionButStayIncomplete) {
  const X86JoinedCall dispatch = x86_joined_call(
      {0x1040, 0x1040, 0x1040, 0x1040}, {0x1050, 0x1050, 0x1050, 0x1050}, JoinedPath::TableB);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1011);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1011).empty());
}

// One path is bounded and the other proves no value: the set is not complete, though the
// bounded path's targets are kept.
TEST(Cfg, ABoundedPathAndAnUnboundedOneAreNotComplete) {
  const X86JoinedCall dispatch =
      x86_joined_call({0x1040, 0x1040, 0x1040, 0x1040}, {}, JoinedPath::Unknown);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1011);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1011).empty());
}

// A path that goes round a loop is cut short: the set may change on the next round, so the
// record is capped and incomplete.
TEST(Cfg, ALoopCapsTheRecord) {
  const X86JoinedCall dispatch =
      x86_joined_call({0x1040, 0x1040, 0x1040, 0x1040}, {}, JoinedPath::Loop);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1011);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
}

/// Two paths set rax to different function addresses and both reach `call rax` at 0x1017.
struct X86JoinedConstantCall {
  BinaryImage image;
  std::vector<std::byte> data;
};

X86JoinedConstantCall x86_joined_constant_call() {
  X86JoinedConstantCall out;
  out.data.assign(0x100, std::byte{0x90});
  put_bytes(out.data, 0x000, {0x83, 0xff, 0x01});  // cmp edi, 1
  put_bytes(out.data, 0x003, {0x77, 0x0b});        // ja 0x1010
  put_bytes(out.data, 0x005,
            {0x48, 0x8d, 0x05, 0x34, 0x00, 0x00, 0x00});  // lea rax, [rip+0x34] -> 0x1040
  put_bytes(out.data, 0x00c, {0xeb, 0x09});               // jmp 0x1017
  put_bytes(out.data, 0x010,
            {0x48, 0x8d, 0x05, 0x39, 0x00, 0x00, 0x00});  // lea rax, [rip+0x39] -> 0x1050
  put_bytes(out.data, 0x017, {0xff, 0xd0});               // call rax
  put_bytes(out.data, 0x019, {0xc3});                     // ret
  put_bytes(out.data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});  // 0x1040: mov eax, 1; ret
  put_bytes(out.data, 0x050, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});  // 0x1050: mov eax, 2; ret
  out.image = synthetic_image(out.data.size());
  for (const std::uint64_t address : {0x1040, 0x1050}) {
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(address);
    symbol.address = address;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    out.image.symbols.push_back(symbol);
  }
  return out;
}

// A call through a register that two paths set to different constants keeps both values as a
// joined, incomplete record: the plan's conservative join rule.
TEST(Cfg, AnIndirectCallThroughAJoinedConstantGetsBothTargets) {
  const X86JoinedConstantCall dispatch = x86_joined_constant_call();
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1017);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1017).empty());
}

// A call clobbers rax: the constant loaded before it is not the value `call rax` reads.
TEST(Cfg, ARegisterReadAcrossACallIsNotItsEarlierConstant) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x100, 0x90);
  put_bytes(fixture.data, 0x00, {0x48, 0xc7, 0xc0, 0x40, 0x10, 0x00, 0x00});  // mov rax, 0x1040
  put_bytes(fixture.data, 0x07, {0xe8, 0x04, 0x00, 0x00, 0x00});              // call 0x1010
  put_bytes(fixture.data, 0x0c, {0xff, 0xd0});                                // call rax
  put_bytes(fixture.data, 0x0e, {0xc3});                                      // ret
  put_bytes(fixture.data, 0x10, {0xc3});                                      // 0x1010: ret
  put_bytes(fixture.data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // 0x1040
  donkey::Symbol symbol;
  symbol.name = "target_0x1040";
  symbol.address = 0x1040;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  fixture.image.symbols.push_back(symbol);

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x100c).empty());
}

/// One straight path to the indirect call at 0x100c: `cmp edi, 0` and `ja` (one in-range index)
/// or `jae` (no in-range index) before it, and a one-entry table at 0x1080.
struct X86LinearCall {
  BinaryImage image;
  std::vector<std::byte> data;
};

X86LinearCall x86_linear_call(std::uint64_t entry, bool no_in_range_index) {
  X86LinearCall out;
  out.data.assign(0x100, std::byte{0x90});
  put_bytes(out.data, 0x000, {0x83, 0xff, 0x00});  // cmp edi, 0
  put_bytes(out.data, 0x003,
            {static_cast<std::uint8_t>(no_in_range_index ? 0x73 : 0x77), 0x0b});  // jae/ja 0x1010
  put_bytes(out.data, 0x005, {0x48, 0x8d, 0x05, 0x74, 0x00, 0x00, 0x00});  // lea rax, [rip+0x74]
  put_bytes(out.data, 0x00c, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  put_bytes(out.data, 0x00f, {0xc3});                                      // ret
  put_bytes(out.data, 0x010, {0x31, 0xc0, 0xc3});                          // xor eax, eax; ret
  put_qword(out.data, 0x080, entry);
  put_bytes(out.data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});  // mov eax, 1; ret
  out.image = synthetic_image(out.data.size());
  donkey::Symbol symbol;
  symbol.name = "target_0x1040";
  symbol.address = 0x1040;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  out.image.symbols.push_back(symbol);
  return out;
}

// One path, one table entry: the record is that one value, complete.
TEST(Cfg, AnIndirectCallThroughALinearChainGetsOneTarget) {
  const X86LinearCall dispatch = x86_linear_call(0x1040, false);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Single);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x100c), (std::vector<std::uint64_t>{0x1040}));
}

// `cmp edi, 0; jae`: no index is in range, so the path proves an empty set. It is known, but
// empty is never complete for a consumer.
TEST(Cfg, AnEmptyProvenSetIsRecordedAsEmpty) {
  const X86LinearCall dispatch = x86_linear_call(0x1040, true);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Empty);
  EXPECT_FALSE(record->complete());
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x100c).empty());
}

// `mov ax, 0x1040` writes only the low half of rax: the preserved bits are unknown, so the
// value after it does not prove the call target, even when 0x1040 is a function start.
TEST(Cfg, APartialWidthDefinitionDoesNotProveTheRegisterTarget) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x100, 0x90);
  put_bytes(fixture.data, 0x00, {0x66, 0xb8, 0x40, 0x10});  // mov ax, 0x1040
  put_bytes(fixture.data, 0x04, {0xff, 0xd0});              // call rax
  put_bytes(fixture.data, 0x06, {0xc3});                    // ret
  put_bytes(fixture.data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  donkey::Symbol symbol;
  symbol.name = "target_0x1040";
  symbol.address = 0x1040;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  fixture.image.symbols.push_back(symbol);

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1004);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1004).empty());
}

// `xadd rbx, rax` writes rax (its second operand) with the old rbx: the scan for the nearest
// write of rax must stop there, not fall through to the constant loaded before it.
TEST(Cfg, AWriteToASecondOperandStopsTheRegisterScan) {
  CodeImage fixture = code_image(Architecture::X86_64, 0x100, 0x90);
  put_bytes(fixture.data, 0x00, {0xb8, 0x40, 0x10, 0x00, 0x00});  // mov eax, 0x1040
  put_bytes(fixture.data, 0x05, {0x48, 0x0f, 0xc1, 0xc3});        // xadd rbx, rax
  put_bytes(fixture.data, 0x09, {0xff, 0xd0});                    // call rax
  put_bytes(fixture.data, 0x0b, {0xc3});                          // ret
  put_bytes(fixture.data, 0x40, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  donkey::Symbol symbol;
  symbol.name = "target_0x1040";
  symbol.address = 0x1040;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  fixture.image.symbols.push_back(symbol);

  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1009);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1009).empty());
}

/// Two functions sharing the jump at 0x1020 into the call block at 0x1030: the first loads
/// X (0x1040) and jumps to the shared block, the second loads Y (0x1050) through the shared
/// jump and X (0x1060 path) through its own jump straight to the call block.
struct X86SharedCall {
  BinaryImage image;
  std::vector<std::byte> data;
};

X86SharedCall x86_shared_call(bool second_loads_same) {
  X86SharedCall out;
  out.data.assign(0x100, std::byte{0x90});
  put_bytes(out.data, 0x000, {0x48, 0x8d, 0x05, 0x39, 0x00, 0x00, 0x00});  // lea rax, X
  put_bytes(out.data, 0x007, {0xe9, 0x14, 0x00, 0x00, 0x00});              // jmp 0x1020
  put_bytes(out.data, 0x010, {0x85, 0xff});                                // test edi, edi
  put_bytes(out.data, 0x012, {0x74, 0x4c});                                // je 0x1060
  if (second_loads_same) {
    put_bytes(out.data, 0x014, {0x48, 0x8d, 0x05, 0x25, 0x00, 0x00, 0x00});  // lea rax, X
  } else {
    put_bytes(out.data, 0x014, {0x48, 0x8d, 0x05, 0x35, 0x00, 0x00, 0x00});  // lea rax, Y
  }
  put_bytes(out.data, 0x01b, {0xe9, 0x00, 0x00, 0x00, 0x00});              // jmp 0x1020
  put_bytes(out.data, 0x020, {0xe9, 0x0b, 0x00, 0x00, 0x00});              // shared: jmp 0x1030
  put_bytes(out.data, 0x030, {0xff, 0xd0, 0xc3});                          // call rax; ret
  put_bytes(out.data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // X
  put_bytes(out.data, 0x050, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // Y
  put_bytes(out.data, 0x060, {0x48, 0x8d, 0x05, 0xd9, 0xff, 0xff, 0xff});  // lea rax, X
  put_bytes(out.data, 0x067, {0xe9, 0xc4, 0xff, 0xff, 0xff});              // jmp 0x1030
  out.image = synthetic_image(out.data.size());
  for (const std::uint64_t address : {0x1010, 0x1040, 0x1050}) {
    donkey::Symbol symbol;
    symbol.name = "f_" + std::to_string(address);
    symbol.address = address;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    out.image.symbols.push_back(symbol);
  }
  return out;
}

// The second function reaches the call with Y through the shared jump and with X through
// its own: the shared edge belongs to its walk too, so its record is the join, and the
// merged record over both functions is incomplete with both functions estimated.
TEST(Cfg, ASharedJumpEdgeIsKeptInEachWalkThatProducedIt) {
  const X86SharedCall dispatch = x86_shared_call(false);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1030);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1030).empty());
  for (const donkey::Function& function : result.value().cfg.functions) {
    if (function.address == 0x1000 || function.address == 0x1010) {
      EXPECT_TRUE(function.estimated) << "function at " << std::hex << function.address;
    }
  }
}

// Both functions load the same constant through the shared jump: the merged record is the
// one complete target and neither function is estimated for it.
TEST(Cfg, IdenticalSharedRecordsStayCompleteAndUnestimated) {
  X86SharedCall dispatch = x86_shared_call(true);
  // The second function's taken path also loads X, so all of its paths prove X.
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1030);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Single);
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1030), (std::vector<std::uint64_t>{0x1040}));
  for (const donkey::Function& function : result.value().cfg.functions) {
    if (function.address == 0x1000 || function.address == 0x1010) {
      EXPECT_FALSE(function.estimated) << "function at " << std::hex << function.address;
    }
  }
}

// A restricted build (traverse_only) skips the first seed: the selected function's entry is
// its own seed (0x1010), not the lowest block (the cold block at 0x1004 that loads Y), so
// both of its paths join.
TEST(Cfg, ARestrictedBuildJoinsFromTheSelectedSeedsEntry) {
  std::vector<std::byte> data(0x60, std::byte{0x90});
  put_bytes(data, 0x000, {0xc3});                                      // ret (the skipped seed)
  put_bytes(data, 0x004, {0x48, 0x8d, 0x05, 0x45, 0x00, 0x00, 0x00});  // lea rax, Y (0x1050)
  put_bytes(data, 0x00b, {0xe9, 0x20, 0x00, 0x00, 0x00});              // jmp 0x1030
  put_bytes(data, 0x010, {0x83, 0xff, 0x01});                          // cmp edi, 1
  put_bytes(data, 0x013, {0x74, 0xef});                                // je 0x1004
  put_bytes(data, 0x015, {0x48, 0x8d, 0x05, 0x24, 0x00, 0x00, 0x00});  // lea rax, X (0x1040)
  put_bytes(data, 0x01c, {0xe9, 0x0f, 0x00, 0x00, 0x00});              // jmp 0x1030
  put_bytes(data, 0x030, {0xff, 0xd0, 0xc3});                          // call rax; ret
  put_bytes(data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});        // X
  put_bytes(data, 0x050, {0xb8, 0x02, 0x00, 0x00, 0x00, 0xc3});        // Y
  const BinaryImage image = synthetic_image(data.size());
  auto full = donkey::analyze(image, data);
  ASSERT_TRUE(full.has_value()) << full.diagnostic().message;

  std::vector<donkey::Function> seeds;
  for (const std::uint64_t address : {0x1000, 0x1010, 0x1040, 0x1050}) {
    donkey::Function seed;
    seed.address = address;
    seeds.push_back(seed);
  }
  const std::unordered_set<std::uint64_t> only{0x1010};
  auto restricted =
      donkey::build_control_flow_graph(image, full.value().instructions, seeds, {}, data, &only);
  ASSERT_TRUE(restricted.has_value()) << restricted.diagnostic().message;
  const donkey::IndirectCallTargets* record = restricted.value().indirect_call_at(0x1030);
  ASSERT_NE(record, nullptr);
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
}

// `cmp edi, 0; jae next` with next the fall-through address: both outcomes reach the call,
// so the path does not prove the empty in-range set.
TEST(Cfg, AEmptyPathIsNotProvedWhenBothOutcomesReachTheCall) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_bytes(data, 0x000, {0x83, 0xff, 0x00});                          // cmp edi, 0
  put_bytes(data, 0x003, {0x73, 0x00});                                // jae 0x1005 (fall-through)
  put_bytes(data, 0x005, {0x48, 0x8d, 0x05, 0x74, 0x00, 0x00, 0x00});  // lea rax, [rip+0x74]
  put_bytes(data, 0x00c, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  put_bytes(data, 0x00f, {0xc3});                                      // ret
  put_bytes(data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  put_qword(data, 0x080, 0x1040);
  BinaryImage image = synthetic_image(data.size());
  donkey::Symbol symbol;
  symbol.name = "target_0x1040";
  symbol.address = 0x1040;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  image.symbols.push_back(symbol);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x100c).empty());
}

// `cmp rdi, -1; ja default`: every unsigned index is out of range on paper, but the count
// bound+1 wraps to zero; a wrapped count proves no empty set.
TEST(Cfg, AWrappedTableCountIsNotAnEmptySet) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_bytes(data, 0x000, {0x48, 0x83, 0xff, 0xff});                    // cmp rdi, -1
  put_bytes(data, 0x004, {0x77, 0x2a});                                // ja 0x1030
  put_bytes(data, 0x006, {0x48, 0x8d, 0x05, 0x73, 0x00, 0x00, 0x00});  // lea rax, [rip+0x73]
  put_bytes(data, 0x00d, {0xff, 0x14, 0xf8});                          // call [rax+rdi*8]
  put_bytes(data, 0x010, {0xc3});                                      // ret
  put_bytes(data, 0x030, {0x31, 0xc0, 0xc3});                          // xor eax, eax; ret
  put_bytes(data, 0x040, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});
  put_qword(data, 0x080, 0x1040);
  BinaryImage image = synthetic_image(data.size());
  donkey::Symbol symbol;
  symbol.name = "target_0x1040";
  symbol.address = 0x1040;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  image.symbols.push_back(symbol);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100d);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x100d).empty());
}

namespace {

void add_function_symbol(BinaryImage& image, std::uint64_t address) {
  donkey::Symbol symbol;
  symbol.name = "target_" + std::to_string(address);
  symbol.address = address;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  image.symbols.push_back(symbol);
}

void put_rip_disp32(std::vector<std::byte>& data, std::size_t at, std::size_t instr_len,
                    std::uint64_t target_va) {
  const auto disp = static_cast<std::int32_t>(static_cast<std::int64_t>(target_va) -
                                              static_cast<std::int64_t>(0x1000 + at + instr_len));
  const auto raw = static_cast<std::uint32_t>(disp);
  for (std::size_t i = 0; i < 4; ++i) {
    data[at + instr_len - 4 + i] = static_cast<std::byte>((raw >> (8U * i)) & 0xffU);
  }
}

void put_lea_rip(std::vector<std::byte>& data, std::size_t at, std::uint8_t modrm,
                 std::uint64_t target_va) {
  put_bytes(data, at, {0x48, 0x8d, modrm, 0x00, 0x00, 0x00, 0x00});
  put_rip_disp32(data, at, 7, target_va);
}

void put_target_stub(std::vector<std::byte>& data, std::uint64_t va, std::uint8_t ret_imm = 1) {
  put_bytes(data, static_cast<std::size_t>(va - 0x1000), {0xb8, ret_imm, 0x00, 0x00, 0x00, 0xc3});
}

bool function_is_estimated(const donkey::AnalysisResult& analysis, std::uint64_t address) {
  for (const donkey::Function& function : analysis.cfg.functions) {
    if (function.address == address) {
      return function.estimated;
    }
  }
  return true;
}

}  // namespace

// Textbook GCC -O2 `c_call_choice` shape: both arms are rip-relative `lea` targets,
// `cmovne` joins them into an Agreed complete record with Call edges to both.
TEST(Cfg, X86IndirectCallThroughCmovBothArmsResolve) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, [rip+...] -> 0x1040
  put_bytes(data, 0x07, {0x85, 0xff});              // test edi, edi
  put_lea_rip(data, 0x09, 0x0d, 0x1050);            // lea rcx, [rip+...] -> 0x1050
  put_bytes(data, 0x10, {0x48, 0x0f, 0x45, 0xc1});  // cmovne rax, rcx
  put_bytes(data, 0x14, {0xff, 0xd0, 0xc3});        // call rax; ret
  put_target_stub(data, 0x1040, 1);
  put_target_stub(data, 0x1050, 2);
  BinaryImage image = synthetic_image(data.size());
  add_function_symbol(image, 0x1040);
  add_function_symbol(image, 0x1050);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1014);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1014),
            (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_FALSE(function_is_estimated(result.value(), 0x1000));
}

// Both arms resolve to the same function start: the record is Single and complete.
TEST(Cfg, X86IndirectCallThroughCmovSameTargetIsSingle) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040
  put_lea_rip(data, 0x07, 0x0d, 0x1040);            // lea rcx, 0x1040
  put_bytes(data, 0x0e, {0x48, 0x0f, 0x44, 0xc1});  // cmove rax, rcx
  put_bytes(data, 0x12, {0xff, 0xd0, 0xc3});        // call rax; ret
  put_target_stub(data, 0x1040, 1);
  BinaryImage image = synthetic_image(data.size());
  add_function_symbol(image, 0x1040);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1012);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Single);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1012), (std::vector<std::uint64_t>{0x1040}));
}

// A 32-bit `cmovne eax, ecx` zero-extends both arms even when the condition is false.
TEST(Cfg, X86IndirectCallThroughCmov32ZeroExtendsBothArms) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_bytes(
      data, 0x00,
      {0x48, 0xb8, 0x40, 0x10, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00});  // movabs rax, 0x100001040
  put_bytes(
      data, 0x0a,
      {0x48, 0xb9, 0x50, 0x10, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00});  // movabs rcx, 0x200001050
  put_bytes(data, 0x14, {0x0f, 0x45, 0xc1});                          // cmovne eax, ecx
  put_bytes(data, 0x17, {0xff, 0xd0, 0xc3});                          // call rax; ret
  put_target_stub(data, 0x1040, 1);
  put_target_stub(data, 0x1050, 2);
  BinaryImage image = synthetic_image(data.size());
  add_function_symbol(image, 0x1040);
  add_function_symbol(image, 0x1050);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1017);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1017),
            (std::vector<std::uint64_t>{0x1040, 0x1050}));
}

// If either arm is unknown (source, destination, or both), the record is never complete:
// one known arm stays a Joined lower bound with no edges, and two unknown arms give NoInformation.
TEST(Cfg, X86IndirectCallThroughCmovOneArmUnknownIsIncomplete) {
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040
    put_bytes(data, 0x07, {0x48, 0x0f, 0x45, 0xc7});  // cmovne rax, rdi (unknown source)
    put_bytes(data, 0x0b, {0xff, 0xd0, 0xc3});        // call rax; ret
    put_target_stub(data, 0x1040, 1);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x100b);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x100b).empty());
    EXPECT_TRUE(function_is_estimated(result.value(), 0x1000));
  }
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x0d, 0x1040);            // lea rcx, 0x1040
    put_bytes(data, 0x07, {0x48, 0x0f, 0x45, 0xf9});  // cmovne rdi, rcx (unknown destination)
    put_bytes(data, 0x0b, {0xff, 0xd7, 0xc3});        // call rdi; ret
    put_target_stub(data, 0x1040, 1);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x100b);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x100b).empty());
    EXPECT_TRUE(function_is_estimated(result.value(), 0x1000));
  }
  {
    std::vector<std::byte> data(0x40, std::byte{0x90});
    put_bytes(data, 0x00, {0x48, 0x0f, 0x45, 0xc7});  // cmovne rax, rdi (both unknown)
    put_bytes(data, 0x04, {0xff, 0xd0, 0xc3});        // call rax; ret
    BinaryImage image = synthetic_image(data.size());

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x1004);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
    EXPECT_FALSE(record->complete());
    EXPECT_TRUE(record->targets.empty());
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x1004).empty());
  }
}

// Partial-width writes (`mov ax, ...` feeding a `cmov`, or a 16-bit `cmovne ax, cx`) never
// prove a complete target set.
TEST(Cfg, X86IndirectCallThroughCmovPartialWriteIsIncomplete) {
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_bytes(data, 0x00, {0x66, 0xb8, 0x40, 0x10});  // mov ax, 0x1040 (partial destination)
    put_lea_rip(data, 0x04, 0x0d, 0x1050);            // lea rcx, 0x1050
    put_bytes(data, 0x0b, {0x48, 0x0f, 0x45, 0xc1});  // cmovne rax, rcx
    put_bytes(data, 0x0f, {0xff, 0xd0, 0xc3});        // call rax; ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x100f);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1050}));
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x100f).empty());
  }
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040
    put_lea_rip(data, 0x07, 0x0d, 0x1050);            // lea rcx, 0x1050
    put_bytes(data, 0x0e, {0x66, 0x0f, 0x45, 0xc1});  // cmovne ax, cx (16-bit partial write)
    put_bytes(data, 0x12, {0xff, 0xd0, 0xc3});        // call rax; ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x1012);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
    EXPECT_FALSE(record->complete());
    EXPECT_TRUE(record->targets.empty());
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x1012).empty());
  }
}

// A non-function-start arm, a writable RIP-relative slot, or a RELRO slot leaves the record
// incomplete; a truly read-only RIP-relative slot resolves completely.
TEST(Cfg, X86IndirectCallThroughCmovNonCodeAndMemorySources) {
  {
    // One arm lands mid-instruction / not at a function start.
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040 (valid)
    put_lea_rip(data, 0x07, 0x0d, 0x1041);            // lea rcx, 0x1041 (not a function start)
    put_bytes(data, 0x0e, {0x48, 0x0f, 0x45, 0xc1});  // cmovne rax, rcx
    put_bytes(data, 0x12, {0xff, 0xd0, 0xc3});        // call rax; ret
    put_target_stub(data, 0x1040, 1);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x1012);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x1012).empty());
  }
  const auto make_slot_case = [](bool writable, bool relro) {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);  // lea rax, 0x1040
    put_bytes(data, 0x07,
              {0x48, 0x0f, 0x45, 0x05, 0x00, 0x00, 0x00, 0x00});  // cmovne rax, [rip+slot]
    put_rip_disp32(data, 0x07, 8, 0x2000);
    put_bytes(data, 0x0f, {0xff, 0xd0, 0xc3});  // call rax; ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    put_qword(data, 0x80, 0x1050);
    BinaryImage image;
    image.path = "<synthetic>";
    image.architecture = Architecture::X86_64;
    image.format = donkey::BinaryFormat::Raw;
    image.bits = 64;
    image.file_size = data.size();
    image.entry_point = 0x1000;
    Section text;
    text.id = donkey::SectionId{1};
    text.name = ".text";
    text.type = "synthetic";
    text.file_offset = 0;
    text.file_size = 0x80;
    text.address = 0x1000;
    text.virtual_size = 0x80;
    text.readable = true;
    text.executable = true;
    text.has_file_data = true;
    image.sections.push_back(text);
    Section slot = text;
    slot.id = donkey::SectionId{2};
    slot.name = writable ? ".data" : ".rodata";
    slot.file_offset = 0x80;
    slot.address = 0x2000;
    slot.executable = false;
    slot.writable = writable;
    slot.read_only_after_relocation = relro;
    image.sections.push_back(slot);
    donkey::Segment code_seg;
    code_seg.index = 0;
    code_seg.name = ".text";
    code_seg.file_offset = 0;
    code_seg.file_size = 0x80;
    code_seg.virtual_address = 0x1000;
    code_seg.virtual_size = 0x80;
    code_seg.readable = true;
    code_seg.executable = true;
    image.segments.push_back(code_seg);
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);
    return donkey::analyze(image, data);
  };
  {
    auto ro = make_slot_case(false, false);
    ASSERT_TRUE(ro.has_value()) << ro.diagnostic().message;
    const auto record = joined_record(ro.value(), 0x100f);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
    EXPECT_TRUE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
    EXPECT_EQ(indirect_call_edges(ro.value(), 0x100f),
              (std::vector<std::uint64_t>{0x1040, 0x1050}));
  }
  for (const bool relro : {false, true}) {
    auto rw = make_slot_case(true, relro);
    ASSERT_TRUE(rw.has_value()) << rw.diagnostic().message;
    const auto record = joined_record(rw.value(), 0x100f);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
    EXPECT_TRUE(indirect_call_edges(rw.value(), 0x100f).empty());
  }
}

// `xadd rbx, rcx` writes its second operand (`rcx`): the `cmov` source arm must stop there
// rather than seeing the constant written before it. `xchg` stops both arms. A direct call
// clobbers `rax` (caller-saved) while leaving `rbx` (callee-saved) known.
TEST(Cfg, X86IndirectCallThroughCmovSecondOperandAndCallClobbers) {
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040
    put_lea_rip(data, 0x07, 0x0d, 0x1050);            // lea rcx, 0x1050
    put_bytes(data, 0x0e, {0x48, 0x0f, 0xc1, 0xcb});  // xadd rbx, rcx
    put_bytes(data, 0x12, {0x48, 0x0f, 0x45, 0xc1});  // cmovne rax, rcx
    put_bytes(data, 0x16, {0xff, 0xd0, 0xc3});        // call rax; ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x1016);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x1016).empty());
  }
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040
    put_lea_rip(data, 0x07, 0x0d, 0x1050);            // lea rcx, 0x1050
    put_bytes(data, 0x0e, {0x48, 0x87, 0xcb});        // xchg rbx, rcx
    put_bytes(data, 0x11, {0x48, 0x0f, 0x45, 0xc1});  // cmovne rax, rcx
    put_bytes(data, 0x15, {0xff, 0xd0, 0xc3});        // call rax; ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x1015);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
    EXPECT_TRUE(record->targets.empty());
  }
  {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_lea_rip(data, 0x00, 0x05, 0x1040);                  // lea rax, 0x1040
    put_lea_rip(data, 0x07, 0x1d, 0x1050);                  // lea rbx, 0x1050
    put_bytes(data, 0x0e, {0xe8, 0x1d, 0x00, 0x00, 0x00});  // call 0x1030 (clobbers rax, keeps rbx)
    put_bytes(data, 0x13, {0x48, 0x0f, 0x45, 0xc3});        // cmovne rax, rbx
    put_bytes(data, 0x17, {0xff, 0xd0, 0xc3});              // call rax; ret
    put_bytes(data, 0x30, {0xc3});                          // 0x1030: ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), 0x1017);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1050}));
    EXPECT_TRUE(indirect_call_edges(result.value(), 0x1017).empty());
  }
}

// Chained `cmov`s (plus a register copy before the call) collect every arm conservatively
// without assuming mutually exclusive conditions.
TEST(Cfg, X86IndirectCallThroughCmovChained) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_lea_rip(data, 0x00, 0x05, 0x1040);            // lea rax, 0x1040
  put_lea_rip(data, 0x07, 0x0d, 0x1050);            // lea rcx, 0x1050
  put_lea_rip(data, 0x0e, 0x15, 0x1060);            // lea rdx, 0x1060
  put_bytes(data, 0x15, {0x48, 0x0f, 0x44, 0xc1});  // cmove rax, rcx
  put_bytes(data, 0x19, {0x48, 0x0f, 0x45, 0xc2});  // cmovne rax, rdx
  put_bytes(data, 0x1d, {0x49, 0x89, 0xc0});        // mov r8, rax
  put_bytes(data, 0x20, {0x41, 0xff, 0xd0, 0xc3});  // call r8; ret
  put_target_stub(data, 0x1040, 1);
  put_target_stub(data, 0x1050, 2);
  put_target_stub(data, 0x1060, 3);
  BinaryImage image = synthetic_image(data.size());
  add_function_symbol(image, 0x1040);
  add_function_symbol(image, 0x1050);
  add_function_symbol(image, 0x1060);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1020);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050, 0x1060}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1020),
            (std::vector<std::uint64_t>{0x1040, 0x1050, 0x1060}));
}

// A `cmov` whose memory source reads a bounded read-only table joins the table's entries with
// the destination arm; clobbering the index register between `cmp` and `cmov` invalidates it.
TEST(Cfg, X86IndirectCallThroughCmovBoundedTableSource) {
  const auto run_case = [](bool clobber_index) {
    std::vector<std::byte> data(0x100, std::byte{0x90});
    put_bytes(data, 0x00, {0x83, 0xff, 0x01});  // cmp edi, 1
    put_bytes(data, 0x03, {0x77, 0x2b});        // ja 0x1030
    put_lea_rip(data, 0x05, 0x1d, 0x1080);      // lea rbx, [rip+...] -> table
    put_lea_rip(data, 0x0c, 0x05, 0x1040);      // lea rax, 0x1040
    std::size_t at = 0x13;
    if (clobber_index) {
      put_bytes(data, at, {0x0f, 0x44, 0xfe});  // cmove edi, esi
      at += 3;
    }
    put_bytes(data, at, {0x48, 0x0f, 0x45, 0x04, 0xfb});  // cmovne rax, [rbx+rdi*8]
    const std::uint64_t call_va = 0x1000 + at + 5;
    put_bytes(data, at + 5, {0xff, 0xd0, 0xc3});  // call rax; ret
    put_bytes(data, 0x30, {0x31, 0xc0, 0xc3});    // out: xor eax, eax; ret
    put_target_stub(data, 0x1040, 1);
    put_target_stub(data, 0x1050, 2);
    put_target_stub(data, 0x1060, 3);
    put_qword(data, 0x80, 0x1050);
    put_qword(data, 0x88, 0x1060);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1040);
    add_function_symbol(image, 0x1050);
    add_function_symbol(image, 0x1060);
    return std::make_pair(call_va, donkey::analyze(image, data));
  };
  {
    auto [call_va, result] = run_case(false);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), call_va);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
    EXPECT_TRUE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050, 0x1060}));
    EXPECT_EQ(indirect_call_edges(result.value(), call_va),
              (std::vector<std::uint64_t>{0x1040, 0x1050, 0x1060}));
  }
  {
    auto [call_va, result] = run_case(true);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), call_va);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
    EXPECT_TRUE(indirect_call_edges(result.value(), call_va).empty());
  }
}

// A non-zero displacement in `call [rax+rdi*8+8]` is not read as if displacement were zero.
TEST(Cfg, X86IndirectCallThroughDisplacedTableIsUnresolved) {
  std::vector<std::byte> data(0x100, std::byte{0x90});
  put_bytes(data, 0x00, {0x83, 0xff, 0x01});        // cmp edi, 1
  put_bytes(data, 0x03, {0x77, 0x2b});              // ja 0x1030
  put_lea_rip(data, 0x05, 0x05, 0x1080);            // lea rax, 0x1080
  put_bytes(data, 0x0c, {0xff, 0x54, 0xf8, 0x08});  // call [rax+rdi*8+8]
  put_bytes(data, 0x10, {0xc3});                    // ret
  put_bytes(data, 0x30, {0x31, 0xc0, 0xc3});        // xor eax, eax; ret
  put_target_stub(data, 0x1040, 1);
  put_target_stub(data, 0x1050, 2);
  put_qword(data, 0x80, 0x1040);
  put_qword(data, 0x88, 0x1050);
  BinaryImage image = synthetic_image(data.size());
  add_function_symbol(image, 0x1040);
  add_function_symbol(image, 0x1050);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_FALSE(record->complete());
  EXPECT_TRUE(record->targets.empty());
}

// Alternating `cmov`s between two registers memoize cleanly instead of blowing up exponentially,
// and chaining more than 16 distinct targets caps the set as incomplete.
TEST(Cfg, X86IndirectCallThroughCmovChainIsBoundedAndCapped) {
  {
    std::vector<std::byte> data(0x180, std::byte{0x90});
    std::size_t at = 0x00;
    put_lea_rip(data, at, 0x05, 0x1100);  // lea rax, 0x1100
    at += 7;
    put_lea_rip(data, at, 0x1d, 0x1110);  // lea rbx, 0x1110
    at += 7;
    for (int i = 0; i < 20; ++i) {
      put_bytes(data, at, {0x48, 0x0f, 0x44, 0xc3});  // cmove rax, rbx
      at += 4;
      put_bytes(data, at, {0x48, 0x0f, 0x45, 0xd8});  // cmovne rbx, rax
      at += 4;
    }
    const std::uint64_t call_va = 0x1000 + at;
    put_bytes(data, at, {0xff, 0xd0, 0xc3});  // call rax; ret
    put_target_stub(data, 0x1100, 1);
    put_target_stub(data, 0x1110, 2);
    BinaryImage image = synthetic_image(data.size());
    add_function_symbol(image, 0x1100);
    add_function_symbol(image, 0x1110);

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), call_va);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
    EXPECT_TRUE(record->complete());
    EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1100, 0x1110}));
  }
  {
    std::vector<std::byte> data(0x280, std::byte{0x90});
    BinaryImage image = synthetic_image(data.size());
    std::size_t at = 0x00;
    const std::uint64_t first_target = 0x1140;
    put_lea_rip(data, at, 0x05, first_target);  // lea rax, target 0
    at += 7;
    put_target_stub(data, first_target, 0);
    add_function_symbol(image, first_target);
    for (int i = 1; i <= 16; ++i) {
      const std::uint64_t target_va = first_target + static_cast<std::uint64_t>(i) * 0x10;
      put_target_stub(data, target_va, static_cast<std::uint8_t>(i));
      add_function_symbol(image, target_va);
      put_lea_rip(data, at, 0x0d, target_va);  // lea rcx, target i
      at += 7;
      put_bytes(data, at, {0x48, 0x0f, 0x45, 0xc1});  // cmovne rax, rcx
      at += 4;
    }
    const std::uint64_t call_va = 0x1000 + at;
    put_bytes(data, at, {0xff, 0xd0, 0xc3});  // call rax; ret

    auto result = donkey::analyze(image, data);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    const auto record = joined_record(result.value(), call_va);
    ASSERT_TRUE(record.has_value());
    EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
    EXPECT_FALSE(record->complete());
    EXPECT_EQ(record->targets.size(), 16U);
    EXPECT_TRUE(indirect_call_edges(result.value(), call_va).empty());
  }
}

// A straight-line path longer than the join's instruction cap keeps the record incomplete
// (the walk stops extending the path instead of resolving past the cap).
TEST(Cfg, APathLongerThanTheCapStaysIncomplete) {
  std::vector<std::byte> data(0x310, std::byte{0x90});
  put_bytes(data, 0x258, {0xb8, 0x00, 0x13, 0x00, 0x00});        // mov eax, 0x1300
  put_bytes(data, 0x25d, {0xff, 0xd0});                          // call rax
  put_bytes(data, 0x25f, {0xc3});                                // ret
  put_bytes(data, 0x300, {0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3});  // 0x1300
  BinaryImage image = synthetic_image(data.size());
  donkey::Symbol symbol;
  symbol.name = "target_0x1300";
  symbol.address = 0x1300;
  symbol.kind = donkey::SymbolKind::Function;
  symbol.exported = true;
  image.symbols.push_back(symbol);

  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x125d);
  ASSERT_TRUE(record.has_value());
  EXPECT_FALSE(record->complete());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x125d).empty());
}

// Cancellation arriving while the indirect-call joins run (after traversal, which already
// polls) is observed per site and per path: the analysis reports Cancelled, not a graph.
TEST(Cfg, CancellationDuringTheIndirectCallJoinIsObserved) {
  // Large enough that fast Release runners do not finish before the canceller wakes up,
  // while staying well below AnalysisOptions::max_instructions (1,000,000).
  CodeImage fixture = code_image(Architecture::X86_64, 0x80000, 0x90);
  for (std::size_t at = 0; at + 7 <= 0x7f000; at += 7) {
    put_bytes(fixture.data, at, {0xb8, 0x00, 0x10, 0x00, 0x00});  // mov eax, 0x1000
    put_bytes(fixture.data, at + 5, {0xff, 0xd0});                // call rax
  }
  put_bytes(fixture.data, 0x7f000, {0xc3});
  AnalysisOptions options;
  options.cancellation_token = donkey::CancellationToken();
  const donkey::CancellationToken token = options.cancellation_token;
  std::thread canceller([token] {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    token.cancel();
  });
  auto result = donkey::analyze(fixture.image, fixture.data, options);
  canceller.join();
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().status, donkey::Status::Cancelled);
}

// The table names decoded code that is no function start: the record is not complete.
TEST(Cfg, ATargetThatIsNotAFunctionStartIsNotComplete) {
  const X86LinearCall dispatch = x86_linear_call(0x1010, false);
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x100c).empty());
}

// ---- AArch64 indirect call records (G21-T6-S7) ----

/// An AArch64 dispatch image whose `.text` holds `words` and whose table at 0x2010 holds
/// `entries` as 64-bit values, with a function symbol at every address in `starts`.
AArch64DispatchImage aarch64_record_image(const std::vector<std::uint32_t>& words,
                                          std::initializer_list<std::uint64_t> entries,
                                          std::initializer_list<std::uint64_t> starts) {
  std::vector<std::uint8_t> table;
  for (const std::uint64_t entry : entries) {
    for (std::size_t i = 0; i < 8; ++i) {
      table.push_back(static_cast<std::uint8_t>((entry >> (8U * i)) & 0xffU));
    }
  }
  AArch64DispatchImage out = aarch64_dispatch_image(words, table);
  for (const std::uint64_t start : starts) {
    donkey::Symbol symbol;
    symbol.name = "target_" + std::to_string(start);
    symbol.address = start;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    out.image.symbols.push_back(symbol);
  }
  return out;
}

/// The words of `cmp w0, #3; b.hi 0x1018; adrp x2, 0x2000; add x2, x2, #0x10; <load>; <call>;
/// ret`, with `mov w0, #1; ret` at 0x1040 and `mov w0, #2; ret` at 0x1050. `load`/`call`
/// default to `ldr x1, [x2, w0, uxtw #3]` / `blr x1`.
std::vector<std::uint32_t> aarch64_call_dispatch(std::uint32_t load = 0xf8605841U,
                                                 std::uint32_t call = 0xd63f0020U) {
  std::vector<std::uint32_t> words = {0x71000c1fU, 0x540000a8U, 0xb0000002U, 0x91004042U,
                                      load,        call,        0xd65f03c0U};
  words.resize(0x16, 0xd503201fU);
  words[0x10] = 0x52800020U;  // 0x1040: mov w0, #1
  words[0x11] = 0xd65f03c0U;
  words[0x14] = 0x52800040U;  // 0x1050: mov w0, #2
  words[0x15] = 0xd65f03c0U;
  return words;
}

TEST(Cfg, AArch64IndirectCallThroughABoundedTableIsAgreed) {
  const AArch64DispatchImage dispatch = aarch64_record_image(
      aarch64_call_dispatch(), {0x1040, 0x1050, 0x1040, 0x1050}, {0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1014);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_EQ(indirect_call_edges(result.value(), 0x1014),
            (std::vector<std::uint64_t>{0x1040, 0x1050}));
}

TEST(Cfg, AArch64IndirectCallWithOneTargetIsSingle) {
  const AArch64DispatchImage dispatch = aarch64_record_image(
      aarch64_call_dispatch(), {0x1040, 0x1040, 0x1040, 0x1040}, {0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1014);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Single);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040}));
}

// The load's destination is the bounded index itself: the load reads the index for its address
// and then overwrites it, so the bound still proves the set.
TEST(Cfg, AArch64IndirectCallWhoseLoadOverwritesTheIndexIsProven) {
  const AArch64DispatchImage dispatch =
      aarch64_record_image(aarch64_call_dispatch(0xf8605840U, 0xd63f0000U),
                           {0x1040, 0x1050, 0x1040, 0x1050}, {0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1014);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Agreed);
  EXPECT_TRUE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
}

// An entry outside the code: the set is a lower bound, no edge is resolved, and the function is
// estimated.
TEST(Cfg, AArch64IndirectCallWithOneBadEntryIsNotComplete) {
  const AArch64DispatchImage dispatch = aarch64_record_image(
      aarch64_call_dispatch(), {0x1040, 0x2000, 0x1040, 0x1050}, {0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x1014);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::Joined);
  EXPECT_FALSE(record->complete());
  EXPECT_EQ(record->targets, (std::vector<std::uint64_t>{0x1040, 0x1050}));
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x1014).empty());
  bool estimated = false;
  for (const donkey::Function& function : result.value().cfg.functions) {
    if (function.address == 0x1000) {
      estimated = function.estimated;
    }
  }
  EXPECT_TRUE(estimated);
}

// No bounds check on the index: nothing proves the set, so the record says so.
TEST(Cfg, AArch64IndirectCallWithoutABoundHasNoInformation) {
  std::vector<std::uint32_t> words = {0xb0000002U, 0x91004042U, 0xf8605841U, 0xd63f0020U,
                                      0xd65f03c0U};
  words.resize(0x16, 0xd503201fU);
  words[0x10] = 0x52800020U;
  words[0x11] = 0xd65f03c0U;
  words[0x14] = 0x52800040U;
  words[0x15] = 0xd65f03c0U;
  const AArch64DispatchImage dispatch =
      aarch64_record_image(words, {0x1040, 0x1050, 0x1040, 0x1050}, {0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x100c);
  ASSERT_TRUE(record.has_value());
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_FALSE(record->complete());
  EXPECT_TRUE(record->targets.empty());
  bool estimated = false;
  for (const donkey::Function& function : result.value().cfg.functions) {
    if (function.address == 0x1000) {
      estimated = function.estimated;
    }
  }
  EXPECT_TRUE(estimated);
}

// Two paths reach the call with different table bases: the join keeps the union as a lower
// bound and resolves no edge.
TEST(Cfg, AArch64JoinedPathsThatDisagreeKeepNoTargets) {
  std::vector<std::uint32_t> words = {
      0x7100041fU,  // 0x1000: cmp w0, #1
      0x540000a8U,  // 0x1004: b.hi 0x1018
      0xb0000002U,  // 0x1008: adrp x2, 0x2000
      0x91004042U,  // 0x100c: add x2, x2, #0x10
      0x14000004U,  // 0x1010: b 0x1020
      0xd503201fU,  // 0x1014: nop
      0xb0000002U,  // 0x1018: adrp x2, 0x2000
      0x91008042U,  // 0x101c: add x2, x2, #0x20
      0x71000c1fU,  // 0x1020: cmp w0, #3
      0x54000088U,  // 0x1024: b.hi 0x1034
      0xf8605841U,  // 0x1028: ldr x1, [x2, w0, uxtw #3]
      0xd63f0020U,  // 0x102c: blr x1
      0xd65f03c0U,  // 0x1030: ret
      0xd65f03c0U,  // 0x1034: ret
  };
  words.resize(0x16, 0xd503201fU);
  words[0x10] = 0x52800020U;
  words[0x11] = 0xd65f03c0U;
  words[0x14] = 0x52800040U;
  words[0x15] = 0xd65f03c0U;
  const AArch64DispatchImage dispatch = aarch64_record_image(
      words, {0x1040, 0x1040, 0x1040, 0x1040, 0x1050, 0x1050, 0x1050, 0x1050}, {0x1040, 0x1050});
  auto result = donkey::analyze(dispatch.image, dispatch.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto record = joined_record(result.value(), 0x102c);
  ASSERT_TRUE(record.has_value());
  // The joined target set is a lower bound only: paths that disagree on the table base prove
  // no target, so the record carries no information and resolves no edge. (The S7 branch
  // kept their union; G24-T7's merged join, which this uses, keeps nothing.)
  EXPECT_EQ(record->state, donkey::IndirectCallTargets::State::NoInformation);
  EXPECT_FALSE(record->complete());
  EXPECT_TRUE(record->targets.empty());
  EXPECT_TRUE(indirect_call_edges(result.value(), 0x102c).empty());
}

TEST(Cfg, RespectsInstructionLimit) {
  const auto data = branchy_function();
  const auto image = synthetic_image(data.size());
  AnalysisOptions options;
  options.max_instructions = 2;
  auto result = donkey::analyze(image, data, options);
  ASSERT_TRUE(result.has_value());
  EXPECT_TRUE(result.value().partial);
  EXPECT_EQ(result.value().instructions.size(), 2U);
}

// The bound is one block per decoded instruction, with a floor of 200,000. One function's walk
// cannot exceed the instructions it covers, so the limit is reached only when code is shared. Three
// exported stubs (each `jmp` into the same run of two-byte jumps, which is no function's start)
// each make a function whose walk covers the whole run: 3 x 100,000 blocks for 100,003
// instructions. The graph stops at the bound, and the result says so once. The graph never holds
// more blocks than the bound allows.
TEST(Cfg, TheBlockBoundIsReportedOnce) {
  const std::size_t run = 100'000;
  std::vector<std::byte> data;
  // Stubs at offsets 0, 2 and 4: jmp to offset 6 (rel8 = 6 - (stub + 2)).
  for (const std::uint8_t rel : {4, 2, 0}) {
    data.push_back(std::byte{0xEB});
    data.push_back(static_cast<std::byte>(rel));
  }
  for (std::size_t i = 0; i < run; ++i) {
    data.push_back(std::byte{0xEB});
    data.push_back(std::byte{0x00});
  }
  auto image = synthetic_image(data.size());
  for (const std::size_t at : {std::size_t{0}, std::size_t{2}, std::size_t{4}}) {
    donkey::Symbol symbol;
    symbol.name = "stub" + std::to_string(at);
    symbol.address = 0x1000 + at;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  AnalysisOptions options;
  options.max_instructions = 400'000;
  auto result = donkey::analyze(image, data, options);
  ASSERT_TRUE(result.has_value());
  EXPECT_TRUE(result.value().partial);
  EXPECT_TRUE(result.value().cfg.partial);
  std::size_t reported = 0;
  for (const auto& diagnostic : result.value().cfg.diagnostics) {
    if (diagnostic.code == "analysis.block_limit") {
      ++reported;
      EXPECT_EQ(diagnostic.status, donkey::Status::ResourceLimit);
    }
  }
  EXPECT_EQ(reported, 1U);
  EXPECT_LE(result.value().cfg.blocks.size(), 200'000U);
}

/// `functions` functions, each a run of `jumps` two-byte jumps and a return, called in turn from
/// main. Each jump is a block of its own.
std::vector<std::byte> call_chain_image(std::size_t functions, std::size_t jumps) {
  const std::size_t first_function = 32;
  const std::size_t function_size = 2 * jumps + 1;
  std::vector<std::byte> data(first_function + functions * function_size, std::byte{0xCC});
  for (std::size_t k = 0; k < functions; ++k) {
    const std::size_t call_at = 5 * k;
    const std::size_t target = first_function + k * function_size;
    const auto rel = static_cast<std::uint32_t>(static_cast<std::int32_t>(
        static_cast<std::int64_t>(target) - static_cast<std::int64_t>(call_at + 5)));
    data[call_at] = std::byte{0xE8};
    for (std::size_t b = 0; b < 4; ++b) {
      data[call_at + 1 + b] = static_cast<std::byte>((rel >> (8 * b)) & 0xFF);
    }
  }
  data[5 * functions] = std::byte{0xC3};
  for (std::size_t k = 0; k < functions; ++k) {
    const std::size_t start = first_function + k * function_size;
    for (std::size_t j = 0; j < jumps; ++j) {
      data[start + 2 * j] = std::byte{0xEB};
      data[start + 2 * j + 1] = std::byte{0x00};
    }
    data[start + 2 * jumps] = std::byte{0xC3};
  }
  return data;
}

std::size_t count_diagnostics(const donkey::ControlFlowGraph& cfg, const char* code) {
  std::size_t count = 0;
  for (const auto& diagnostic : cfg.diagnostics) {
    if (diagnostic.code == code) {
      ++count;
    }
  }
  return count;
}

// Five exported stubs, each a jump into one run of 60,000 two-byte jumps (no function starts in the
// run). Each stub's function covers the whole run, so the bound (the floor, 200,000, since the
// run is shorter) is reached inside the fourth, and the fifth must not add blocks: a graph that
// checked the bound only after a block is made would exceed it by one block for each function
// that follows the limit. The result is reported once.
TEST(Cfg, TheBlockBoundHoldsAcrossFunctions) {
  const std::size_t run = 60'000;
  std::vector<std::byte> data;
  // Stub k at offset 2k jumps to offset 10 (rel8 = 10 - (2k + 2)).
  for (std::size_t k = 0; k < 5; ++k) {
    data.push_back(std::byte{0xEB});
    data.push_back(static_cast<std::byte>(10 - (2 * k + 2)));
  }
  for (std::size_t j = 0; j < run; ++j) {
    data.push_back(std::byte{0xEB});
    data.push_back(std::byte{0x00});
  }
  auto image = synthetic_image(data.size());
  for (std::size_t k = 0; k < 5; ++k) {
    donkey::Symbol symbol;
    symbol.name = "stub" + std::to_string(k);
    symbol.address = 0x1000 + 2 * k;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  AnalysisOptions options;
  options.max_instructions = 1'000'000;
  auto result = donkey::analyze(image, data, options);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_TRUE(result.value().cfg.partial);
  EXPECT_LE(result.value().cfg.blocks.size(), 200'000U);
  EXPECT_EQ(count_diagnostics(result.value().cfg, "analysis.block_limit"), 1U);
}

namespace {

/// Bytes, padded with int3 to `size`, and a function symbol at each of `starts`.
std::pair<std::vector<std::byte>, BinaryImage> image_with_functions(
    std::initializer_list<std::pair<std::size_t, std::vector<std::uint8_t>>> pieces,
    std::size_t size, std::initializer_list<std::uint64_t> starts) {
  std::vector<std::byte> data(size, std::byte{0xcc});
  for (const auto& [offset, bytes] : pieces) {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
      data[offset + i] = static_cast<std::byte>(bytes[i]);
    }
  }
  BinaryImage image = synthetic_image(data.size());
  std::size_t n = 0;
  for (const std::uint64_t start : starts) {
    donkey::Symbol symbol;
    symbol.name = "f" + std::to_string(n++);
    symbol.address = start;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  return {std::move(data), std::move(image)};
}

const donkey::Function* function_named_at(const donkey::AnalysisResult& result,
                                          std::uint64_t address) {
  for (const donkey::Function& function : result.functions) {
    if (function.address == address) {
      return &function;
    }
  }
  return nullptr;
}

}  // namespace

// A conditional jump to another function's start is a conditional tail call, as an unconditional
// one is: the caller does not take in the other function's body, and the edge is kept.
TEST(Cfg, AConditionalJumpToAnotherFunctionDoesNotTakeInItsBody) {
  // f0 (0x1000): test edi, edi; je 0x1010; mov eax, 1; ret.  f1 (0x1010): xor eax, eax; ret.
  auto [data, image] =
      image_with_functions({{0x0, {0x85, 0xff, 0x74, 0x0c, 0xb8, 0x01, 0x00, 0x00, 0x00, 0xc3}},
                            {0x10, {0x31, 0xc0, 0xc3}}},
                           0x20, {0x1000, 0x1010});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : result.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  ASSERT_TRUE(caller->has_extent);
  EXPECT_EQ(caller->end_address, 0x100aU);
  EXPECT_EQ(caller->block_count, 2U);
  bool kept = false;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    kept = kept || (edge.from == 0x1002 && edge.to == 0x1010 &&
                    edge.kind == donkey::CfgEdgeKind::ConditionalTrue);
  }
  EXPECT_TRUE(kept);
}

// The instruction budget counts distinct instructions, so one that an earlier walk counted is
// still followed after the budget is spent. f0 and f1 both jump to one unseeded ret; with a budget
// of three, f0 counts its jump and the ret, f1 counts its jump, and then reaches the counted ret.
TEST(Cfg, AnInstructionCountedByAnotherWalkIsFollowedAfterTheBudget) {
  auto [data, image] =
      image_with_functions({{0x0, {0xe9, 0x1b, 0x00, 0x00, 0x00}},   // 0x1000: jmp 0x1020
                            {0x10, {0xe9, 0x0b, 0x00, 0x00, 0x00}},  // 0x1010: jmp 0x1020
                            {0x20, {0xc3}}},                         // 0x1020: ret
                           0x21, {0x1000, 0x1010});
  auto full = donkey::analyze(image, data);
  ASSERT_TRUE(full.has_value()) << full.diagnostic().message;
  AnalysisOptions options;
  options.max_instructions = 3;
  auto cfg = donkey::build_control_flow_graph(image, full.value().instructions,
                                              full.value().functions, options, data);
  ASSERT_TRUE(cfg.has_value()) << cfg.diagnostic().message;
  EXPECT_EQ(count_diagnostics(cfg.value(), "analysis.instruction_limit"), 0U);
  for (const donkey::Function& function : cfg.value().functions) {
    EXPECT_EQ(function.block_count, 2U) << std::hex << function.address;
  }
}

// The traversal's work is bounded, not only its distinct instructions: 1,000 stubs each jump into
// one shared run of 5,000 instructions that no seed starts, so every stub walks the whole run
// again (5,000,000 visits of 6,001 distinct instructions). The walk stops at the work limit,
// reports it once, and the graph is Partial.
TEST(Cfg, RepeatedWalksOfSharedCodeStopAtTheWorkLimit) {
  constexpr std::size_t kStubs = 1000;
  constexpr std::size_t kRun = 5000;
  std::vector<std::byte> data;
  const std::size_t run_start = 5 * kStubs;
  for (std::size_t k = 0; k < kStubs; ++k) {
    const auto rel = static_cast<std::uint32_t>(run_start - (5 * k + 5));
    data.push_back(std::byte{0xE9});  // jmp rel32 to the shared run
    for (int shift = 0; shift < 32; shift += 8) {
      data.push_back(static_cast<std::byte>((rel >> shift) & 0xFFU));
    }
  }
  for (std::size_t j = 0; j < kRun; ++j) {
    data.push_back(std::byte{0x90});  // nop
  }
  data.push_back(std::byte{0xC3});  // ret
  auto image = synthetic_image(data.size());
  for (std::size_t k = 0; k < kStubs; ++k) {
    donkey::Symbol symbol;
    symbol.name = "stub" + std::to_string(k);
    symbol.address = 0x1000 + 5 * k;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().cfg.partial);
  EXPECT_EQ(count_diagnostics(result.value().cfg, "analysis.traversal_limit"), 1U);
  EXPECT_EQ(count_diagnostics(result.value().cfg, "analysis.instruction_limit"), 0U);
}

// The traversal's instruction budget is reported once, with the number of functions it cut short,
// not once per function. The graph is built directly from a full decode, with a smaller budget, so
// the traversal (not the linear decode) is what runs out.
TEST(Cfg, TheInstructionLimitIsReportedOnceForAllFunctions) {
  const auto data = call_chain_image(5, 200);
  const auto image = synthetic_image(data.size());
  auto full = donkey::analyze(image, data);
  ASSERT_TRUE(full.has_value()) << full.diagnostic().message;
  ASSERT_FALSE(full.value().functions.empty());
  AnalysisOptions options;
  options.max_instructions = 600;
  auto cfg = donkey::build_control_flow_graph(image, full.value().instructions,
                                              full.value().functions, options, data);
  ASSERT_TRUE(cfg.has_value()) << cfg.diagnostic().message;
  EXPECT_TRUE(cfg.value().partial);
  std::size_t reported = 0;
  for (const auto& diagnostic : cfg.value().diagnostics) {
    if (diagnostic.code == "analysis.instruction_limit") {
      ++reported;
      EXPECT_NE(diagnostic.message.find(" function(s)"), std::string::npos) << diagnostic.message;
    }
  }
  EXPECT_EQ(reported, 1U);
}

}  // namespace

// Goal 4, cause: a direct jump from one function to another function's start is a tail call. The
// target's blocks belong to that function. Before the fix, the walk of the entry followed the jump
// and counted the target's blocks as the entry's, so the entry's IR contained another function.
TEST(Cfg, TailCallToAnotherFunctionStartIsNotCountedAsItsBlock) {
  // call 0x1010; jmp 0x1010 (a tail call); padding; 0x1010: ret
  const std::vector<std::uint8_t> raw = {0xe8, 0x0b, 0x00, 0x00, 0x00, 0xe9, 0x06, 0x00, 0x00,
                                         0x00, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0xc3};
  std::vector<std::byte> data;
  for (const std::uint8_t b : raw) {
    data.push_back(static_cast<std::byte>(b));
  }
  const auto image = synthetic_image(data.size());
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();

  const donkey::Function* entry = nullptr;
  const donkey::Function* callee = nullptr;
  for (const donkey::Function& function : analysis.functions) {
    if (function.address == 0x1000) {
      entry = &function;
    }
    if (function.address == 0x1010) {
      callee = &function;
    }
  }
  ASSERT_NE(entry, nullptr);
  ASSERT_NE(callee, nullptr);
  // The callee's own block is its; the entry does not own it.
  const auto* target = block_at(analysis.cfg, 0x1010);
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->function, callee->id);
  // The tail-call jump is still an edge out of the entry, so it stays visible.
  EXPECT_NE(edge_between(analysis.cfg, 0x1005, 0x1010), nullptr);
  for (const donkey::BasicBlock& block : analysis.cfg.blocks) {
    if (block.function == entry->id) {
      EXPECT_NE(block.address, 0x1010U);
    }
  }
}

// Goal 4, cause: a direct jump from a function into a PLT import stub is a tail call. The stub is
// not a function start in this image (nothing calls it), so only the import-stub rule keeps it out
// of the function's blocks. tests/fixtures/link/libtailcall.so is built from libtailcall.c with
// gcc -O2 -shared -fPIC; its tail_fn ends with `jmp imported_add@plt`.
TEST(Cfg, TailCallIntoAPltStubIsNotCountedAsTheFunctionsBlock) {
  auto loaded = donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/link/libtailcall.so");
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  const auto stubs = donkey::plt_stub_imports(loaded.value().image, loaded.value().data);
  std::uint64_t stub = 0;
  for (const auto& [address, name] : stubs) {
    if (name == "imported_add") {
      stub = address;
    }
  }
  ASSERT_NE(stub, 0U) << "no PLT stub for imported_add";
  std::uint64_t tail = 0;
  for (const donkey::Symbol& symbol : loaded.value().image.symbols) {
    if (symbol.exported && symbol.name == "tail_fn") {
      tail = symbol.address;
    }
  }
  ASSERT_NE(tail, 0U);
  auto result = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const auto& analysis = result.value();
  const donkey::Function* function = nullptr;
  for (const donkey::Function& candidate : analysis.functions) {
    if (candidate.address == tail) {
      function = &candidate;
    }
  }
  ASSERT_NE(function, nullptr);
  for (const donkey::BasicBlock& block : analysis.cfg.blocks) {
    if (block.function == function->id) {
      EXPECT_NE(block.address, stub) << "the stub's block is counted as tail_fn's";
    }
  }
  // The jump is still an edge out of tail_fn, so the tail call stays visible.
  EXPECT_NE(edge_between(analysis.cfg, tail + 7, stub), nullptr);
}

// A block bound that is fixed at 200,000 cuts a large image that is entirely valid code (the
// AArch64 build of donkey-cli has more than that many blocks: its big functions are real). The
// bound is one block per decoded instruction, with 200,000 as the floor; this function has 250,000
// blocks (each `b .+4` ends a block and jumps to the next, then a ret), so it needs the larger
// bound.
TEST(Cfg, BlockBoundFollowsTheDecodedInstructionCount) {
  constexpr std::size_t kBlocks = 250000;
  std::vector<std::byte> data;
  data.reserve((kBlocks + 1) * 4);
  for (std::size_t i = 0; i < kBlocks; ++i) {
    // b .+4 (0x14000001), little-endian
    for (const std::uint8_t b : {0x01, 0x00, 0x00, 0x14}) {
      data.push_back(static_cast<std::byte>(b));
    }
  }
  for (const std::uint8_t b : {0xc0, 0x03, 0x5f, 0xd6}) {  // ret
    data.push_back(static_cast<std::byte>(b));
  }
  auto image = synthetic_image(data.size());
  image.architecture = Architecture::AArch64;
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  for (const donkey::Diagnostic& diagnostic : result.value().cfg.diagnostics) {
    EXPECT_NE(diagnostic.code, "analysis.block_limit") << diagnostic.message;
  }
  EXPECT_EQ(result.value().cfg.blocks.size(), kBlocks + 1);
  EXPECT_FALSE(result.value().cfg.partial);
}

// Falling through into another function's start ends the function (G24). Layout: 0x1000 call
// 0x1010; 0x1005 ret (a function: the call at 0x1010 targets it); 0x1010 call 0x1005; 0x1015 ret.
// The caller at 0x1000 falls through its call into 0x1005, so it ends at 0x1005, not at its ret
// after that. A call to the next instruction (the call-next idiom) does not end a function; see the
// fixture test.
TEST(Cfg, CallThatFallsIntoAnotherFunctionEndsTheCaller) {
  const std::vector<std::byte> data = [] {
    std::vector<std::byte> out;
    for (const std::uint8_t b :
         {0xe8, 0x0b, 0x00, 0x00, 0x00,                                // 0x1000: call 0x1010
          0xc3,                                                        // 0x1005: ret
          0xc3, 0xc3, 0xc3, 0xc3, 0xc3,                                // padding to 0x1010
          0xc3, 0xc3, 0xc3, 0xc3, 0xc3, 0xe8, 0xf0, 0xff, 0xff, 0xff,  // 0x1010: call 0x1005
          0xc3}) {                                                     // 0x1015: ret
      out.push_back(static_cast<std::byte>(b));
    }
    return out;
  }();
  const auto image = synthetic_image(data.size());
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* caller = nullptr;
  for (const donkey::Function& function : result.value().functions) {
    if (function.address == 0x1000) {
      caller = &function;
    }
  }
  ASSERT_NE(caller, nullptr);
  ASSERT_TRUE(caller->has_extent);
  EXPECT_EQ(caller->end_address, 0x1005U);
  EXPECT_EQ(caller->block_count, 1U);
  // The walk stops at 0x1005, but control goes on there: the graph keeps the edge from the call
  // into the next function's start.
  bool kept = false;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    kept = kept || (edge.from == 0x1000 && edge.to == 0x1005 &&
                    edge.kind == donkey::CfgEdgeKind::ConditionalFalse);
  }
  EXPECT_TRUE(kept);
}

TEST(Cfg, ManyFunctionsAreNamedAndMergedInLinearTime) {
  // 100,000 one-instruction functions, each named by a symbol. Naming each seed by a search of the
  // symbols, and merging each graph function by a search of the functions, were quadratic: 10^10
  // comparisons each. Both now go through an index.
  constexpr std::size_t kFunctions = 100'000;
  std::vector<std::byte> data(kFunctions, std::byte{0xc3});  // ret
  BinaryImage image = synthetic_image(data.size());
  image.symbols.reserve(kFunctions);
  for (std::size_t n = 0; n < kFunctions; ++n) {
    donkey::Symbol symbol;
    symbol.name = "f" + std::to_string(n);
    symbol.address = image.entry_point + n;
    symbol.kind = donkey::SymbolKind::Function;
    image.symbols.push_back(std::move(symbol));
  }
  const auto started = std::chrono::steady_clock::now();
  auto analysis = donkey::analyze(image, data);
  const auto elapsed = std::chrono::steady_clock::now() - started;
  ASSERT_TRUE(analysis.has_value()) << analysis.diagnostic().message;
  ASSERT_EQ(analysis.value().functions.size(), kFunctions);
  for (const std::size_t n : {std::size_t{0}, kFunctions / 2, kFunctions - 1}) {
    const donkey::Function& function = analysis.value().functions[n];
    EXPECT_EQ(function.name, "f" + std::to_string(function.address - image.entry_point));
    EXPECT_EQ(function.block_count, 1U) << function.name;
    EXPECT_EQ(function.end_address, function.address + 1) << function.name;
  }
  EXPECT_LT(std::chrono::duration_cast<std::chrono::seconds>(elapsed).count(), 60)
      << "analysis took longer than a minute";
}

// G24-T4: an unconditional jump to another function's start is recorded as a tail call; a jump
// into code no function starts at stays a branch.
// A block that ends without a branch falls through into the next block, and the edge's source is
// its last instruction, like every other edge, not the next block's first address. 0x1000: test
// edi,edi; 0x1002: je 0x1005; 0x1004: nop (a block of its own, ending at 0x1005); 0x1005: ret.
TEST(Cfg, AFallThroughEdgeStartsAtTheBlocksLastInstruction) {
  auto [data, image] =
      image_with_functions({{0x0, {0x85, 0xff, 0x74, 0x01, 0x90, 0xc3}}}, 0x6, {0x1000});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  int fall_through = 0;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    EXPECT_NE(edge.from, 0x1005U) << "an edge from the ret, which has none";
    if (edge.from == 0x1004) {
      EXPECT_EQ(edge.to, 0x1005U);
      EXPECT_EQ(edge.kind, donkey::CfgEdgeKind::ConditionalFalse);
      ++fall_through;
    }
  }
  EXPECT_EQ(fall_through, 1);
}

TEST(Cfg, JumpToAnotherFunctionIsATailCall) {
  // f0 (0x1000): jmp 0x1010.  f1 (0x1010): ret.
  auto [data, image] = image_with_functions({{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}}, {0x10, {0xc3}}},
                                            0x11, {0x1000, 0x1010});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  int tail = 0;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    if (edge.from == 0x1000) {
      EXPECT_EQ(edge.to, 0x1010U);
      EXPECT_EQ(edge.kind, donkey::CfgEdgeKind::TailCall);
      ++tail;
    }
  }
  EXPECT_EQ(tail, 1);
  EXPECT_STREQ(donkey::cfg_edge_kind_name(donkey::CfgEdgeKind::TailCall), "tail_call");
}

TEST(Cfg, JumpBackToTheSeedEntryStaysInsideTheFunction) {
  // 0x1000 (the entry): ret. 0x1018 (a symbol): jmp 0x1008. 0x1008 (no seed): jmp 0x1018. The
  // function at 0x1018 takes in 0x1008, its lowest address; the jump back to its seed entry is not
  // a tail call.
  auto [data, image] = image_with_functions({{0x0, {0xc3}},
                                             {0x8, {0xe9, 0x0b, 0x00, 0x00, 0x00}},
                                             {0x18, {0xe9, 0xeb, 0xff, 0xff, 0xff}}},
                                            0x20, {0x1018});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  int jumps = 0;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    if (edge.from == 0x1008 || edge.from == 0x1018) {
      EXPECT_EQ(edge.kind, donkey::CfgEdgeKind::Jump) << std::hex << edge.from;
      ++jumps;
    }
  }
  EXPECT_EQ(jumps, 2);
}

TEST(Cfg, JumpIntoUnknownCodeIsABranch) {
  // f0 (0x1000): jmp 0x1010; 0x1010: ret, which no function starts at. The byte before 0x1010
  // is an ordinary instruction (push rax), so the target is not laid out like a start and the
  // jump stays a branch (a jump to a start-like target seeds it: TailCallTargetSeedsAFunction).
  auto [data, image] = image_with_functions(
      {{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}}, {0xf, {0x50}}, {0x10, {0xc3}}}, 0x11, {0x1000});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  int branch = 0;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    if (edge.from == 0x1000) {
      EXPECT_EQ(edge.kind, donkey::CfgEdgeKind::Jump);
      ++branch;
    }
  }
  EXPECT_EQ(branch, 1);
}

// G24-T2: a jump out of its function into code no function starts at, laid out like a start
// (aligned after padding), seeds that target as a function marked from_tail_call, and the jump
// becomes a tail call.
TEST(Analysis, TailCallTargetSeedsAFunction) {
  // 0x1000 (the entry): jmp 0x1010.  0x1010 (no seed): push rbp; pop rbp; ret.
  auto [data, image] = image_with_functions(
      {{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}}, {0x10, {0x55, 0x5d, 0xc3}}}, 0x13, {});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* target = function_named_at(result.value(), 0x1010);
  ASSERT_NE(target, nullptr);
  EXPECT_TRUE(target->from_tail_call);
  EXPECT_EQ(target->tail_call_site, 0x1000U);
  EXPECT_FALSE(target->from_gap);
  const donkey::Function* entry = function_named_at(result.value(), 0x1000);
  ASSERT_NE(entry, nullptr);
  EXPECT_EQ(entry->end_address, 0x1005U);  // the jump is no block of the entry
  const donkey::CfgEdge* edge = edge_between(result.value().cfg, 0x1000, 0x1010);
  ASSERT_NE(edge, nullptr);
  EXPECT_EQ(edge->kind, donkey::CfgEdgeKind::TailCall);
}

// A target laid out after a decoded instruction that is not a boundary is no start: the jump
// stays a branch and the target stays part of the jumping function.
TEST(Analysis, ATailCallTargetNeedsAStartLikeLayout) {
  // 0x1000 (the entry): jmp 0x1010.  0x100f: push rax.  0x1010: ret.
  auto [data, image] = image_with_functions(
      {{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}}, {0xf, {0x50}}, {0x10, {0xc3}}}, 0x11, {});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(function_named_at(result.value(), 0x1010), nullptr);
}

// A jump into a known function never splits it, even when the target is a block start of that
// function laid out like a start (after a jump, 16-aligned).
TEST(Analysis, AJumpIntoAKnownFunctionDoesNotSplitIt) {
  // 0x1000 (the entry): call 0x1020; jmp 0x1030.
  // 0x1020 (the call target): push rbp; jmp 0x1030; padding; 0x1030: ret.
  auto [data, image] =
      image_with_functions({{0x0, {0xe8, 0x1b, 0x00, 0x00, 0x00, 0xe9, 0x26, 0x00, 0x00, 0x00}},
                            {0x20, {0x55, 0xe9, 0x0a, 0x00, 0x00, 0x00}},
                            {0x30, {0xc3}}},
                           0x31, {});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* known = function_named_at(result.value(), 0x1020);
  ASSERT_NE(known, nullptr);
  EXPECT_EQ(known->end_address, 0x1031U);
  EXPECT_EQ(function_named_at(result.value(), 0x1030), nullptr);
}

// A user data range is data: no tail-call seed starts inside it.
TEST(Analysis, AUserDataRangeStopsATailCallSeed) {
  auto [data, image] = image_with_functions(
      {{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}}, {0x10, {0x55, 0x5d, 0xc3}}}, 0x13, {});
  donkey::AnalysisOptions options;
  options.user_data_ranges.push_back(donkey::UserDataRange{0x1010, 0, 3});
  auto result = donkey::analyze(image, data, options);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(function_named_at(result.value(), 0x1010), nullptr);
}

// A conditional jump whose fall-through leaves its function too is a tail call: with the
// fall-through at another function's start, the taken target is seeded like an unconditional
// jump's.
TEST(Analysis, AConditionalTailCallSeedsItsTarget) {
  // 0x1000 (the entry): test edi, edi; je 0x1020; 0x1004 (a symbol): ret; padding; 0x1020:
  // push rbp; pop rbp; ret.
  auto [data, image] = image_with_functions(
      {{0x0, {0x85, 0xff, 0x74, 0x1c}}, {0x4, {0xc3}}, {0x20, {0x55, 0x5d, 0xc3}}}, 0x23, {0x1004});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* target = function_named_at(result.value(), 0x1020);
  ASSERT_NE(target, nullptr);
  EXPECT_TRUE(target->from_tail_call);
  EXPECT_EQ(target->tail_call_site, 0x1002U);
}

// A shared epilogue is no function (G24-T2): `jmp` to `pop rbx; ret` that pops the jumper's
// `push rbx` runs on the jumper's frame, so the target is not seeded and the jumper keeps its body.
TEST(Analysis, ASharedEpilogueOfTheJumperIsNotAFunction) {
  // 0x1000 (the entry): push rbx; jmp 0x1010; padding; 0x1010: pop rbx; ret.
  auto [data, image] = image_with_functions({{0x0,
                                              {0x53, 0xe9, 0x0a, 0x00, 0x00, 0x00, 0xcc, 0xcc, 0xcc,
                                               0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc}},
                                             {0x10, {0x5b, 0xc3}}},
                                            0x12, {});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(function_named_at(result.value(), 0x1010), nullptr);
}

// AArch64 (the epilogue case of the x86 test above): stp x29, x30; b to 0x1010; padding; 0x1010:
// ldp x29, x30; ret. The target restores the jumper's own frame, so it is not a function.
TEST(Analysis, AnAArch64SharedEpilogueOfTheJumperIsNotAFunction) {
  const auto built = aarch64_dispatch_image({0xa9bf7bfdU,   // 0x1000: stp x29, x30, [sp, #-16]!
                                             0x14000003U,   // 0x1004: b 0x1010
                                             0xd503201fU,   // 0x1008: nop
                                             0xd503201fU,   // 0x100c: nop
                                             0xa8c17bfdU,   // 0x1010: ldp x29, x30, [sp], #16
                                             0xd65f03c0U},  // 0x1014: ret
                                            {});
  auto result = donkey::analyze(built.image, built.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(function_named_at(result.value(), 0x1010), nullptr);
}

// The converse: a tail target that sets up and tears down its own frame is balanced, so it is still
// a function (the AArch64 frame walk does not reject every tail call).
TEST(Analysis, AnAArch64TailCalleeWithItsOwnFrameIsAFunction) {
  const auto built = aarch64_dispatch_image({0x14000004U,   // 0x1000: b 0x1010
                                             0xd503201fU,   // 0x1004: nop
                                             0xd503201fU,   // 0x1008: nop
                                             0xd503201fU,   // 0x100c: nop
                                             0xa9bf7bfdU,   // 0x1010: stp x29, x30, [sp, #-16]!
                                             0xa8c17bfdU,   // 0x1014: ldp x29, x30, [sp], #16
                                             0xd65f03c0U},  // 0x1018: ret
                                            {});
  auto result = donkey::analyze(built.image, built.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* target = function_named_at(result.value(), 0x1010);
  ASSERT_NE(target, nullptr);
  EXPECT_TRUE(target->from_tail_call);
}

// An indirect tail jump at zero height is balanced whatever it reaches, so the target that ends in
// it is still a function.
TEST(Analysis, ATailTargetEndingInAnIndirectJumpIsAFunction) {
  // 0x1000 (the entry): jmp 0x1010.  0x1010 (no seed): jmp rax.
  auto [data, image] =
      image_with_functions({{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}}, {0x10, {0xff, 0xe0}}}, 0x12, {});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* target = function_named_at(result.value(), 0x1010);
  ASSERT_NE(target, nullptr);
  EXPECT_TRUE(target->from_tail_call);
}

// AArch64 uses the same scan: `b` to unknown code laid out like a start seeds it.
TEST(Analysis, AArch64TailCallTargetSeedsAFunction) {
  // 0x1000 (the entry): b 0x1010.  0x1010 (no seed): ret.
  CodeImage fixture = aarch64_code_image(0x20);
  put_word(fixture.data, 0x0, 0x14000004U);   // b 0x1010
  put_word(fixture.data, 0x10, 0xd65f03c0U);  // ret
  auto result = donkey::analyze(fixture.image, fixture.data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* target = function_named_at(result.value(), 0x1010);
  ASSERT_NE(target, nullptr);
  EXPECT_TRUE(target->from_tail_call);
  EXPECT_EQ(target->tail_call_site, 0x1000U);
}

// The cap bounds how many tail-call targets one analysis adds: past it the analysis is Partial
// and says so, and the targets in address order up to it are kept.
TEST(Analysis, TheTailCallCapStopsWithADiagnostic) {
  // 1,025 functions fN, each `jmp TN` (5 bytes) with int3 padding, and TN: ret. TN is a
  // tail-call target of fN; the cap keeps the first 1,024 (address order), so T1024 is left out.
  constexpr std::size_t kTargets = 1025;  // kMaxTailCallStarts + 1 (analysis.cpp)
  std::vector<std::byte> data(kTargets * 0x20, std::byte{0xcc});
  BinaryImage image = synthetic_image(data.size());
  for (std::size_t i = 0; i < kTargets; ++i) {
    const std::size_t at = i * 0x20;
    data[at] = std::byte{0xe9};  // jmp at+0x10
    data[at + 1] = std::byte{0x0b};
    data[at + 2] = std::byte{0x00};
    data[at + 3] = std::byte{0x00};
    data[at + 4] = std::byte{0x00};
    data[at + 0x10] = std::byte{0xc3};
    donkey::Symbol symbol;
    symbol.name = "f" + std::to_string(i);
    symbol.address = 0x1000 + at;
    symbol.kind = donkey::SymbolKind::Function;
    symbol.exported = true;
    image.symbols.push_back(symbol);
  }
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::AnalysisResult& analysis = result.value();
  EXPECT_TRUE(analysis.partial);
  EXPECT_TRUE(std::any_of(analysis.diagnostics.begin(), analysis.diagnostics.end(),
                          [](const donkey::Diagnostic& diagnostic) {
                            return diagnostic.code == "analysis.tail_call_limit";
                          }));
  const auto seeded =
      std::count_if(analysis.functions.begin(), analysis.functions.end(),
                    [](const donkey::Function& function) { return function.from_tail_call; });
  EXPECT_EQ(seeded, 1024);
  EXPECT_NE(function_named_at(analysis, 0x1000 + 1023 * 0x20 + 0x10), nullptr);  // the last kept
  EXPECT_EQ(function_named_at(analysis, 0x1000 + 1024 * 0x20 + 0x10),
            nullptr);  // the first dropped
}

// A function that is only a jump to another function is a thunk, named after its target.
TEST(Analysis, ThunkTakesItsTargetsName) {
  // 0x1000 (the entry point, no symbol): endbr64; jmp 0x1010.  0x1010 (symbol f0): ret.
  auto [data, image] = image_with_functions(
      {{0x0, {0xf3, 0x0f, 0x1e, 0xfa, 0xe9, 0x07, 0x00, 0x00, 0x00}}, {0x10, {0xc3}}}, 0x11,
      {0x1010});
  auto result = donkey::analyze(image, data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* thunk = function_named_at(result.value(), 0x1000);
  ASSERT_NE(thunk, nullptr);
  EXPECT_TRUE(thunk->thunk);
  EXPECT_EQ(thunk->thunk_target, 0x1010U);
  EXPECT_EQ(thunk->name, "j_f0");
  EXPECT_EQ(donkey::call_target_name(result.value(), 0x1000), "j_f0");
  const donkey::Function* target = function_named_at(result.value(), 0x1010);
  ASSERT_NE(target, nullptr);
  EXPECT_FALSE(target->thunk);
}

// A thunk with a symbol keeps the symbol's name; a chain of thunks takes the name at its end; a
// function that does more than jump is not a thunk.
TEST(Analysis, ThunkChainsAndNamedThunks) {
  // 0x1000 (entry): jmp 0x1010.  0x1010 (call target, no symbol): jmp 0x1020.
  // 0x1020 (symbol f0): ret.  0x1030 (symbol f1): jmp 0x1020.
  // 0x1040 (symbol f2): nop; jmp 0x1020, two instructions, so not a thunk.
  auto [data, image] = image_with_functions({{0x0, {0xe9, 0x0b, 0x00, 0x00, 0x00}},
                                             {0x10, {0xe9, 0x0b, 0x00, 0x00, 0x00}},
                                             {0x20, {0xc3}},
                                             {0x30, {0xe9, 0xeb, 0xff, 0xff, 0xff}},
                                             {0x40, {0x90, 0xe9, 0xda, 0xff, 0xff, 0xff}}},
                                            0x50, {0x1020, 0x1030, 0x1040});
  // 0x1010 is a seed only through a call: give it one from a user start.
  donkey::AnalysisOptions options;
  options.user_function_starts.push_back(0x1010);
  auto result = donkey::analyze(image, data, options);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::Function* first = function_named_at(result.value(), 0x1000);
  ASSERT_NE(first, nullptr);
  EXPECT_TRUE(first->thunk);
  EXPECT_EQ(first->thunk_target, 0x1010U);
  EXPECT_EQ(first->name, "j_f0");
  const donkey::Function* named = function_named_at(result.value(), 0x1030);
  ASSERT_NE(named, nullptr);
  EXPECT_TRUE(named->thunk);
  EXPECT_EQ(named->name, "f1");
  const donkey::Function* longer = function_named_at(result.value(), 0x1040);
  ASSERT_NE(longer, nullptr);
  EXPECT_FALSE(longer->thunk);
}

// G23-T4: the LSDA of use_hierarchy (hierarchy-aarch64-nopie) names a protected range
// 0x400b30..0x400b50 whose two calls may unwind to 0x400b90. The CFG records a LandingPad edge
// from each call, and the pad is a seeded function of its own so the handler is lifted.
TEST(Cfg, LsdaCallSitesGiveLandingPadEdges) {
  auto loaded =
      donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/rtti/hierarchy-aarch64-nopie");
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto result = donkey::analyze(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  std::size_t from_call_1 = 0;
  std::size_t from_call_2 = 0;
  for (const donkey::CfgEdge& edge : result.value().cfg.edges) {
    if (edge.kind != donkey::CfgEdgeKind::LandingPad) {
      continue;
    }
    EXPECT_EQ(edge.to, 0x400b90U);
    if (edge.from == 0x400b30) {
      ++from_call_1;
    }
    if (edge.from == 0x400b4c) {
      ++from_call_2;
    }
  }
  EXPECT_EQ(from_call_1, 1U);
  EXPECT_EQ(from_call_2, 1U);
  EXPECT_STREQ(donkey::cfg_edge_kind_name(donkey::CfgEdgeKind::LandingPad), "landing_pad");

  const donkey::Function* handler = function_named_at(result.value(), 0x400b90);
  ASSERT_NE(handler, nullptr) << "the landing pad is seeded";
  EXPECT_TRUE(handler->from_exception_handler);
  const donkey::Function* owner = function_named_at(result.value(), 0x400a84);
  ASSERT_NE(owner, nullptr) << "use_hierarchy";
  ASSERT_EQ(owner->exception_ranges.size(), 1U);
  EXPECT_EQ(owner->exception_ranges[0].landing_pad, 0x400b90U);
}
