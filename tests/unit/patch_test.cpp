#include "donkey/patch/patch.h"

#include <gtest/gtest.h>

#include <cstring>
#include <filesystem>
#include <fstream>

#include "donkey/core/sha256.h"
#include "donkey/decode/decode.h"
#include "test_io.h"

namespace donkey {
namespace {

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/binaries/" + name;
}

std::vector<uint8_t> read_file_bytes(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  return donkey_test::read_stream<std::vector<uint8_t>>(in);
}

TEST(PatchTest, RejectsEmptyReplacement) {
  PatchManager manager;
  const uint8_t orig[] = {0x90};
  auto res = manager.stage_patch(0x10, orig, {});
  EXPECT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "patch.empty_replacement");
}

TEST(PatchTest, InBufferApplyAndRevertWithCallback) {
  std::vector<uint8_t> buffer = {0x55, 0x48, 0x89, 0xe5, 0x90, 0xc3};
  PatchManager manager;

  bool invalidated = false;
  uint64_t inv_offset = 0;
  size_t inv_size = 0;
  manager.set_invalidation_callback([&](uint64_t offset, size_t size) {
    invalidated = true;
    inv_offset = offset;
    inv_size = size;
  });

  const uint8_t expected_orig[] = {0x90};
  const uint8_t repl[] = {0xcc};
  auto stage_res = manager.stage_patch(4, expected_orig, repl, "Breakpoint patch", "tester");
  ASSERT_TRUE(stage_res.has_value());
  uint64_t patch_id = stage_res.value();

  // Test mismatch detection
  std::vector<uint8_t> bad_buffer = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  auto bad_apply = manager.apply_patch(patch_id, bad_buffer);
  EXPECT_FALSE(bad_apply.has_value());
  EXPECT_EQ(bad_apply.diagnostic().code, "patch.original_bytes_mismatch");

  // Apply to real buffer
  auto apply_res = manager.apply_patch(patch_id, buffer);
  ASSERT_TRUE(apply_res.has_value());
  EXPECT_EQ(buffer[4], 0xcc);
  EXPECT_TRUE(invalidated);
  EXPECT_EQ(inv_offset, 4U);
  EXPECT_EQ(inv_size, 1U);

  // Preview diffs
  auto diffs = manager.preview();
  ASSERT_EQ(diffs.size(), 1U);
  EXPECT_EQ(diffs[0].file_offset, 4U);
  EXPECT_EQ(diffs[0].before_bytes, std::vector<uint8_t>({0x90}));
  EXPECT_EQ(diffs[0].after_bytes, std::vector<uint8_t>({0xcc}));

  // Revert
  invalidated = false;
  auto revert_res = manager.revert_patch(patch_id, buffer);
  ASSERT_TRUE(revert_res.has_value());
  EXPECT_EQ(buffer[4], 0x90);
  EXPECT_TRUE(invalidated);
  EXPECT_TRUE(manager.preview().empty());
}

TEST(PatchTest, ExportPatchedBinaryVerifiesA21) {
  // Acceptance scenario A21: Hex patch + export fixture
  // Original unchanged; patched output hash and bytes verified.
  std::string src = fixture_path("tiny-macho-arm64");
  auto src_bytes = read_file_bytes(src);
  std::string orig_sha256 = Sha256::hex(std::as_bytes(std::span(src_bytes)));

  std::string temp_out = (std::filesystem::temp_directory_path() / "test_patched_macho").string();
  std::error_code ec;
  std::filesystem::remove(temp_out, ec);

  PatchManager manager;
  // Offset 0 in Mach-O is magic 0xfeedfacf (little endian: cf fa ed fe)
  const uint8_t orig_magic[] = {0xcf, 0xfa, 0xed, 0xfe};
  const uint8_t repl_magic[] = {0xde, 0xad, 0xbe, 0xef};

  auto stage_res = manager.stage_patch(0, orig_magic, repl_magic, "Patch Mach-O magic", "A21_QA");
  ASSERT_TRUE(stage_res.has_value());
  uint64_t patch_id = stage_res.value();

  // Mark applied
  auto* entry = const_cast<PatchEntry*>(manager.find_patch(patch_id));
  ASSERT_NE(entry, nullptr);
  entry->applied = true;

  // Refusal to overwrite original without force
  auto overwrite_fail = manager.export_patched_binary(src, src, false);
  EXPECT_FALSE(overwrite_fail.has_value());
  EXPECT_EQ(overwrite_fail.diagnostic().code, "patch.refuse_overwrite_source");

  // Export to new path
  auto exp_res = manager.export_patched_binary(src, temp_out, false);
  ASSERT_TRUE(exp_res.has_value()) << exp_res.diagnostic().message;
  const auto& exp = exp_res.value();

  EXPECT_EQ(exp.path, temp_out);
  EXPECT_FALSE(exp.sha256.empty());
  EXPECT_NE(exp.sha256, orig_sha256);

  // Original file must be completely untouched
  auto after_bytes = read_file_bytes(src);
  std::string after_src_sha256 = Sha256::hex(std::as_bytes(std::span(after_bytes)));
  EXPECT_EQ(after_src_sha256, orig_sha256);

  // Patched file must have replacement bytes at offset 0
  auto patched_bytes = read_file_bytes(temp_out);
  ASSERT_GE(patched_bytes.size(), 4U);
  EXPECT_EQ(patched_bytes[0], 0xde);
  EXPECT_EQ(patched_bytes[1], 0xad);
  EXPECT_EQ(patched_bytes[2], 0xbe);
  EXPECT_EQ(patched_bytes[3], 0xef);

  // Rest of patched file must match original
  auto orig_bytes = read_file_bytes(src);
  ASSERT_EQ(patched_bytes.size(), orig_bytes.size());
  EXPECT_EQ(std::memcmp(patched_bytes.data() + 4, orig_bytes.data() + 4, orig_bytes.size() - 4), 0);

  // Clean up
  std::filesystem::remove(temp_out, ec);
}

TEST(PatchTest, RejectsEmptyOriginal) {
  PatchManager manager;
  const uint8_t repl[] = {0x90};
  auto res = manager.stage_patch(0x10, {}, repl);
  EXPECT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "patch.empty_original");
}

