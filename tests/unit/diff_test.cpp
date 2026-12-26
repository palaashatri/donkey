#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/diff.h"
#include "donkey/binary/image.h"
#include "donkey/binary/separate_debug.h"
#include "donkey/decode/decode.h"

namespace {

using donkey::AnalysisResult;
using donkey::Architecture;
using donkey::BinaryImage;
using donkey::DiffStatus;
using donkey::Endian;
using donkey::Function;
using donkey::Section;

void put32(std::vector<std::byte>& bytes, std::size_t at, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    bytes[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

BinaryImage make_image(Architecture architecture, unsigned bits, std::uint64_t text_address,
                       std::size_t text_size, std::uint64_t data_address = 0,
                       std::size_t data_size = 0) {
  BinaryImage image;
  image.path = "<diff test>";
  image.architecture = architecture;
  image.format = donkey::BinaryFormat::Raw;
  image.bits = bits;
  image.endian = Endian::Little;
  image.entry_point = text_address;
  Section text;
  text.id = donkey::SectionId{1};
  text.name = ".text";
  text.type = "synthetic";
  text.file_offset = 0;
  text.file_size = text_size;
  text.address = text_address;
  text.virtual_size = text_size;
  text.readable = true;
  text.executable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  if (data_size != 0) {
    Section data;
    data.id = donkey::SectionId{2};
    data.name = ".rodata";
    data.type = "synthetic";
    data.file_offset = text_size;
    data.file_size = data_size;
    data.address = data_address;
    data.virtual_size = data_size;
    data.readable = true;
    data.has_file_data = true;
    image.sections.push_back(data);
  }
  image.file_size = text_size + data_size;
  return image;
}

Function make_function(const std::string& name, std::uint64_t address, std::uint64_t end,
                       bool from_symbol = false) {
  Function function;
  function.name = name;
  function.address = address;
  function.end_address = end;
  function.has_extent = end > address;
  function.from_symbol = from_symbol;
  function.block_count = 1;
  function.estimated = false;
  return function;
}

/// Decodes each function's extent in `file` (as a seeded analysis would) and pairs the
/// instructions with `functions`. Decoding the whole section linearly would misalign on the
/// zero padding between synthetic functions.
AnalysisResult synthetic_analysis(const BinaryImage& image, const std::vector<std::byte>& file,
                                  const std::vector<Function>& functions) {
  auto decoder = donkey::Decoder::create(image.architecture, image.endian);
  EXPECT_TRUE(decoder.has_value()) << (decoder ? "" : decoder.diagnostic().message);
  AnalysisResult analysis;
  analysis.architecture = image.architecture;
  analysis.functions = functions;
  if (!decoder) {
    return analysis;
  }
  std::vector<std::uint64_t> seen;
  for (const Function& function : functions) {
    if (!function.has_extent || function.end_address <= function.address) {
      continue;
    }
    auto offset = image.va_to_file_offset(function.address);
    if (!offset || offset.value() > file.size()) {
      continue;
    }
    const std::size_t available =
        std::min<std::size_t>(file.size() - offset.value(),
                              static_cast<std::size_t>(function.end_address - function.address));
    auto stream =
        decoder.value().decode(std::span<const std::byte>(file.data() + offset.value(), available),
                               function.address, 100000);
    EXPECT_TRUE(stream.has_value()) << (stream ? "" : stream.diagnostic().message);
    if (!stream) {
      continue;
    }
    for (donkey::Instruction& instruction : stream.value().instructions) {
      if (std::find(seen.begin(), seen.end(), instruction.address) == seen.end()) {
        seen.push_back(instruction.address);
        analysis.instructions.push_back(std::move(instruction));
      }
    }
  }
  return analysis;
}

const donkey::DiffPair* find_pair(const donkey::DiffResult& result, const std::string& old_name) {
  for (const donkey::DiffPair& pair : result.matches) {
    if (pair.old_name == old_name) {
      return &pair;
    }
  }
  return nullptr;
}

bool in_candidates(const donkey::DiffAmbiguous& group, bool old_side, std::uint64_t address) {
  const std::vector<std::uint64_t>& values = old_side ? group.old_candidates : group.new_candidates;
  return std::find(values.begin(), values.end(), address) != values.end();
}

std::string normalized(std::string name) {
  // Mach-O symbol names carry a leading underscore; the corpus names do not.
  if (name.size() > 1 && name.front() == '_') {
    name.erase(name.begin());
  }
  return name;
}

}  // namespace

TEST(Diff, MaskedHashPairsARelocatedX86Function) {
  // push rbp; mov rbp, rsp; call rel32; mov rax, [rip+disp32]; pop rbp; ret.
  const auto body = [](std::uint64_t at, std::uint64_t call_target, std::uint64_t data) {
    std::vector<std::byte> bytes(18, std::byte{0});
    bytes[0] = std::byte{0x55};
    bytes[1] = std::byte{0x48};
    bytes[2] = std::byte{0x89};
    bytes[3] = std::byte{0xe5};
    bytes[4] = std::byte{0xe8};
    put32(bytes, 5, static_cast<std::uint32_t>(call_target - (at + 9)));
    bytes[9] = std::byte{0x48};
    bytes[10] = std::byte{0x8b};
    bytes[11] = std::byte{0x05};
    put32(bytes, 12, static_cast<std::uint32_t>(data - (at + 16)));
    bytes[16] = std::byte{0x5d};
    bytes[17] = std::byte{0xc3};
    return bytes;
  };
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000, 0x8000, 0x100);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000, 0x8000, 0x100);
  std::vector<std::byte> old_file(0x1100, std::byte{0});
  std::vector<std::byte> new_file(0x1100, std::byte{0});
  const std::vector<std::byte> old_body = body(0x1000, 0x2000, 0x8000);
  const std::vector<std::byte> new_body = body(0x1100, 0x2100, 0x8000);
  std::copy(old_body.begin(), old_body.end(), old_file.begin());
  std::copy(new_body.begin(), new_body.end(), new_file.begin() + 0x100);
  const AnalysisResult old_analysis =
      synthetic_analysis(old_image, old_file, {make_function("diff_rel", 0x1000, 0x1012, true)});
  const AnalysisResult new_analysis =
      synthetic_analysis(new_image, new_file, {make_function("diff_rel", 0x1100, 0x1112, true)});

