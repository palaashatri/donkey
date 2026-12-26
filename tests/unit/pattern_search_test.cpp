#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/analysis/pattern_search.h"
#include "donkey/binary/image.h"
#include "donkey/decode/decode.h"

namespace {

std::vector<std::byte> to_bytes(std::initializer_list<unsigned> values) {
  std::vector<std::byte> out;
  out.reserve(values.size());
  for (const unsigned v : values) {
    out.push_back(static_cast<std::byte>(v));
  }
  return out;
}

donkey::BinaryImage make_image(donkey::Architecture arch, std::uint64_t code_va,
                               std::size_t code_size, std::uint64_t rodata_va = 0,
                               std::size_t rodata_size = 0) {
  donkey::BinaryImage image;
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = arch;
  image.bits = 64;
  image.endian = donkey::Endian::Little;
  donkey::Section text;
  text.name = ".text";
  text.address = code_va;
  text.file_offset = 0;
  text.file_size = code_size;
  text.virtual_size = code_size;
  text.executable = true;
  text.readable = true;
  text.has_file_data = true;
  image.sections.push_back(text);
  if (rodata_size > 0U) {
    donkey::Section ro;
    ro.name = ".rodata";
    ro.address = rodata_va;
    ro.file_offset = code_size;
    ro.file_size = rodata_size;
    ro.virtual_size = rodata_size;
    ro.executable = false;
    ro.readable = true;
    ro.has_file_data = true;
    image.sections.push_back(ro);
  }
  return image;
}

TEST(PatternSearch, ParseAndFormatRoundTripsBytesNibblesAndBitmasks) {
  const auto parsed = donkey::parse_masked_pattern("48  8D\t?? ?5\nA? 1F/FC");
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().bytes.size(), 6U);
  EXPECT_EQ(parsed.value().bytes[0].value, 0x48U);
  EXPECT_EQ(parsed.value().bytes[0].mask, 0xFFU);
  EXPECT_EQ(parsed.value().bytes[2].mask, 0x00U);
  EXPECT_EQ(parsed.value().bytes[3].value, 0x05U);
  EXPECT_EQ(parsed.value().bytes[3].mask, 0x0FU);
  EXPECT_EQ(parsed.value().bytes[4].value, 0xA0U);
  EXPECT_EQ(parsed.value().bytes[4].mask, 0xF0U);
  EXPECT_EQ(parsed.value().bytes[5].value, 0x1CU);
  EXPECT_EQ(parsed.value().bytes[5].mask, 0xFCU);

  const std::string formatted = donkey::format_masked_pattern(parsed.value());
  EXPECT_EQ(formatted, "48 8d ?? ?5 a? 1c/fc");
  const auto reparsed = donkey::parse_masked_pattern(formatted);
  ASSERT_TRUE(reparsed.has_value());
  EXPECT_EQ(donkey::format_masked_pattern(reparsed.value()), formatted);

  for (const char* bad : {"", "   ", "?? ??", "zz", "12/00", "12/gg", "48a"}) {
    const auto res = donkey::parse_masked_pattern(bad);
    ASSERT_FALSE(res.has_value()) << bad;
    EXPECT_EQ(res.diagnostic().code, "search.pattern") << bad;
  }
  const auto too_long = donkey::parse_masked_pattern("48 8d 05", 2);
  ASSERT_FALSE(too_long.has_value());
  EXPECT_EQ(too_long.diagnostic().code, "search.pattern");
}