TEST(PatchTest, RejectsSizeMismatch) {
  PatchManager manager;
  const uint8_t orig[] = {0x90};
  const uint8_t repl[] = {0xCC, 0xCC, 0xCC, 0xCC};
  auto res = manager.stage_patch(0x10, orig, repl);
  EXPECT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "patch.size_mismatch");
}

TEST(PatchTest, RejectsOverflowingOffset) {
  PatchManager manager;
  const uint8_t orig[] = {0x90, 0x90};
  const uint8_t repl[] = {0xCC, 0xCC};
  auto res = manager.stage_patch(std::numeric_limits<uint64_t>::max() - 1, orig, repl);
  EXPECT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "patch.offset_overflow");
}

TEST(PatchTest, RejectsOverlappingPatches) {
  PatchManager manager;
  const uint8_t orig1[] = {0x90, 0x90, 0x90, 0x90};
  const uint8_t repl1[] = {0xCC, 0xCC, 0xCC, 0xCC};
  auto res1 = manager.stage_patch(0x10, orig1, repl1);
  ASSERT_TRUE(res1.has_value());

  // Overlap start: 0x12..0x16 overlaps with 0x10..0x14
  const uint8_t orig2[] = {0x90, 0x90, 0x90, 0x90};
  const uint8_t repl2[] = {0x00, 0x00, 0x00, 0x00};
  auto res2 = manager.stage_patch(0x12, orig2, repl2);
  EXPECT_FALSE(res2.has_value());
  EXPECT_EQ(res2.diagnostic().code, "patch.overlap");
}

TEST(PatchTest, SafeOutOfBoundsCheckOnApplyAndRevert) {
  PatchManager manager;
  const uint8_t orig[] = {0x90, 0x90};
  const uint8_t repl[] = {0xCC, 0xCC};
  auto stage_res = manager.stage_patch(10, orig, repl);
  ASSERT_TRUE(stage_res.has_value());

  // Buffer smaller than offset + size on apply
  std::vector<uint8_t> short_buffer = {0x90, 0x90, 0x90};
  auto apply_res = manager.apply_patch(stage_res.value(), short_buffer);
  EXPECT_FALSE(apply_res.has_value());
  EXPECT_EQ(apply_res.diagnostic().code, "patch.out_of_bounds");

  // Apply to a sufficiently large buffer
  std::vector<uint8_t> valid_buffer(20, 0x90);
  auto valid_apply = manager.apply_patch(stage_res.value(), valid_buffer);
  ASSERT_TRUE(valid_apply.has_value());

  // Buffer smaller than offset + size on revert
  auto revert_res = manager.revert_patch(stage_res.value(), short_buffer);
  EXPECT_FALSE(revert_res.has_value());
  EXPECT_EQ(revert_res.diagnostic().code, "patch.out_of_bounds");
}

TEST(PatchTest, ReplacedPatchAfterRevert) {
  PatchManager manager;
  const uint8_t orig[] = {0x90, 0x90};
  const uint8_t repl1[] = {0xAA, 0xAA};
  const uint8_t repl2[] = {0xBB, 0xBB};

  auto p1 = manager.stage_patch(5, orig, repl1);
  ASSERT_TRUE(p1.has_value());

  std::vector<uint8_t> buf(20, 0x90);
  ASSERT_TRUE(manager.apply_patch(p1.value(), buf).has_value());
  EXPECT_EQ(buf[5], 0xAA);

  // Revert patch 1
  ASSERT_TRUE(manager.revert_patch(p1.value(), buf).has_value());
  EXPECT_EQ(buf[5], 0x90);

  // Stage replacement patch 2 at the same offset succeeds without overlap error
  auto p2 = manager.stage_patch(5, orig, repl2);
  ASSERT_TRUE(p2.has_value());

  // Apply patch 2 succeeds
  ASSERT_TRUE(manager.apply_patch(p2.value(), buf).has_value());
  EXPECT_EQ(buf[5], 0xBB);

  // Re-applying reverted patch 1 is rejected as retired
  auto reapply = manager.apply_patch(p1.value(), buf);
  EXPECT_FALSE(reapply.has_value());
  EXPECT_EQ(reapply.diagnostic().code, "patch.retired");
}

TEST(PatchTest, PeSignatureDetectionWithCraftedNearMaxOffsetDoesNotOverflowOrReadOutOfBounds) {
  // Construct a synthetic MZ file of 256 bytes with e_lfanew = 0xfffffff0.
  // In 32-bit arithmetic: 0xfffffff0 + 24 + 128 = 136 <= 256, which previously bypassed
  // the bounds check and caused an out-of-bounds pointer dereference.
  std::vector<uint8_t> crafted(256, 0);
  crafted[0] = 'M';
  crafted[1] = 'Z';
  uint32_t near_max_lfanew = 0xfffffff0;
  std::memcpy(crafted.data() + 0x3c, &near_max_lfanew, 4);

  std::string temp_crafted = "pe_crafted_near_max_lfanew.bin";
  std::ofstream out(temp_crafted, std::ios::binary);
  out.write(reinterpret_cast<const char*>(crafted.data()), crafted.size());
  out.close();

  PatchManager manager;
  const uint8_t orig[] = {0x00};
  const uint8_t repl[] = {0x01};
  auto stage = manager.stage_patch(10, orig, repl);
  ASSERT_TRUE(stage.has_value());

  std::string temp_out = "pe_crafted_patched.bin";
  // Export patched binary calls detect_pe_signature internally; must not crash or ASan-abort!
  auto export_res = manager.export_patched_binary(temp_crafted, temp_out, true);
  ASSERT_TRUE(export_res.has_value());
  EXPECT_FALSE(export_res.value().signature_invalidated);

  std::error_code ec;
  std::filesystem::remove(temp_crafted, ec);
  std::filesystem::remove(temp_out, ec);
}