  auto result =
      donkey::diff_images(old_image, old_file, old_analysis, new_image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().matches.size(), 1U);
  const donkey::DiffPair& pair = result.value().matches[0];
  EXPECT_EQ(pair.status, DiffStatus::Identical);
  EXPECT_EQ(pair.evidence, "masked_hash");
  EXPECT_TRUE(pair.masked_equal);
  EXPECT_EQ(pair.old_address, 0x1000U);
  EXPECT_EQ(pair.new_address, 0x1100U);

  // A push of a mapped-range constant is not an address form: when the constant differs the
  // functions must not pair as identical (masking it would be the mutation this guards).
  const std::vector<std::byte> old_push_body = {std::byte{0x68}, std::byte{0x05}, std::byte{0x10},
                                                std::byte{0x00}, std::byte{0x00}, std::byte{0x58},
                                                std::byte{0xc3}};
  std::vector<std::byte> new_push_body = old_push_body;
  new_push_body[1] = std::byte{0x09};
  std::vector<std::byte> old_push = old_push_body;
  std::vector<std::byte> new_push = new_push_body;
  old_push.resize(0x1100, std::byte{0});
  new_push.resize(0x1100, std::byte{0});
  const AnalysisResult old_push_analysis =
      synthetic_analysis(old_image, old_push, {make_function("push_old", 0x1000, 0x1007)});
  const AnalysisResult new_push_analysis =
      synthetic_analysis(new_image, new_push, {make_function("push_new", 0x1000, 0x1007)});
  auto pushed = donkey::diff_images(old_image, old_push, old_push_analysis, new_image, new_push,
                                    new_push_analysis);
  ASSERT_TRUE(pushed.has_value()) << pushed.diagnostic().message;
  EXPECT_TRUE(pushed.value().matches.empty());
  ASSERT_EQ(pushed.value().removed.size(), 1U);
  EXPECT_EQ(pushed.value().removed[0].name, "push_old");
  ASSERT_EQ(pushed.value().added.size(), 1U);
  EXPECT_EQ(pushed.value().added[0].name, "push_new");
}

TEST(Diff, UnmaskableFormSkipsStageAButFingerprints) {
  // 32-bit mov eax, [absolute]; ret. An absolute memory operand is not provable in stage A,
  // so the pair is made by the stage B fingerprint, with the displacement tokenised as addr.
  const BinaryImage old_image = make_image(Architecture::X86, 32, 0x1000, 0x1000, 0x2000, 0x100);
  const BinaryImage new_image = make_image(Architecture::X86, 32, 0x1000, 0x1000, 0x3000, 0x100);
  const std::vector<std::byte> old_body = {std::byte{0x8b}, std::byte{0x05}, std::byte{0x00},
                                           std::byte{0x20}, std::byte{0x00}, std::byte{0x00},
                                           std::byte{0xc3}};
  std::vector<std::byte> new_body = old_body;
  new_body[3] = std::byte{0x30};
  std::vector<std::byte> old_file = old_body;
  std::vector<std::byte> new_file = new_body;
  old_file.resize(0x1100, std::byte{0});
  new_file.resize(0x1100, std::byte{0});
  const AnalysisResult old_analysis =
      synthetic_analysis(old_image, old_file, {make_function("diff_abs", 0x1000, 0x1007, true)});
  const AnalysisResult new_analysis =
      synthetic_analysis(new_image, new_file, {make_function("diff_abs", 0x1000, 0x1007, true)});

  auto result =
      donkey::diff_images(old_image, old_file, old_analysis, new_image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().matches.size(), 1U);
  const donkey::DiffPair& pair = result.value().matches[0];
  EXPECT_EQ(pair.status, DiffStatus::Matched);
  EXPECT_EQ(pair.evidence, "instruction_fingerprint");
  EXPECT_FALSE(pair.masked_equal);
}

