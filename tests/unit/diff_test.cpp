#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/diff.h"
#include "donkey/binary/image.h"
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
  std::vector<std::byte> old_push(0x1100, std::byte{0});
  std::vector<std::byte> new_push(0x1100, std::byte{0});
  const std::vector<std::byte> old_push_body = {std::byte{0x68}, std::byte{0x05}, std::byte{0x10},
                                                std::byte{0x00}, std::byte{0x00}, std::byte{0x58},
                                                std::byte{0xc3}};
  std::vector<std::byte> new_push_body = old_push_body;
  new_push_body[1] = std::byte{0x09};
  std::copy(old_push_body.begin(), old_push_body.end(), old_push.begin());
  std::copy(new_push_body.begin(), new_push_body.end(), new_push.begin());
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
  std::vector<std::byte> old_file(0x1100, std::byte{0});
  std::vector<std::byte> new_file(0x1100, std::byte{0});
  const std::vector<std::byte> old_body = {std::byte{0x8b}, std::byte{0x05}, std::byte{0x00},
                                           std::byte{0x20}, std::byte{0x00}, std::byte{0x00},
                                           std::byte{0xc3}};
  std::vector<std::byte> new_body = old_body;
  new_body[3] = std::byte{0x30};
  std::copy(old_body.begin(), old_body.end(), old_file.begin());
  std::copy(new_body.begin(), new_body.end(), new_file.begin());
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