TEST(PatchTest, DetectsBigEndianMachOCodeSignature) {
  namespace fs = std::filesystem;
  const fs::path src = fs::temp_directory_path() / "donkey_be_macho_src.bin";
  const fs::path dst = fs::temp_directory_path() / "donkey_be_macho_dst.bin";
  std::vector<uint8_t> data(0x80, 0);
  // 64-bit big-endian Mach-O magic: FE ED FA CF.
  data.at(0) = 0xfe;
  data.at(1) = 0xed;
  data.at(2) = 0xfa;
  data.at(3) = 0xcf;
  // ncmds = 1 (big-endian at offset 16).
  data.at(19) = 1;
  // First load command at offset 32: LC_CODE_SIGNATURE (0x1d), cmdsize = 16 (big-endian).
  data.at(35) = 0x1d;
  data.at(39) = 16;
  {
    std::ofstream out(src, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size()));
  }

  PatchManager manager;
  const uint8_t orig[] = {0x00};
  const uint8_t repl[] = {0x01};
  auto st = manager.stage_patch(0x50, orig, repl);
  ASSERT_TRUE(st.has_value());
  auto* entry = const_cast<PatchEntry*>(manager.find_patch(st.value()));
  ASSERT_NE(entry, nullptr);
  entry->applied = true;

  auto exp = manager.export_patched_binary(src.string(), dst.string(), true);
  std::error_code ec;
  fs::remove(src, ec);
  fs::remove(dst, ec);
  ASSERT_TRUE(exp.has_value()) << exp.diagnostic().message;
  EXPECT_TRUE(exp.value().signature_invalidated);
}

TEST(PatchTest, PeSignatureDetectionChecksMagicAndDataDirectoryCount) {
  namespace fs = std::filesystem;
  auto run_pe_case = [](const char* tag, uint16_t opt_magic, uint32_t num_rva_and_sizes,
                        bool& invalidated) {
    const fs::path src = fs::temp_directory_path() / (std::string("donkey_pe_") + tag + "_src.bin");
    const fs::path dst = fs::temp_directory_path() / (std::string("donkey_pe_") + tag + "_dst.bin");
    std::vector<uint8_t> data(0x200, 0);
    data.at(0) = 'M';
    data.at(1) = 'Z';
    // e_lfanew = 0x40.
    data.at(0x3c) = 0x40;
    data.at(0x40) = 'P';
    data.at(0x41) = 'E';
    // SizeOfOptionalHeader = 240 (0x00f0) at pe_offset + 20.
    data.at(0x40 + 20) = 0xf0;
    const size_t opt = 0x40 + 24;
    data.at(opt) = static_cast<uint8_t>(opt_magic & 0xffU);
    data.at(opt + 1) = static_cast<uint8_t>((opt_magic >> 8U) & 0xffU);
    // PE32+ NumberOfRvaAndSizes at opt + 108.
    data.at(opt + 108) = static_cast<uint8_t>(num_rva_and_sizes & 0xffU);
    // Non-zero security directory size at opt + 112 + 4*8 + 4.
    data.at(opt + 112 + 4 * 8 + 4) = 0x20;
    {
      std::ofstream out(src, std::ios::binary | std::ios::trunc);
      out.write(reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size()));
    }
    PatchManager manager;
    const uint8_t orig[] = {0x00};
    const uint8_t repl[] = {0x01};
    auto st = manager.stage_patch(0x1f0, orig, repl);
    ASSERT_TRUE(st.has_value());
    auto* entry = const_cast<PatchEntry*>(manager.find_patch(st.value()));
    ASSERT_NE(entry, nullptr);
    entry->applied = true;
    auto exp = manager.export_patched_binary(src.string(), dst.string(), true);
    std::error_code ec;
    fs::remove(src, ec);
    fs::remove(dst, ec);
    ASSERT_TRUE(exp.has_value()) << exp.diagnostic().message;
    invalidated = exp.value().signature_invalidated;
  };

  bool invalidated = true;
  run_pe_case("rva4", 0x20b, 4, invalidated);
  EXPECT_FALSE(invalidated);

  run_pe_case("rva5", 0x20b, 5, invalidated);
  EXPECT_TRUE(invalidated);

  run_pe_case("badmagic", 0x9999, 5, invalidated);
  EXPECT_FALSE(invalidated);
}

TEST(PatchTest, DetectsPeSignatureBeforeHeaderEdits) {
  namespace fs = std::filesystem;
  const fs::path src = fs::temp_directory_path() / "donkey_pe_hdr_patch_src.bin";
  const fs::path dst = fs::temp_directory_path() / "donkey_pe_hdr_patch_dst.bin";
  std::vector<uint8_t> data(0x200, 0);
  data.at(0) = 'M';
  data.at(1) = 'Z';
  data.at(0x3c) = 0x40;
  data.at(0x40) = 'P';
  data.at(0x41) = 'E';
  data.at(0x40 + 20) = 0xf0;
  const size_t opt = 0x40 + 24;
  data.at(opt) = 0x0b;
  data.at(opt + 1) = 0x02;
  data.at(opt + 108) = 16;
  data.at(opt + 112 + 4 * 8 + 4) = 0x20;
  {
    std::ofstream out(src, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size()));
  }
  PatchManager manager;
  const uint8_t orig[] = {16};
  const uint8_t repl[] = {4};
  auto st = manager.stage_patch(opt + 108, orig, repl);
  ASSERT_TRUE(st.has_value());
  auto* entry = const_cast<PatchEntry*>(manager.find_patch(st.value()));
  ASSERT_NE(entry, nullptr);
  entry->applied = true;

  auto exp = manager.export_patched_binary(src.string(), dst.string(), false);
  std::error_code ec;
  fs::remove(src, ec);
  fs::remove(dst, ec);
  ASSERT_TRUE(exp.has_value()) << exp.diagnostic().message;
  EXPECT_TRUE(exp.value().signature_invalidated);
}

