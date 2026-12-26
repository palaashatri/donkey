#include "donkey/patch/patch.h"

#include <gtest/gtest.h>

#include <cstring>
#include <filesystem>
#include <fstream>

#include "donkey/core/sha256.h"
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

}  // namespace
}  // namespace donkey