TEST(PatternSearch, X86_64MasksCallsRipRelativeDisplacementsAndImmediates) {
  // Seq 1 @ 0x1000: lea rax, [rip+0x10]; add eax, 0x11223344; call 0x1050; ret
  // Seq 2 @ 0x1012: lea rax, [rip+0x80]; add eax, 0x55667788; call 0x1090; ret
  // Non-match @ 0x1024: lea rcx, [rip+0x10]; add eax, 0x11223344; call 0x1050; ret
  const auto code = to_bytes({
      0x48, 0x8d, 0x05, 0x10, 0x00, 0x00, 0x00,  // 0x1000 (7)
      0x05, 0x44, 0x33, 0x22, 0x11,              // 0x1007 (5)
      0xe8, 0x3f, 0x00, 0x00, 0x00,              // 0x100c (5)
      0xc3,                                      // 0x1011 (1)
      0x48, 0x8d, 0x05, 0x80, 0x00, 0x00, 0x00,  // 0x1012 (7)
      0x05, 0x88, 0x77, 0x66, 0x55,              // 0x1019 (5)
      0xe8, 0x6d, 0x00, 0x00, 0x00,              // 0x101e (5)
      0xc3,                                      // 0x1023 (1)
      0x48, 0x8d, 0x0d, 0x10, 0x00, 0x00, 0x00,  // 0x1024 (7) lea rcx, ...
      0x05, 0x44, 0x33, 0x22, 0x11,              // 0x102b (5)
      0xe8, 0x1b, 0x00, 0x00, 0x00,              // 0x1030 (5)
      0xc3,                                      // 0x1035 (1)
  });

  auto decoder = donkey::Decoder::create(donkey::Architecture::X86_64, donkey::Endian::Little);
  ASSERT_TRUE(decoder.has_value()) << decoder.diagnostic().message;
  const auto stream = decoder.value().decode(code, 0x1000, 64);
  ASSERT_TRUE(stream.has_value()) << stream.diagnostic().message;
  ASSERT_GE(stream.value().instructions.size(), 12U);

  const std::span<const donkey::Instruction> seq1(stream.value().instructions.data(), 4);
  const auto pat = donkey::build_masked_instruction_pattern(donkey::Architecture::X86_64, seq1);
  ASSERT_TRUE(pat.has_value()) << pat.diagnostic().message;
  EXPECT_EQ(donkey::format_masked_pattern(pat.value()),
            "48 8d 05 ?? ?? ?? ?? 05 ?? ?? ?? ?? e8 ?? ?? ?? ?? c3");

  const donkey::BinaryImage image = make_image(donkey::Architecture::X86_64, 0x1000, code.size());
  const auto raw_hits = donkey::search_masked_pattern(image, code, pat.value());
  ASSERT_TRUE(raw_hits.has_value());
  EXPECT_FALSE(raw_hits.value().truncated);
  EXPECT_EQ(raw_hits.value().addresses, (std::vector<std::uint64_t>{0x1000, 0x1012}));

  const auto instr_hits =
      donkey::search_instruction_sequence(stream.value().instructions, pat.value());
  ASSERT_TRUE(instr_hits.has_value());
  EXPECT_EQ(instr_hits.value().addresses, (std::vector<std::uint64_t>{0x1000, 0x1012}));
}

TEST(PatternSearch, MasksFieldsWhereTheyAreEncoded) {
  auto decoder = donkey::Decoder::create(donkey::Architecture::X86_64, donkey::Endian::Little);
  ASSERT_TRUE(decoder.has_value());
  const auto masked = [&](const std::vector<std::uint8_t>& code, bool immediates) {
    std::vector<std::byte> bytes;
    for (const std::uint8_t b : code) {
      bytes.push_back(static_cast<std::byte>(b));
    }
    auto instruction = decoder.value().decode_one(bytes, 0x1000);
    EXPECT_TRUE(instruction.has_value());
    donkey::InstructionMaskOptions options;
    options.mask_immediates = immediates;
    auto pattern = donkey::build_masked_instruction_pattern(
        donkey::Architecture::X86_64, std::span(&instruction.value(), 1), options);
    EXPECT_TRUE(pattern.has_value());
    return pattern.has_value() ? donkey::format_masked_pattern(pattern.value()) : std::string();
  };
  // add byte ptr [rax], 0: only the immediate is masked, not the ModR/M byte before it.
  EXPECT_EQ(masked({0x80, 0x00, 0x00}, true), "80 00 ??");
  EXPECT_EQ(masked({0xc6, 0x00, 0x00}, true), "c6 00 ??");
  // mov dword ptr [rip+0x10], 0x11223344 with immediates kept: the displacement is masked.
  EXPECT_EQ(masked({0xc7, 0x05, 0x10, 0, 0, 0, 0x44, 0x33, 0x22, 0x11}, false),
            "c7 05 ?? ?? ?? ?? 44 33 22 11");
  // mov eax, [rax+0] with an encoded one-byte displacement.
  EXPECT_EQ(masked({0x8b, 0x40, 0x00}, true), "8b 40 ??");
}

TEST(PatternSearch, AArch64BitmasksAdrpAddBlSequences) {
  auto push_u32 = [](std::vector<std::byte>& out, std::uint32_t w) {
    for (int i = 0; i < 4; ++i) {
      out.push_back(static_cast<std::byte>((w >> (8 * i)) & 0xFFU));
    }
  };
  std::vector<std::byte> code;
  // Seq 1 @ 0x2000: adrp x0, #0x1000; add x0, x0, #0x10; bl +0x40; ret
  push_u32(code, 0x90000000U);
  push_u32(code, 0x91004000U);
  push_u32(code, 0x94000010U);
  push_u32(code, 0xD65F03C0U);
  // Seq 2 @ 0x2010: adrp x0, #0x3000; add x0, x0, #0x240; bl +0x80; ret
  push_u32(code, 0xB0000000U | (1U << 5U));
  push_u32(code, 0x91090000U);
  push_u32(code, 0x94000020U);
  push_u32(code, 0xD65F03C0U);
  // Non-match @ 0x2020: adrp x1, #0x1000; add x0, x0, #0x10; bl +0x40; ret
  push_u32(code, 0x90000001U);
  push_u32(code, 0x91004000U);
  push_u32(code, 0x94000010U);
  push_u32(code, 0xD65F03C0U);

  auto decoder = donkey::Decoder::create(donkey::Architecture::AArch64, donkey::Endian::Little);
  ASSERT_TRUE(decoder.has_value()) << decoder.diagnostic().message;
  const auto stream = decoder.value().decode(code, 0x2000, 32);
  ASSERT_TRUE(stream.has_value()) << stream.diagnostic().message;
  ASSERT_EQ(stream.value().instructions.size(), 12U);

  const std::span<const donkey::Instruction> seq1(stream.value().instructions.data(), 4);
  const auto pat = donkey::build_masked_instruction_pattern(donkey::Architecture::AArch64, seq1);
  ASSERT_TRUE(pat.has_value()) << pat.diagnostic().message;

  const donkey::BinaryImage image = make_image(donkey::Architecture::AArch64, 0x2000, code.size());
  const auto raw_hits = donkey::search_masked_pattern(image, code, pat.value());
  ASSERT_TRUE(raw_hits.has_value());
  EXPECT_EQ(raw_hits.value().addresses, (std::vector<std::uint64_t>{0x2000, 0x2010}));

  const auto instr_hits =
      donkey::search_instruction_sequence(stream.value().instructions, pat.value());
  ASSERT_TRUE(instr_hits.has_value());
  EXPECT_EQ(instr_hits.value().addresses, (std::vector<std::uint64_t>{0x2000, 0x2010}));
}