TEST(PatchTest, ExportFromDotTmpSourceToBaseDoesNotClobberSource) {
  namespace fs = std::filesystem;
  const fs::path dst = fs::temp_directory_path() / "donkey_tmp_collision.bin";
  const fs::path src = fs::path(dst.string() + ".tmp");
  std::error_code ec;
  fs::remove(src, ec);
  fs::remove(dst, ec);
  {
    std::ofstream out(src, std::ios::binary | std::ios::trunc);
    const char bytes[] = {0x11, 0x22, 0x33, 0x44};
    out.write(bytes, sizeof(bytes));
  }
  PatchManager manager;
  const uint8_t orig[] = {0x22};
  const uint8_t repl[] = {0x99};
  auto st = manager.stage_patch(1, orig, repl);
  ASSERT_TRUE(st.has_value());
  auto* entry = const_cast<PatchEntry*>(manager.find_patch(st.value()));
  ASSERT_NE(entry, nullptr);
  entry->applied = true;

  auto exp = manager.export_patched_binary(src.string(), dst.string(), false);
  ASSERT_TRUE(exp.has_value()) << exp.diagnostic().message;
  const auto src_after = read_file_bytes(src.string());
  const auto dst_after = read_file_bytes(dst.string());
  fs::remove(src, ec);
  fs::remove(dst, ec);
  ASSERT_EQ(src_after.size(), 4U);
  EXPECT_EQ(src_after.at(1), 0x22);
  ASSERT_EQ(dst_after.size(), 4U);
  EXPECT_EQ(dst_after.at(1), 0x99);
}

TEST(PatchTest, ExportFromDirectoryReturnsReadError) {
  namespace fs = std::filesystem;
  const fs::path dst = fs::temp_directory_path() / "donkey_dir_src_dst.bin";
  PatchManager manager;
  auto exp = manager.export_patched_binary(fs::temp_directory_path().string(), dst.string(), false);
  ASSERT_FALSE(exp.has_value());
  EXPECT_EQ(exp.diagnostic().code, "patch.source_read_failed");
}

namespace {

Instruction decode_roundtrip(const Decoder& decoder, std::string_view text, uint64_t address) {
  AssembleOptions opts;
  opts.architecture = decoder.architecture();
  opts.address = address;
  auto assembled = assemble_instruction(text, opts);
  EXPECT_TRUE(assembled.has_value())
      << text << ": " << assembled.diagnostic().code << " " << assembled.diagnostic().message;
  if (!assembled.has_value()) return {};
  EXPECT_EQ(assembled.value().nop_padding_bytes, 0U) << text;
  EXPECT_EQ(assembled.value().instruction_bytes, assembled.value().bytes.size()) << text;
  const auto bytes = std::as_bytes(std::span<const uint8_t>(assembled.value().bytes));
  auto decoded = decoder.decode_one(bytes, address);
  EXPECT_TRUE(decoded.has_value()) << text << ": " << decoded.diagnostic().message;
  if (!decoded.has_value()) return {};
  EXPECT_EQ(decoded.value().length, assembled.value().bytes.size()) << text;
  return decoded.value();
}

}  // namespace