TEST(Diff, IdenticalTwinsAreAmbiguousNeverPaired) {
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  std::vector<std::byte> old_file(0x1000, std::byte{0});
  std::vector<std::byte> new_file(0x1000, std::byte{0});
  const std::vector<std::byte> body = {std::byte{0x89}, std::byte{0xc8}, std::byte{0xc3}};
  for (const std::size_t at : {std::size_t{0}, std::size_t{0x10}}) {
    std::copy(body.begin(), body.end(), old_file.begin() + static_cast<std::ptrdiff_t>(at));
  }
  for (const std::size_t at : {std::size_t{0x100}, std::size_t{0x110}}) {
    std::copy(body.begin(), body.end(), new_file.begin() + static_cast<std::ptrdiff_t>(at));
  }
  const AnalysisResult old_analysis =
      synthetic_analysis(old_image, old_file,
                         {make_function("twin_a", 0x1000, 0x1003, true),
                          make_function("twin_b", 0x1010, 0x1013, true)});
  const AnalysisResult new_analysis =
      synthetic_analysis(new_image, new_file,
                         {make_function("twin_a", 0x1100, 0x1103, true),
                          make_function("twin_b", 0x1110, 0x1113, true)});

  auto result =
      donkey::diff_images(old_image, old_file, old_analysis, new_image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().matches.empty());
  EXPECT_TRUE(result.value().added.empty());
  EXPECT_TRUE(result.value().removed.empty());
  ASSERT_EQ(result.value().ambiguous.size(), 1U);
  const donkey::DiffAmbiguous& group = result.value().ambiguous[0];
  EXPECT_EQ(group.stage, "masked_hash");
  EXPECT_EQ(group.old_candidates, (std::vector<std::uint64_t>{0x1000, 0x1010}));
  EXPECT_EQ(group.new_candidates, (std::vector<std::uint64_t>{0x1100, 0x1110}));
}

TEST(Diff, StubsAreExcludedNotPaired) {
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  std::vector<std::byte> file(0x1000, std::byte{0});
  const std::vector<std::byte> body = {std::byte{0x89}, std::byte{0xc8}, std::byte{0xc3}};
  std::copy(body.begin(), body.end(), file.begin());
  Function old_stub = make_function("abort@plt", 0x1000, 0x1003);
  old_stub.import_name = "abort";
  Function new_stub = make_function("abort@plt", 0x1000, 0x1003);
  new_stub.import_name = "abort";
  const AnalysisResult old_analysis = synthetic_analysis(old_image, file, {old_stub});
  const AnalysisResult new_analysis = synthetic_analysis(new_image, file, {new_stub});

  auto result = donkey::diff_images(old_image, file, old_analysis, new_image, file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().excluded_stubs, 2U);
  EXPECT_TRUE(result.value().matches.empty());
  EXPECT_TRUE(result.value().added.empty());
  EXPECT_TRUE(result.value().removed.empty());
}

TEST(Diff, NameAloneNeverPairs) {
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  std::vector<std::byte> old_file(0x1000, std::byte{0});
  std::vector<std::byte> new_file(0x1000, std::byte{0});
  const std::vector<std::byte> old_body = {std::byte{0x89}, std::byte{0xc8}, std::byte{0x83},
                                           std::byte{0xc0}, std::byte{0x01}, std::byte{0xc3}};
  const std::vector<std::byte> new_body = {std::byte{0x89}, std::byte{0xc8}, std::byte{0x6b},
                                           std::byte{0xc0}, std::byte{0x03}, std::byte{0xc3}};
  std::copy(old_body.begin(), old_body.end(), old_file.begin());
  std::copy(new_body.begin(), new_body.end(), new_file.begin());
  const AnalysisResult old_analysis =
      synthetic_analysis(old_image, old_file, {make_function("diff_named", 0x1000, 0x1006, true)});
  const AnalysisResult new_analysis =
      synthetic_analysis(new_image, new_file, {make_function("diff_named", 0x1000, 0x1006, true)});

  auto result =
      donkey::diff_images(old_image, old_file, old_analysis, new_image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().matches.empty());
  ASSERT_FALSE(result.value().ambiguous.empty());
  EXPECT_EQ(result.value().ambiguous[0].stage, "call_graph_cfg");
  EXPECT_TRUE(in_candidates(result.value().ambiguous[0], true, 0x1000));
  EXPECT_TRUE(in_candidates(result.value().ambiguous[0], false, 0x1000));
}