TEST(PatternSearch, InstructionBoundarySearchAvoidsMidInstructionFalsePositives) {
  // 0x1000: mov eax, 0x000090c3 (bytes: b8 c3 90 00 00) -> contains `c3 90` inside immediate!
  // 0x1005: ret; nop (bytes: c3 90)
  const auto code = to_bytes({0xb8, 0xc3, 0x90, 0x00, 0x00, 0xc3, 0x90});
  auto decoder = donkey::Decoder::create(donkey::Architecture::X86_64, donkey::Endian::Little);
  ASSERT_TRUE(decoder.has_value());
  const auto stream = decoder.value().decode(code, 0x1000, 16);
  ASSERT_TRUE(stream.has_value());

  const auto pat = donkey::parse_masked_pattern("c3 90");
  ASSERT_TRUE(pat.has_value());
  const donkey::BinaryImage image = make_image(donkey::Architecture::X86_64, 0x1000, code.size());
  const auto raw_hits = donkey::search_masked_pattern(image, code, pat.value());
  ASSERT_TRUE(raw_hits.has_value());
  EXPECT_EQ(raw_hits.value().addresses, (std::vector<std::uint64_t>{0x1001, 0x1005}));

  const auto instr_hits =
      donkey::search_instruction_sequence(stream.value().instructions, pat.value());
  ASSERT_TRUE(instr_hits.has_value());
  EXPECT_EQ(instr_hits.value().addresses, (std::vector<std::uint64_t>{0x1005}));
}

TEST(PatternSearch, RespectsExecutableOnlyMaxHitsAndCancellation) {
  const auto bytes = to_bytes({
      0x55, 0x48, 0x89, 0xe5, 0x55, 0x48, 0x89, 0xe5,  // .text (2 hits)
      0x55, 0x48, 0x89, 0xe5,                          // .rodata (1 hit)
  });
  const donkey::BinaryImage image = make_image(donkey::Architecture::X86_64, 0x1000, 8, 0x2000, 4);
  const auto pat = donkey::parse_masked_pattern("55 48 89 e5");
  ASSERT_TRUE(pat.has_value());

  const auto exec_hits = donkey::search_masked_pattern(image, bytes, pat.value());
  ASSERT_TRUE(exec_hits.has_value());
  EXPECT_EQ(exec_hits.value().addresses, (std::vector<std::uint64_t>{0x1000, 0x1004}));

  donkey::PatternSearchOptions all_sections;
  all_sections.executable_only = false;
  const auto all_hits = donkey::search_masked_pattern(image, bytes, pat.value(), all_sections);
  ASSERT_TRUE(all_hits.has_value());
  EXPECT_EQ(all_hits.value().addresses, (std::vector<std::uint64_t>{0x1000, 0x1004, 0x2000}));

  donkey::PatternSearchOptions cap1;
  cap1.executable_only = false;
  cap1.max_hits = 1;
  const auto capped = donkey::search_masked_pattern(image, bytes, pat.value(), cap1);
  ASSERT_TRUE(capped.has_value());
  EXPECT_TRUE(capped.value().truncated);
  EXPECT_EQ(capped.value().addresses.size(), 1U);

  donkey::PatternSearchOptions cap0;
  cap0.max_hits = 0;
  const auto zero_cap = donkey::search_masked_pattern(image, bytes, pat.value(), cap0);
  ASSERT_TRUE(zero_cap.has_value());
  EXPECT_TRUE(zero_cap.value().truncated);
  EXPECT_TRUE(zero_cap.value().addresses.empty());

  donkey::CancellationToken cancelled;
  cancelled.cancel();
  donkey::PatternSearchOptions cancel_opts;
  cancel_opts.cancellation_token = cancelled;
  const auto cancel_res = donkey::search_masked_pattern(image, bytes, pat.value(), cancel_opts);
  ASSERT_FALSE(cancel_res.has_value());
  EXPECT_EQ(cancel_res.diagnostic().code, "search.cancelled");
}

}  // namespace