TEST(PatchAssembler, X86_64RoundTripsThroughCapstone) {
  auto decoder_res = Decoder::create(Architecture::X86_64, Endian::Little);
  ASSERT_TRUE(decoder_res.has_value());
  const Decoder& decoder = decoder_res.value();
  constexpr uint64_t kBase = 0x401000ULL;

  EXPECT_EQ(decode_roundtrip(decoder, "nop", kBase).mnemonic, "nop");
  EXPECT_EQ(decode_roundtrip(decoder, "ret", kBase).mnemonic, "ret");
  EXPECT_EQ(decode_roundtrip(decoder, "ret 0x10", kBase).mnemonic, "ret");
  EXPECT_EQ(decode_roundtrip(decoder, "int3", kBase).mnemonic, "int3");
  EXPECT_EQ(decode_roundtrip(decoder, "ud2", kBase).mnemonic, "ud2");
  EXPECT_EQ(decode_roundtrip(decoder, "leave", kBase).mnemonic, "leave");
  EXPECT_EQ(decode_roundtrip(decoder, "hlt", kBase).mnemonic, "hlt");
  EXPECT_EQ(decode_roundtrip(decoder, "cdq", kBase).mnemonic, "cdq");
  EXPECT_EQ(decode_roundtrip(decoder, "cqo", kBase).mnemonic, "cqo");
  EXPECT_EQ(decode_roundtrip(decoder, "cld", kBase).mnemonic, "cld");
  EXPECT_EQ(decode_roundtrip(decoder, "std", kBase).mnemonic, "std");
  EXPECT_EQ(decode_roundtrip(decoder, "clc", kBase).mnemonic, "clc");
  EXPECT_EQ(decode_roundtrip(decoder, "stc", kBase).mnemonic, "stc");
  EXPECT_EQ(decode_roundtrip(decoder, "syscall", kBase).mnemonic, "syscall");
  EXPECT_EQ(decode_roundtrip(decoder, "endbr64", kBase).mnemonic, "endbr64");

  // Relative branches and calls (short and near).
  auto jmp_short = decode_roundtrip(decoder, "jmp 0x401012", kBase);
  EXPECT_EQ(jmp_short.mnemonic, "jmp");
  EXPECT_EQ(jmp_short.length, 2U);
  EXPECT_EQ(jmp_short.direct_target, 0x401012ULL);

  auto jmp_near = decode_roundtrip(decoder, "jmp 0x405000", kBase);
  EXPECT_EQ(jmp_near.mnemonic, "jmp");
  EXPECT_EQ(jmp_near.length, 5U);
  EXPECT_EQ(jmp_near.direct_target, 0x405000ULL);

  auto call_near = decode_roundtrip(decoder, "call 0x402000", kBase);
  EXPECT_EQ(call_near.mnemonic, "call");
  EXPECT_EQ(call_near.length, 5U);
  EXPECT_EQ(call_near.direct_target, 0x402000ULL);

  for (const char* jcc : {"je", "jne", "jl", "jg", "jae", "jb"}) {
    auto s = decode_roundtrip(decoder, std::string(jcc) + " 0x401020", kBase);
    EXPECT_EQ(s.mnemonic, jcc);
    EXPECT_EQ(s.length, 2U);
    EXPECT_EQ(s.direct_target, 0x401020ULL);

    auto n = decode_roundtrip(decoder, std::string(jcc) + " 0x404000", kBase);
    EXPECT_EQ(n.mnemonic, jcc);
    EXPECT_EQ(n.length, 6U);
    EXPECT_EQ(n.direct_target, 0x404000ULL);
  }

  // Indirect control flow.
  EXPECT_EQ(decode_roundtrip(decoder, "jmp r11", kBase).mnemonic, "jmp");
  EXPECT_EQ(decode_roundtrip(decoder, "call rax", kBase).mnemonic, "call");

  // Stack ops.
  EXPECT_EQ(decode_roundtrip(decoder, "push rbp", kBase).mnemonic, "push");
  EXPECT_EQ(decode_roundtrip(decoder, "pop r15", kBase).mnemonic, "pop");
  EXPECT_EQ(decode_roundtrip(decoder, "push 0x10", kBase).mnemonic, "push");
  EXPECT_EQ(decode_roundtrip(decoder, "push 0x123456", kBase).mnemonic, "push");

  // Unary & binary ALU (32-bit and 64-bit, including extended registers).
  struct OpCheck {
    const char* text;
    const char* mnemonic;
    const char* op0;
    const char* op1 = nullptr;
    bool op1_imm = false;
    std::int64_t imm = 0;
  };
  const OpCheck x64_checks[] = {
      {"inc eax", "inc", "eax"},
      {"dec r12", "dec", "r12"},
      {"not r8d", "not", "r8d"},
      {"neg r15", "neg", "r15"},
      {"mov rax, rbx", "mov", "rax", "rbx"},
      {"mov r12d, r13d", "mov", "r12d", "r13d"},
      {"xor eax, eax", "xor", "eax", "eax"},
      {"add r8, r9", "add", "r8", "r9"},
      {"sub r10d, ecx", "sub", "r10d", "ecx"},
      {"and rsi, rdi", "and", "rsi", "rdi"},
      {"or rdx, r14", "or", "rdx", "r14"},
      {"cmp r11, r12", "cmp", "r11", "r12"},
      {"test rdi, rdi", "test", "rdi", "rdi"},
      {"add rsp, 0x28", "add", "rsp", nullptr, true, 0x28},
      {"sub r15, 0x1000", "sub", "r15", nullptr, true, 0x1000},
      {"and eax, 0xff", "and", "eax", nullptr, true, 0xff},
      {"or r9d, 0x100", "or", "r9d", nullptr, true, 0x100},
      {"xor rcx, 0x55", "xor", "rcx", nullptr, true, 0x55},
      {"cmp rdx, 0x1234", "cmp", "rdx", nullptr, true, 0x1234},
      {"mov eax, 0xdeadbeef", "mov", "eax", nullptr, true, 0xdeadbeefLL},
      {"mov rax, 0x1234", "mov", "rax", nullptr, true, 0x1234},
      {"mov r12, 0x1122334455667788", "movabs", "r12", nullptr, true, 0x1122334455667788LL},
  };
  for (const OpCheck& check : x64_checks) {
    auto ins = decode_roundtrip(decoder, check.text, kBase);
    EXPECT_EQ(ins.mnemonic, check.mnemonic) << check.text;
    ASSERT_GE(ins.structured_operands.size(), check.op1 || check.op1_imm ? 2U : 1U) << check.text;
    EXPECT_EQ(ins.structured_operands[0].kind, OperandKind::Register) << check.text;
    EXPECT_EQ(ins.structured_operands[0].reg, check.op0) << check.text;
    if (check.op1 != nullptr) {
      EXPECT_EQ(ins.structured_operands[1].kind, OperandKind::Register) << check.text;
      EXPECT_EQ(ins.structured_operands[1].reg, check.op1) << check.text;
    } else if (check.op1_imm) {
      EXPECT_EQ(ins.structured_operands[1].kind, OperandKind::Immediate) << check.text;
      EXPECT_EQ(ins.structured_operands[1].immediate, check.imm) << check.text;
    }
  }
  EXPECT_EQ(decode_roundtrip(decoder, "mov rax, -1", kBase).mnemonic, "mov");

  // Memory forms including rsp/r12 SIB, rbp/r13 disp0, and rip-relative LEA.
  auto load_rsp = decode_roundtrip(decoder, "mov rax, [rsp]", kBase);
  EXPECT_EQ(load_rsp.mnemonic, "mov");
  ASSERT_EQ(load_rsp.structured_operands.size(), 2U);
  EXPECT_EQ(load_rsp.structured_operands[0].kind, OperandKind::Register);
  EXPECT_EQ(load_rsp.structured_operands[0].reg, "rax");
  EXPECT_EQ(load_rsp.structured_operands[1].kind, OperandKind::Memory);
  EXPECT_EQ(load_rsp.structured_operands[1].memory.base, "rsp");
  EXPECT_EQ(load_rsp.structured_operands[1].memory.displacement, 0);
  EXPECT_EQ(load_rsp.structured_operands[1].memory.size, 8U);

  auto store_rbp = decode_roundtrip(decoder, "mov [rbp], r12", kBase);
  EXPECT_EQ(store_rbp.mnemonic, "mov");
  ASSERT_EQ(store_rbp.structured_operands.size(), 2U);
  EXPECT_EQ(store_rbp.structured_operands[0].kind, OperandKind::Memory);
  EXPECT_EQ(store_rbp.structured_operands[0].memory.base, "rbp");
  EXPECT_EQ(store_rbp.structured_operands[0].memory.displacement, 0);
  EXPECT_EQ(store_rbp.structured_operands[0].memory.size, 8U);
  EXPECT_EQ(store_rbp.structured_operands[1].kind, OperandKind::Register);
  EXPECT_EQ(store_rbp.structured_operands[1].reg, "r12");

  auto load_r12 = decode_roundtrip(decoder, "mov r13, qword ptr [r12 + 0x20]", kBase);
  EXPECT_EQ(load_r12.mnemonic, "mov");
  ASSERT_EQ(load_r12.structured_operands.size(), 2U);
  EXPECT_EQ(load_r12.structured_operands[0].kind, OperandKind::Register);
  EXPECT_EQ(load_r12.structured_operands[0].reg, "r13");
  EXPECT_EQ(load_r12.structured_operands[1].kind, OperandKind::Memory);
  EXPECT_EQ(load_r12.structured_operands[1].memory.base, "r12");
  EXPECT_EQ(load_r12.structured_operands[1].memory.displacement, 0x20);
  EXPECT_EQ(load_r12.structured_operands[1].memory.size, 8U);

  auto store_r13 = decode_roundtrip(decoder, "mov dword ptr [r13 - 8], r14d", kBase);
  EXPECT_EQ(store_r13.mnemonic, "mov");
  ASSERT_EQ(store_r13.structured_operands.size(), 2U);
  EXPECT_EQ(store_r13.structured_operands[0].kind, OperandKind::Memory);
  EXPECT_EQ(store_r13.structured_operands[0].memory.base, "r13");
  EXPECT_EQ(store_r13.structured_operands[0].memory.displacement, -8);
  EXPECT_EQ(store_r13.structured_operands[0].memory.size, 4U);
  EXPECT_EQ(store_r13.structured_operands[1].kind, OperandKind::Register);
  EXPECT_EQ(store_r13.structured_operands[1].reg, "r14d");
  auto lea = decode_roundtrip(decoder, "lea rdi, [rip + 0x1234]", kBase);
  EXPECT_EQ(lea.mnemonic, "lea");
  ASSERT_EQ(lea.data_references.size(), 1U);
  EXPECT_EQ(lea.data_references[0], kBase + lea.length + 0x1234ULL);
}