TEST(Diff, ThunksFollowTheirTargets) {
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x2000, 0x1000);
  std::vector<std::byte> old_file(0x1000, std::byte{0});
  std::vector<std::byte> new_file(0x1000, std::byte{0});
  const std::vector<std::byte> target = {std::byte{0x89}, std::byte{0xc8}, std::byte{0x83},
                                         std::byte{0xc0}, std::byte{0x07}, std::byte{0xc3}};
  std::copy(target.begin(), target.end(), old_file.begin());
  std::copy(target.begin(), target.end(), new_file.begin());
  std::vector<std::byte> old_thunk(5, std::byte{0});
  old_thunk[0] = std::byte{0xe9};
  put32(old_thunk, 1, static_cast<std::uint32_t>(0x1000 - 0x1105));
  std::vector<std::byte> new_thunk(5, std::byte{0});
  new_thunk[0] = std::byte{0xe9};
  put32(new_thunk, 1, static_cast<std::uint32_t>(0x2000 - 0x2105));
  std::copy(old_thunk.begin(), old_thunk.end(), old_file.begin() + 0x100);
  std::copy(new_thunk.begin(), new_thunk.end(), new_file.begin() + 0x100);
  Function old_target = make_function("diff_target", 0x1000, 0x1006, true);
  Function new_target = make_function("diff_target", 0x2000, 0x2006, true);
  Function old_thunk_fn = make_function("j_diff_target", 0x1100, 0x1105);
  old_thunk_fn.thunk = true;
  old_thunk_fn.thunk_target = 0x1000;
  Function new_thunk_fn = make_function("j_diff_target", 0x2100, 0x2105);
  new_thunk_fn.thunk = true;
  new_thunk_fn.thunk_target = 0x2000;
  const AnalysisResult old_analysis =
      synthetic_analysis(old_image, old_file, {old_target, old_thunk_fn});
  const AnalysisResult new_analysis =
      synthetic_analysis(new_image, new_file, {new_target, new_thunk_fn});

  auto result =
      donkey::diff_images(old_image, old_file, old_analysis, new_image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().matches.size(), 2U);
  const donkey::DiffPair* thunk_pair = find_pair(result.value(), "j_diff_target");
  ASSERT_NE(thunk_pair, nullptr);
  EXPECT_EQ(thunk_pair->status, DiffStatus::Matched);
  EXPECT_EQ(thunk_pair->evidence, "thunk_target");
  EXPECT_EQ(thunk_pair->old_address, 0x1100U);
  EXPECT_EQ(thunk_pair->new_address, 0x2100U);
  const donkey::DiffPair* target_pair = find_pair(result.value(), "diff_target");
  ASSERT_NE(target_pair, nullptr);
  EXPECT_EQ(target_pair->status, DiffStatus::Identical);
}

TEST(Diff, DifferentArchitecturesAreRefused) {
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x100);
  BinaryImage new_image = make_image(Architecture::AArch64, 64, 0x1000, 0x100);
  const std::vector<std::byte> file(0x100, std::byte{0});
  const AnalysisResult old_analysis = synthetic_analysis(old_image, file, {});
  const AnalysisResult new_analysis = synthetic_analysis(new_image, file, {});
  auto result = donkey::diff_images(old_image, file, old_analysis, new_image, file, new_analysis);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "diff.architecture");

  new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x100);
  new_image.endian = Endian::Big;
  auto endian_result =
      donkey::diff_images(old_image, file, old_analysis, new_image, file, new_analysis);
  ASSERT_FALSE(endian_result.has_value());
  EXPECT_EQ(endian_result.diagnostic().code, "diff.architecture");
}