TEST(PatchAssembler, X86_32RoundTripsThroughCapstone) {
  auto decoder_res = Decoder::create(Architecture::X86, Endian::Little);
  ASSERT_TRUE(decoder_res.has_value());
  const Decoder& decoder = decoder_res.value();
  constexpr uint64_t kBase = 0x08048000ULL;

  EXPECT_EQ(decode_roundtrip(decoder, "nop", kBase).mnemonic, "nop");
  EXPECT_EQ(decode_roundtrip(decoder, "ret", kBase).mnemonic, "ret");
  EXPECT_EQ(decode_roundtrip(decoder, "endbr32", kBase).mnemonic, "endbr32");
  EXPECT_EQ(decode_roundtrip(decoder, "push ebp", kBase).mnemonic, "push");
  EXPECT_EQ(decode_roundtrip(decoder, "pop ebx", kBase).mnemonic, "pop");
  EXPECT_EQ(decode_roundtrip(decoder, "mov eax, 0x12345678", kBase).mnemonic, "mov");
  EXPECT_EQ(decode_roundtrip(decoder, "xor eax, eax", kBase).mnemonic, "xor");
  EXPECT_EQ(decode_roundtrip(decoder, "add esp, 0x10", kBase).mnemonic, "add");
  EXPECT_EQ(decode_roundtrip(decoder, "mov ecx, dword ptr [ebp - 4]", kBase).mnemonic, "mov");
  EXPECT_EQ(decode_roundtrip(decoder, "mov [esp + 8], edx", kBase).mnemonic, "mov");
  EXPECT_EQ(decode_roundtrip(decoder, "jmp 0x08048020", kBase).direct_target, 0x08048020ULL);
  EXPECT_EQ(decode_roundtrip(decoder, "jmp 0x08049000", kBase).direct_target, 0x08049000ULL);
  EXPECT_EQ(decode_roundtrip(decoder, "call 0x08048500", kBase).direct_target, 0x08048500ULL);
  EXPECT_EQ(decode_roundtrip(decoder, "jne 0x08048010", kBase).direct_target, 0x08048010ULL);
  EXPECT_EQ(decode_roundtrip(decoder, "jne 0x0804a000", kBase).direct_target, 0x0804a000ULL);

  AssembleOptions opts{.architecture = Architecture::X86, .address = kBase};
  for (const char* rejected : {"mov rax, rbx", "mov r8d, eax", "lea eax, [rip + 4]", "cqo",
                               "syscall", "endbr64", "mov rax, qword ptr [esp]"}) {
    auto res = assemble_instruction(rejected, opts);
    EXPECT_FALSE(res.has_value()) << rejected;
  }
}

TEST(PatchAssembler, AArch64RoundTripsThroughCapstone) {
  auto decoder_res = Decoder::create(Architecture::AArch64, Endian::Little);
  ASSERT_TRUE(decoder_res.has_value());
  const Decoder& decoder = decoder_res.value();
  constexpr uint64_t kBase = 0x400000ULL;

  EXPECT_EQ(decode_roundtrip(decoder, "nop", kBase).mnemonic, "nop");
  EXPECT_EQ(decode_roundtrip(decoder, "bti", kBase).mnemonic, "bti");
  EXPECT_EQ(decode_roundtrip(decoder, "ret", kBase).mnemonic, "ret");
  EXPECT_EQ(decode_roundtrip(decoder, "ret x1", kBase).mnemonic, "ret");
  EXPECT_EQ(decode_roundtrip(decoder, "br x8", kBase).mnemonic, "br");
  EXPECT_EQ(decode_roundtrip(decoder, "blr x30", kBase).mnemonic, "blr");
  EXPECT_EQ(decode_roundtrip(decoder, "brk #0x12", kBase).mnemonic, "brk");
  EXPECT_EQ(decode_roundtrip(decoder, "svc #0", kBase).mnemonic, "svc");
  EXPECT_EQ(decode_roundtrip(decoder, "udf #0x42", kBase).mnemonic, "udf");

  EXPECT_EQ(decode_roundtrip(decoder, "b 0x400100", kBase).direct_target, 0x400100ULL);
  EXPECT_EQ(decode_roundtrip(decoder, "bl 0x3ff000", kBase).direct_target, 0x3ff000ULL);
  for (const char* cond : {"eq", "ne", "lt", "ge", "hi", "ls"}) {
    auto ins = decode_roundtrip(decoder, std::string("b.") + cond + " 0x400040", kBase);
    EXPECT_EQ(ins.mnemonic, std::string("b.") + cond);
    EXPECT_EQ(ins.direct_target, 0x400040ULL);
  }
  EXPECT_EQ(decode_roundtrip(decoder, "cbz x0, 0x400080", kBase).direct_target, 0x400080ULL);
  EXPECT_EQ(decode_roundtrip(decoder, "cbnz w1, 0x3fffc0", kBase).direct_target, 0x3fffc0ULL);
  auto adr = decode_roundtrip(decoder, "adr x2, 0x400123", kBase);
  EXPECT_EQ(adr.mnemonic, "adr");
  ASSERT_EQ(adr.structured_operands.size(), 2U);
  EXPECT_EQ(adr.structured_operands[0].reg, "x2");
  EXPECT_EQ(adr.structured_operands[1].kind, OperandKind::Immediate);
  EXPECT_EQ(adr.structured_operands[1].immediate, 0x400123LL);
  auto adr_neg = decode_roundtrip(decoder, "adr x3, 0x3ffffc", kBase);
  EXPECT_EQ(adr_neg.mnemonic, "adr");
  ASSERT_EQ(adr_neg.structured_operands.size(), 2U);
  EXPECT_EQ(adr_neg.structured_operands[1].immediate, 0x3ffffcLL);

  struct A64Check {
    const char* text;
    const char* mnemonic;
    const char* op0;
    const char* op1 = nullptr;
    const char* op2 = nullptr;
    bool has_imm = false;
    std::int64_t imm = 0;
    bool has_mem = false;
    const char* mem_base = nullptr;
    std::int64_t mem_disp = 0;
  };
  const A64Check a64_checks[] = {
      {"mov x0, x1", "mov", "x0", "x1"},
      {"mov sp, x29", "mov", "sp", "fp"},
      {"mov x29, sp", "mov", "fp", "sp"},
      {"mov x0, #0x1234", "mov", "x0", nullptr, nullptr, true, 0x1234},
      {"mov w1, #-1", "mov", "w1", nullptr, nullptr, true, -1},
      {"movz x3, #0xabcd, lsl #16", "mov", "x3", nullptr, nullptr, true, 0xabcd0000LL},
      {"movk x3, #0x1234, lsl #32", "movk", "x3", nullptr, nullptr, true, 0x1234},
      {"movn x4, #0x55, lsl #48", "mov", "x4", nullptr, nullptr, true,
       ~static_cast<std::int64_t>(0x55ULL << 48)},
      {"movz w5, #0x22, lsl #16", "mov", "w5", nullptr, nullptr, true, 0x220000LL},
      {"add x0, x1, x2", "add", "x0", "x1", "x2"},
      {"adds w0, w1, w2", "adds", "w0", "w1", "w2"},
      {"sub x3, x4, x5", "sub", "x3", "x4", "x5"},
      {"subs w3, w4, w5", "subs", "w3", "w4", "w5"},
      {"sub sp, sp, #0x20", "sub", "sp", "sp", nullptr, true, 0x20},
      {"add x0, x1, #1, lsl #12", "add", "x0", "x1", nullptr, true, 1},
      {"cmp x0, x1", "cmp", "x0", "x1"},
      {"cmp sp, #0x10", "cmp", "sp", nullptr, nullptr, true, 0x10},
      {"cmn w0, #4", "cmn", "w0", nullptr, nullptr, true, 4},
      {"cmn w0, w1", "cmn", "w0", "w1"},
      {"and x0, x1, x2", "and", "x0", "x1", "x2"},
      {"orr w3, w4, w5", "orr", "w3", "w4", "w5"},
      {"eor x6, x7, x8", "eor", "x6", "x7", "x8"},
      {"ldr x0, [sp]", "ldr", "x0", nullptr, nullptr, false, 0, true, "sp", 0},
      {"str x1, [sp, #0x10]", "str", "x1", nullptr, nullptr, false, 0, true, "sp", 0x10},
      {"ldr w2, [x0, #0x20]", "ldr", "w2", nullptr, nullptr, false, 0, true, "x0", 0x20},
      {"str w3, [x4]", "str", "w3", nullptr, nullptr, false, 0, true, "x4", 0},
  };
  for (const A64Check& check : a64_checks) {
    auto ins = decode_roundtrip(decoder, check.text, kBase);
    EXPECT_EQ(ins.length, 4U) << check.text;
    EXPECT_EQ(ins.mnemonic, check.mnemonic) << check.text;
    ASSERT_GE(ins.structured_operands.size(), 2U) << check.text;
    EXPECT_EQ(ins.structured_operands[0].kind, OperandKind::Register) << check.text;
    EXPECT_EQ(ins.structured_operands[0].reg, check.op0) << check.text;
    std::size_t next = 1;
    if (check.op1 != nullptr) {
      EXPECT_EQ(ins.structured_operands[next].kind, OperandKind::Register) << check.text;
      EXPECT_EQ(ins.structured_operands[next].reg, check.op1) << check.text;
      ++next;
    }
    if (check.op2 != nullptr) {
      ASSERT_GT(ins.structured_operands.size(), next) << check.text;
      EXPECT_EQ(ins.structured_operands[next].kind, OperandKind::Register) << check.text;
      EXPECT_EQ(ins.structured_operands[next].reg, check.op2) << check.text;
    } else if (check.has_imm) {
      ASSERT_GT(ins.structured_operands.size(), next) << check.text;
      EXPECT_EQ(ins.structured_operands[next].kind, OperandKind::Immediate) << check.text;
      EXPECT_EQ(ins.structured_operands[next].immediate, check.imm) << check.text;
    } else if (check.has_mem) {
      ASSERT_GT(ins.structured_operands.size(), next) << check.text;
      EXPECT_EQ(ins.structured_operands[next].kind, OperandKind::Memory) << check.text;
      EXPECT_EQ(ins.structured_operands[next].memory.base, check.mem_base) << check.text;
      EXPECT_EQ(ins.structured_operands[next].memory.displacement, check.mem_disp) << check.text;
    }
  }
}