TEST(Diff, TinyAndTruncatedImagesAreCountedNotPaired) {
  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x100);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x100);
  const std::vector<std::byte> file(0x100, std::byte{0xc3});
  Function no_extent;
  no_extent.name = "diff_noextent";
  no_extent.address = 0x1000;
  no_extent.has_extent = false;
  no_extent.from_symbol = true;
  const AnalysisResult old_analysis = synthetic_analysis(old_image, file, {no_extent});
  const AnalysisResult new_analysis = synthetic_analysis(new_image, file, {});
  auto result = donkey::diff_images(old_image, file, old_analysis, new_image, file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_EQ(result.value().excluded_no_extent, 1U);
  EXPECT_EQ(result.value().old_functions, 1U);
  EXPECT_EQ(result.value().new_functions, 0U);
  EXPECT_TRUE(result.value().matches.empty());
  EXPECT_TRUE(result.value().added.empty());
  EXPECT_TRUE(result.value().removed.empty());

  // An extent past the end of a tiny file has unreadable bytes.
  const BinaryImage tiny_image = make_image(Architecture::X86_64, 64, 0x1000, 8);
  const std::vector<std::byte> tiny_file(8, std::byte{0xc3});
  const AnalysisResult tiny_analysis =
      synthetic_analysis(tiny_image, tiny_file, {make_function("diff_truncated", 0x1000, 0x1010)});
  auto truncated =
      donkey::diff_images(tiny_image, tiny_file, tiny_analysis, new_image, file, new_analysis);
  ASSERT_TRUE(truncated.has_value()) << truncated.diagnostic().message;
  EXPECT_EQ(truncated.value().excluded_no_extent, 1U);
  EXPECT_TRUE(truncated.value().matches.empty());

  // A function right at the top of the 64-bit address space is handled without overflow.
  const BinaryImage high_image = make_image(Architecture::X86_64, 64, 0xfffffffffffffff8ULL, 4);
  const std::vector<std::byte> high_file(4, std::byte{0xc3});
  const AnalysisResult high_analysis = synthetic_analysis(
      high_image, high_file,
      {make_function("diff_high_va", 0xfffffffffffffff8ULL, 0xffffffffffffffffULL)});
  auto high_res =
      donkey::diff_images(high_image, high_file, high_analysis, new_image, file, new_analysis);
  ASSERT_TRUE(high_res.has_value()) << high_res.diagnostic().message;
  EXPECT_EQ(high_res.value().excluded_no_extent, 1U);
  EXPECT_TRUE(high_res.value().matches.empty());
}

TEST(Diff, Crc32CollisionInMaskedTailDoesNotPairIdentical) {
  // The Stage A grouping key is length + wildcards + the first 32 bytes + the CRC-32 of the
  // masked tail. These two 43-byte bodies share all of it: 32 NOPs (the whole prefix), then
  // `mov eax, imm32; mov ecx, imm32; ret` with immediates chosen so the tail CRC-32
  // collides (verified below with the production CRC). Only a full masked-byte comparison
  // tells them apart, so they must not pair as identical by masked_hash.
  const auto body = [](std::uint32_t first, std::uint32_t second) {
    std::vector<std::byte> bytes(32, std::byte{0x90});
    const auto append32 = [&bytes](std::byte opcode, std::uint32_t value) {
      bytes.push_back(opcode);
      for (std::size_t i = 0; i < 4; ++i) {
        bytes.push_back(static_cast<std::byte>((value >> (8U * i)) & 0xFFU));
      }
    };
    append32(std::byte{0xb8}, first);
    append32(std::byte{0xb9}, second);
    bytes.push_back(std::byte{0xc3});
    return bytes;
  };
  const std::vector<std::byte> old_body = body(0x62a68382U, 0xbe7d5b03U);
  const std::vector<std::byte> new_body = body(0xf51d4cafU, 0x5e0943caU);
  ASSERT_EQ(old_body.size(), 43U);
  ASSERT_NE(old_body, new_body);
  const std::span<const std::byte> old_tail(old_body.data() + 32, old_body.size() - 32);
  const std::span<const std::byte> new_tail(new_body.data() + 32, new_body.size() - 32);
  ASSERT_EQ(donkey::gnu_crc32(old_tail), donkey::gnu_crc32(new_tail))
      << "the crafted pair no longer collides; the test premise is gone";

  const BinaryImage old_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  const BinaryImage new_image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);
  std::vector<std::byte> old_file(0x1000, std::byte{0});
  std::vector<std::byte> new_file(0x1000, std::byte{0});
  std::copy(old_body.begin(), old_body.end(), old_file.begin());
  std::copy(new_body.begin(), new_body.end(), new_file.begin());
  const AnalysisResult old_analysis =
      synthetic_analysis(old_image, old_file, {make_function("crc_old", 0x1000, 0x102b)});
  const AnalysisResult new_analysis =
      synthetic_analysis(new_image, new_file, {make_function("crc_new", 0x1000, 0x102b)});

  auto result =
      donkey::diff_images(old_image, old_file, old_analysis, new_image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().matches.empty())
      << "a CRC-32 collision in the masked tail paired different functions";
  ASSERT_EQ(result.value().removed.size(), 1U);
  EXPECT_EQ(result.value().removed[0].name, "crc_old");
  ASSERT_EQ(result.value().added.size(), 1U);
  EXPECT_EQ(result.value().added[0].name, "crc_new");
}