TEST(PatchAssembler, MultiInstructionNopPaddingAndStageAssemblyPatch) {
  // x86-64 multi-instruction sequence with PC advancement and NOP padding.
  {
    auto decoder_res = Decoder::create(Architecture::X86_64, Endian::Little);
    ASSERT_TRUE(decoder_res.has_value());
    AssembleOptions opts{
        .architecture = Architecture::X86_64,
        .address = 0x1000,
        .pad_with_nops = true,
        .target_size = 16,
    };
    auto res = assemble_instructions("mov eax, 1; call 0x2000\nret // done", opts);
    ASSERT_TRUE(res.has_value()) << res.diagnostic().code << " " << res.diagnostic().message;
    EXPECT_EQ(res.value().instruction_bytes, 11U);
    EXPECT_EQ(res.value().nop_padding_bytes, 5U);
    EXPECT_EQ(res.value().bytes.size(), 16U);

    auto stream =
        decoder_res.value().decode(std::as_bytes(std::span(res.value().bytes)), 0x1000, 32);
    ASSERT_TRUE(stream.has_value());
    EXPECT_EQ(stream.value().invalid_bytes, 0U);
    ASSERT_EQ(stream.value().instructions.size(), 8U);  // 3 instructions + 5 nops
    EXPECT_EQ(stream.value().instructions[1].mnemonic, "call");
    EXPECT_EQ(stream.value().instructions[1].direct_target, 0x2000ULL);
    EXPECT_EQ(stream.value().instructions[2].mnemonic, "ret");
    EXPECT_EQ(stream.value().instructions[3].mnemonic, "nop");
  }

  // AArch64 NOP padding and PatchManager::stage_assembly_patch apply/revert round-trip.
  {
    auto decoder_res = Decoder::create(Architecture::AArch64, Endian::Little);
    ASSERT_TRUE(decoder_res.has_value());
    std::vector<uint8_t> image = {
        0x1F, 0x20, 0x03, 0xD5,  // nop
        0x1F, 0x20, 0x03, 0xD5,  // nop
        0x1F, 0x20, 0x03, 0xD5,  // nop
    };
    const std::vector<uint8_t> original_copy = image;
    PatchManager manager;
    AssembleOptions opts{
        .architecture = Architecture::AArch64,
        .address = 0x400000,
        .pad_with_nops = true,
        .target_size = 0,  // defaults to original.size() (12 bytes)
    };
    auto staged = manager.stage_assembly_patch(0, image, "mov x0, #7\nret", opts, "stub return");
    ASSERT_TRUE(staged.has_value()) << staged.diagnostic().message;
    ASSERT_TRUE(manager.apply_patch(staged.value(), image).has_value());

    auto stream = decoder_res.value().decode(std::as_bytes(std::span(image)), 0x400000, 16);
    ASSERT_TRUE(stream.has_value());
    EXPECT_EQ(stream.value().invalid_bytes, 0U);
    ASSERT_EQ(stream.value().instructions.size(), 3U);
    EXPECT_EQ(stream.value().instructions[0].mnemonic, "mov");
    EXPECT_EQ(stream.value().instructions[1].mnemonic, "ret");
    EXPECT_EQ(stream.value().instructions[2].mnemonic, "nop");

    ASSERT_TRUE(manager.revert_patch(staged.value(), image).has_value());
    EXPECT_EQ(image, original_copy);
  }
}

TEST(PatchAssembler, RejectsInvalidUnsupportedAndOutOfRangeInputs) {
  AssembleOptions x64{.architecture = Architecture::X86_64, .address = 0x1000};
  AssembleOptions a64{.architecture = Architecture::AArch64, .address = 0x400000};

  EXPECT_EQ(assemble_instruction("   // only comment", x64).diagnostic().code,
            "patch.assemble_empty");
  EXPECT_EQ(assemble_instructions(std::string(4097, ' '), x64).diagnostic().code,
            "patch.assemble_limit");
  std::string too_many;
  for (int i = 0; i < 129; ++i) too_many += "nop;";
  EXPECT_EQ(assemble_instructions(too_many, x64).diagnostic().code, "patch.assemble_limit");

  for (Architecture arch :
       {Architecture::Unknown, Architecture::Arm, Architecture::Mips32, Architecture::Mips64,
        Architecture::RiscV64, Architecture::Ppc32, Architecture::Ppc64}) {
    AssembleOptions opts{.architecture = arch, .address = 0x1000};
    EXPECT_EQ(assemble_instruction("nop", opts).diagnostic().code,
              "patch.assemble_arch_unsupported");
  }
  EXPECT_EQ(assemble_instruction("cpuid", x64).diagnostic().code, "patch.assemble_unsupported");
  EXPECT_EQ(assemble_instruction("add rax, eax", x64).diagnostic().code, "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("mov rax, dword ptr [rsp]", x64).diagnostic().code,
            "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("mov rax, [rsp + -8]", x64).diagnostic().code,
            "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("jmp 0x200000000", x64).diagnostic().code, "patch.assemble_range");
  EXPECT_EQ(assemble_instruction("add rax, 0x100000000", x64).diagnostic().code,
            "patch.assemble_range");
  AssembleOptions huge_pad{.architecture = Architecture::X86_64,
                           .address = 0x1000,
                           .pad_with_nops = true,
                           .target_size = 4097};
  EXPECT_EQ(assemble_instruction("nop", huge_pad).diagnostic().code, "patch.assemble_limit");

  // AArch64 alignment and sp/zr misuse checks.
  AssembleOptions unaligned_a64{.architecture = Architecture::AArch64, .address = 0x400002};
  EXPECT_EQ(assemble_instruction("nop", unaligned_a64).diagnostic().code, "patch.assemble_invalid");
  AssembleOptions bad_pad{.architecture = Architecture::AArch64,
                          .address = 0x400000,
                          .pad_with_nops = true,
                          .target_size = 6};
  EXPECT_EQ(assemble_instruction("nop", bad_pad).diagnostic().code, "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("b.nv 0x400040", a64).diagnostic().code,
            "patch.assemble_unsupported");
  EXPECT_EQ(assemble_instruction("ldr x0, [sp, #4]", a64).diagnostic().code,
            "patch.assemble_range");
  EXPECT_EQ(assemble_instruction("orr sp, x0, x1", a64).diagnostic().code,
            "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("add x0, xzr, #1", a64).diagnostic().code,
            "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("cmp sp, x0", a64).diagnostic().code, "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("b 0x400002", a64).diagnostic().code, "patch.assemble_invalid");
  EXPECT_EQ(assemble_instruction("mov x0, #0x123456", a64).diagnostic().code,
            "patch.assemble_range");

  // stage_assembly_patch refuses when assembled bytes exceed original.size().
  PatchManager manager;
  const uint8_t one_byte[] = {0x90};
  AssembleOptions pad_x64{
      .architecture = Architecture::X86_64, .address = 0x1000, .pad_with_nops = true};
  auto too_big = manager.stage_assembly_patch(0, one_byte, "mov rax, 0x12345678", pad_x64);
  EXPECT_FALSE(too_big.has_value());
  EXPECT_EQ(too_big.diagnostic().code, "patch.assemble_range");
}

}  // namespace
}  // namespace donkey