TEST(Diff, InternalBranchTargetMustAgreeButRelocatedInternalTargetPairs) {
  // `call rel32; nop x10; ret` (16 bytes). The call target is inside the extent, so it is
  // normalized to its offset from the function start rather than masked away outright.
  const auto body = [](std::int32_t relative) {
    std::vector<std::byte> bytes(16, std::byte{0x90});
    bytes[0] = std::byte{0xe8};
    put32(bytes, 1, static_cast<std::uint32_t>(relative));
    bytes[15] = std::byte{0xc3};
    return bytes;
  };
  const BinaryImage image = make_image(Architecture::X86_64, 64, 0x1000, 0x1000);

  {  // Differing internal targets (offsets 6 and 10): no identical pairing.
    std::vector<std::byte> old_file(0x1000, std::byte{0});
    std::vector<std::byte> new_file(0x1000, std::byte{0});
    const std::vector<std::byte> old_body = body(1);
    const std::vector<std::byte> new_body = body(5);
    std::copy(old_body.begin(), old_body.end(), old_file.begin());
    std::copy(new_body.begin(), new_body.end(), new_file.begin());
    const AnalysisResult old_analysis =
        synthetic_analysis(image, old_file, {make_function("internal_old", 0x1000, 0x1010)});
    const AnalysisResult new_analysis =
        synthetic_analysis(image, new_file, {make_function("internal_new", 0x1000, 0x1010)});
    auto result = donkey::diff_images(image, old_file, old_analysis, image, new_file, new_analysis);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    EXPECT_TRUE(result.value().matches.empty())
        << "functions differing only in an internal call target paired";
    EXPECT_EQ(result.value().removed.size(), 1U);
    EXPECT_EQ(result.value().added.size(), 1U);
  }

  {  // Same internal offset after relocation (absolute targets 0x1006 and 0x1106): identical.
    std::vector<std::byte> old_file(0x1000, std::byte{0});
    std::vector<std::byte> new_file(0x1000, std::byte{0});
    const std::vector<std::byte> old_body = body(1);
    const std::vector<std::byte> new_body = body(1);
    std::copy(old_body.begin(), old_body.end(), old_file.begin());
    std::copy(new_body.begin(), new_body.end(), new_file.begin() + 0x100);
    const AnalysisResult old_analysis =
        synthetic_analysis(image, old_file, {make_function("internal_old", 0x1000, 0x1010)});
    const AnalysisResult new_analysis =
        synthetic_analysis(image, new_file, {make_function("internal_new", 0x1100, 0x1110)});
    auto result = donkey::diff_images(image, old_file, old_analysis, image, new_file, new_analysis);
    ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
    ASSERT_EQ(result.value().matches.size(), 1U);
    EXPECT_EQ(result.value().matches[0].status, DiffStatus::Identical);
    EXPECT_EQ(result.value().matches[0].evidence, "masked_hash");
  }
}

TEST(Diff, GeneratedCallChainMatchesPromptly) {
  // A generated chain at scale: 320 links, each calling a shared helper (paired identical
  // by Stage A) and, in the old build only, the previous link. Each link's body carries a
  // unique mnemonic multiset (its own Stage C group) and a different unmapped immediate
  // per build, so only Stage C can pair old and new links (`changed`). The candidate test
  // passes per link: the still-unpaired chain neighbours are excluded from the translated
  // caller/callee sets, matching the new build's helper-only call graph, and the unique
  // equal symbol name completes the candidate. Stage C must work through the whole chain
  // promptly on its dirty-group worklist, not by rescanning every group per round.
  constexpr std::size_t kChain = 320;
  constexpr std::uint64_t kBase = 0x10000;
  constexpr std::size_t kSlot = 0x40;
  constexpr std::size_t kTextSize = (kChain + 1) * kSlot;
  const std::uint64_t helper = kBase + kChain * kSlot;
  const BinaryImage image = make_image(Architecture::X86_64, 64, kBase, kTextSize);

  // The i-th composition of 20 into (nop, inc eax, mov eax,eax, xor eax,eax) counts.
  const auto composition = [](std::size_t index) {
    std::array<std::size_t, 4> counts{0, 0, 0, 0};
    std::size_t seen = 0;
    for (std::size_t a = 0; a <= 20; ++a) {
      for (std::size_t b = 0; b + a <= 20; ++b) {
        for (std::size_t c = 0; c + a + b <= 20; ++c) {
          if (seen++ == index) {
            return std::array<std::size_t, 4>{a, b, c, 20 - a - b - c};
          }
        }
      }
    }
    return counts;
  };
  const auto body = [&composition](std::size_t index, std::uint64_t at, std::uint32_t immediate) {
    const std::array<std::size_t, 4> counts = composition(index);
    std::vector<std::byte> bytes;
    const auto append = [&bytes](std::initializer_list<std::byte> part) {
      bytes.insert(bytes.end(), part.begin(), part.end());
    };
    for (std::size_t i = 0; i < counts[0]; ++i) {
      append({std::byte{0x90}});  // nop
    }
    for (std::size_t i = 0; i < counts[1]; ++i) {
      append({std::byte{0xff}, std::byte{0xc0}});  // inc eax
    }
    for (std::size_t i = 0; i < counts[2]; ++i) {
      append({std::byte{0x89}, std::byte{0xc0}});  // mov eax, eax
    }
    for (std::size_t i = 0; i < counts[3]; ++i) {
      append({std::byte{0x31}, std::byte{0xc0}});  // xor eax, eax
    }
    append({std::byte{0xb8}});  // mov eax, imm32 (differs per build: no Stage A/B pair)
    for (std::size_t i = 0; i < 4; ++i) {
      bytes.push_back(static_cast<std::byte>((immediate >> (8U * i)) & 0xFFU));
    }
    append({std::byte{0xe8}});  // call helper
    const std::uint64_t call_end = at + bytes.size() + 4;
    const std::uint32_t relative = static_cast<std::uint32_t>(helper - call_end);
    for (std::size_t i = 0; i < 4; ++i) {
      bytes.push_back(static_cast<std::byte>((relative >> (8U * i)) & 0xFFU));
    }
    append({std::byte{0xc3}});  // ret
    return bytes;
  };

  std::vector<std::byte> old_file(kTextSize, std::byte{0});
  std::vector<std::byte> new_file(kTextSize, std::byte{0});
  std::vector<Function> old_functions;
  std::vector<Function> new_functions;
  for (std::size_t i = 0; i < kChain; ++i) {
    const std::uint64_t at = kBase + i * kSlot;
    const std::string name = "chain_" + std::to_string(i);
    const std::vector<std::byte> old_body = body(i, at, 0x21000U + static_cast<std::uint32_t>(i));
    const std::vector<std::byte> new_body = body(i, at, 0x31000U + static_cast<std::uint32_t>(i));
    ASSERT_LE(old_body.size(), kSlot);
    ASSERT_LE(new_body.size(), kSlot);
    std::copy(old_body.begin(), old_body.end(),
              old_file.begin() + static_cast<std::ptrdiff_t>(i * kSlot));
    std::copy(new_body.begin(), new_body.end(),
              new_file.begin() + static_cast<std::ptrdiff_t>(i * kSlot));
    old_functions.push_back(make_function(name, at, at + old_body.size(), true));
    new_functions.push_back(make_function(name, at, at + new_body.size(), true));
  }
  const std::vector<std::byte> helper_body = {std::byte{0x89}, std::byte{0xc0}, std::byte{0xc3}};
  std::copy(helper_body.begin(), helper_body.end(),
            old_file.begin() + static_cast<std::ptrdiff_t>(kChain * kSlot));
  std::copy(helper_body.begin(), helper_body.end(),
            new_file.begin() + static_cast<std::ptrdiff_t>(kChain * kSlot));
  old_functions.push_back(make_function("chain_helper", helper, helper + helper_body.size(), true));
  new_functions.push_back(make_function("chain_helper", helper, helper + helper_body.size(), true));

  AnalysisResult old_analysis = synthetic_analysis(image, old_file, old_functions);
  AnalysisResult new_analysis = synthetic_analysis(image, new_file, new_functions);
  for (std::size_t i = 0; i < kChain; ++i) {
    const std::uint64_t at = kBase + i * kSlot;
    if (i > 0) {
      old_analysis.call_graph.edges.push_back(
          donkey::CallGraphEdge{kBase + (i - 1) * kSlot, at, 0});
    }
    old_analysis.call_graph.edges.push_back(donkey::CallGraphEdge{at, helper, 0});
    new_analysis.call_graph.edges.push_back(donkey::CallGraphEdge{at, helper, 0});
  }

  auto result = donkey::diff_images(image, old_file, old_analysis, image, new_file, new_analysis);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_FALSE(result.value().partial);
  ASSERT_EQ(result.value().matches.size(), kChain + 1);
  EXPECT_TRUE(result.value().added.empty());
  EXPECT_TRUE(result.value().removed.empty());
  const donkey::DiffPair* helper_pair = find_pair(result.value(), "chain_helper");
  ASSERT_NE(helper_pair, nullptr);
  EXPECT_EQ(helper_pair->status, DiffStatus::Identical);
  for (std::size_t i = 0; i < kChain; ++i) {
    const donkey::DiffPair* pair = find_pair(result.value(), "chain_" + std::to_string(i));
    ASSERT_NE(pair, nullptr) << "chain link " << i << " is not paired";
    EXPECT_EQ(pair->status, DiffStatus::Changed) << "chain link " << i;
    EXPECT_EQ(pair->evidence, "call_graph_cfg") << "chain link " << i;
  }
}

#ifdef DONKEY_DIFF_V1_PATH
TEST(Diff, CorpusPairMatchesTheKnownChanges) {
  auto old_loaded = donkey::load_binary(DONKEY_DIFF_V1_PATH);
  auto new_loaded = donkey::load_binary(DONKEY_DIFF_V2_PATH);
  ASSERT_TRUE(old_loaded.has_value()) << old_loaded.diagnostic().message;
  ASSERT_TRUE(new_loaded.has_value()) << new_loaded.diagnostic().message;
  auto old_analysis = donkey::analyze(old_loaded.value().image, old_loaded.value().data);
  auto new_analysis = donkey::analyze(new_loaded.value().image, new_loaded.value().data);
  ASSERT_TRUE(old_analysis.has_value()) << old_analysis.diagnostic().message;
  ASSERT_TRUE(new_analysis.has_value()) << new_analysis.diagnostic().message;
  auto result =
      donkey::diff_images(old_loaded.value().image, old_loaded.value().data, old_analysis.value(),
                          new_loaded.value().image, new_loaded.value().data, new_analysis.value());
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  const donkey::DiffResult& diff = result.value();

  const auto paired = [&diff](const std::string& name) {
    for (const donkey::DiffPair& pair : diff.matches) {
      if (normalized(pair.old_name) == name) {
        return &pair;
      }
    }
    return static_cast<const donkey::DiffPair*>(nullptr);
  };
  for (const char* unchanged :
       {"diff_helper", "diff_caller", "diff_unchanged_add", "diff_unchanged_mix"}) {
    const donkey::DiffPair* pair = paired(unchanged);
    ASSERT_NE(pair, nullptr) << unchanged << " is not paired";
    EXPECT_EQ(normalized(pair->new_name), unchanged);
  }
  const donkey::DiffPair* changed = paired("diff_changed");
  ASSERT_NE(changed, nullptr) << "diff_changed is not paired";
  EXPECT_EQ(changed->status, DiffStatus::Changed);
  EXPECT_EQ(changed->evidence, "call_graph_cfg");
  EXPECT_EQ(normalized(changed->new_name), "diff_changed");

  bool added_seen = false;
  for (const donkey::DiffFunctionRef& ref : diff.added) {
    added_seen = added_seen || normalized(ref.name) == "diff_added";
  }
  EXPECT_TRUE(added_seen);
  bool removed_seen = false;
  for (const donkey::DiffFunctionRef& ref : diff.removed) {
    removed_seen = removed_seen || normalized(ref.name) == "diff_removed";
  }
  EXPECT_TRUE(removed_seen);

#ifndef _MSC_VER
  // MSVC's linker folds identical bodies, so the twins are covered by the unit test above.
  EXPECT_EQ(paired("diff_twin_a"), nullptr);
  EXPECT_EQ(paired("diff_twin_b"), nullptr);
  const auto address_of = [](const AnalysisResult& analysis, const std::string& name) {
    for (const Function& function : analysis.functions) {
      if (normalized(function.name) == name) {
        return function.address;
      }
    }
    return std::uint64_t{0};
  };
  const std::uint64_t old_twin_a = address_of(old_analysis.value(), "diff_twin_a");
  const std::uint64_t old_twin_b = address_of(old_analysis.value(), "diff_twin_b");
  const std::uint64_t new_twin_a = address_of(new_analysis.value(), "diff_twin_a");
  const std::uint64_t new_twin_b = address_of(new_analysis.value(), "diff_twin_b");
  ASSERT_NE(old_twin_a, 0U);
  ASSERT_NE(old_twin_b, 0U);
  ASSERT_NE(new_twin_a, 0U);
  ASSERT_NE(new_twin_b, 0U);
  bool twins_ambiguous = false;
  for (const donkey::DiffAmbiguous& group : diff.ambiguous) {
    twins_ambiguous =
        twins_ambiguous ||
        (in_candidates(group, true, old_twin_a) && in_candidates(group, true, old_twin_b) &&
         in_candidates(group, false, new_twin_a) && in_candidates(group, false, new_twin_b));
  }
  EXPECT_TRUE(twins_ambiguous);
#endif

  // No pairing contradicts the symbols: a designed name only ever pairs with itself.
  const std::vector<std::string> designed = {
      "diff_helper", "diff_caller",  "diff_unchanged_add", "diff_unchanged_mix", "diff_changed",
      "diff_added",  "diff_removed", "diff_twin_a",        "diff_twin_b"};
  const auto is_designed = [&designed](const std::string& name) {
    const std::string plain = normalized(name);
    return std::find(designed.begin(), designed.end(), plain) != designed.end();
  };
  for (const donkey::DiffPair& pair : diff.matches) {
    if (is_designed(pair.old_name) || is_designed(pair.new_name)) {
      EXPECT_EQ(normalized(pair.old_name), normalized(pair.new_name))
          << pair.old_name << " -> " << pair.new_name;
    }
  }
}
#endif
