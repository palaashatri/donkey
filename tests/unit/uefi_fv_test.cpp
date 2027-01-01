#include "donkey/binary/uefi_fv.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace donkey {
namespace {

void put_u16_le(std::vector<std::byte>& buf, std::size_t off, std::uint16_t v) {
  buf[off] = static_cast<std::byte>(v & 0xFFU);
  buf[off + 1] = static_cast<std::byte>((v >> 8U) & 0xFFU);
}

void put_u32_le(std::vector<std::byte>& buf, std::size_t off, std::uint32_t v) {
  for (std::size_t i = 0; i < 4; ++i) {
    buf[off + i] = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
  }
}

void put_u64_le(std::vector<std::byte>& buf, std::size_t off, std::uint64_t v) {
  for (std::size_t i = 0; i < 8; ++i) {
    buf[off + i] = static_cast<std::byte>((v >> (8U * i)) & 0xFFU);
  }
}

void put_u24_le(std::vector<std::byte>& buf, std::size_t off, std::uint32_t v) {
  buf[off] = static_cast<std::byte>(v & 0xFFU);
  buf[off + 1] = static_cast<std::byte>((v >> 8U) & 0xFFU);
  buf[off + 2] = static_cast<std::byte>((v >> 16U) & 0xFFU);
}

void put_guid(std::vector<std::byte>& buf, std::size_t off, std::uint32_t d1, std::uint16_t d2,
              std::uint16_t d3, const std::uint8_t d4[8]) {
  put_u32_le(buf, off, d1);
  put_u16_le(buf, off + 4, d2);
  put_u16_le(buf, off + 6, d3);
  for (std::size_t i = 0; i < 8; ++i) {
    buf[off + 8 + i] = static_cast<std::byte>(d4[i]);
  }
}

void fix_fv_checksum(std::vector<std::byte>& buf, std::size_t header_len) {
  put_u16_le(buf, 0x32, 0);
  std::uint16_t sum = 0;
  for (std::size_t i = 0; i < header_len; i += 2) {
    const auto lo = static_cast<std::uint16_t>(buf[i]);
    const auto hi = static_cast<std::uint16_t>(buf[i + 1]);
    sum = static_cast<std::uint16_t>(sum + (lo | static_cast<std::uint16_t>(hi << 8U)));
  }
  put_u16_le(buf, 0x32, static_cast<std::uint16_t>(0U - sum));
}

std::vector<std::byte> build_synthetic_fv() {
  constexpr std::size_t kHeaderLen = 0x48;  // 72 bytes: 1 BlockMap entry + {0,0} terminator
  constexpr std::size_t kFvLen = 0x100;
  std::vector<std::byte> fv(kFvLen, std::byte{0xFF});

  // ZeroVector (0x00..0x0F)
  for (std::size_t i = 0; i < 16; ++i) {
    fv[i] = std::byte{0};
  }
  // EFI_FIRMWARE_FILE_SYSTEM2_GUID: 8c8ce578-8a3d-4f1c-9935-896185c32dd3
  const std::uint8_t fs2_d4[8] = {0x99, 0x35, 0x89, 0x61, 0x85, 0xc3, 0x2d, 0xd3};
  put_guid(fv, 0x10, 0x8c8ce578U, 0x8a3dU, 0x4f1cU, fs2_d4);
  put_u64_le(fv, 0x20, kFvLen);
  put_u32_le(fv, 0x28, 0x4856465FU);  // '_FVH'
  put_u32_le(fv, 0x2C, 0x00000001U);
  put_u16_le(fv, 0x30, static_cast<std::uint16_t>(kHeaderLen));
  put_u16_le(fv, 0x34, 0);  // no ext header
  fv[0x36] = std::byte{0};
  fv[0x37] = std::byte{2};  // revision 2
  // BlockMap: 1 block of 0x100 bytes + {0, 0} terminator.
  put_u32_le(fv, 0x38, 1);
  put_u32_le(fv, 0x3C, static_cast<std::uint32_t>(kFvLen));
  put_u32_le(fv, 0x40, 0);
  put_u32_le(fv, 0x44, 0);
  fix_fv_checksum(fv, kHeaderLen);

  // File 1 at 0x48: PEIM (type 0x06), total size 29 (24 hdr + 5 payload) -> aligned next = 0x68.
  const std::uint8_t f1_d4[8] = {0xaa, 0xbb, 0xcc, 0xdd, 0x11, 0x22, 0x33, 0x44};
  put_guid(fv, 0x48, 0x12345678U, 0x9abcU, 0xdef0U, f1_d4);
  fv[0x48 + 0x10] = std::byte{0};
  fv[0x48 + 0x11] = std::byte{0};
  fv[0x48 + 0x12] = std::byte{0x06};  // PEIM
  fv[0x48 + 0x13] = std::byte{0x00};
  put_u24_le(fv, 0x48 + 0x14, 29);
  fv[0x48 + 0x17] = std::byte{0xF8};

  // File 2 at 0x68: DXE driver (type 0x07), total size 32 (24 hdr + 8 payload).
  const std::uint8_t f2_d4[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
  put_guid(fv, 0x68, 0xdeadbeefU, 0x1111U, 0x2222U, f2_d4);
  fv[0x68 + 0x10] = std::byte{0};
  fv[0x68 + 0x11] = std::byte{0};
  fv[0x68 + 0x12] = std::byte{0x07};  // DXE_DRIVER
  fv[0x68 + 0x13] = std::byte{0x00};
  put_u24_le(fv, 0x68 + 0x14, 32);
  fv[0x68 + 0x17] = std::byte{0xF8};

  // Remaining bytes at 0x88..0xFF stay 0xFF (erased flash sentinel).
  return fv;
}

TEST(UefiFv, ParsesValidVolumeAndFfsFiles) {
  const auto fv_bytes = build_synthetic_fv();
  auto res = parse_uefi_fv(fv_bytes);
  ASSERT_TRUE(res.has_value());
  const auto& fv = res.value();
  EXPECT_EQ(fv.offset, 0u);
  EXPECT_EQ(fv.fv_length, 0x100u);
  EXPECT_EQ(fv.filesystem_guid, "8c8ce578-8a3d-4f1c-9935-896185c32dd3");
  EXPECT_EQ(fv.header_length, 0x48u);
  EXPECT_EQ(fv.revision, 2u);
  ASSERT_EQ(fv.block_map.size(), 1u);
  EXPECT_EQ(fv.block_map[0].num_blocks, 1u);
  EXPECT_EQ(fv.block_map[0].length, 0x100u);
  ASSERT_EQ(fv.files.size(), 2u);

  EXPECT_EQ(fv.files[0].offset, 0x48u);
  EXPECT_EQ(fv.files[0].data_offset, 0x60u);
  EXPECT_EQ(fv.files[0].data_size, 5u);
  EXPECT_EQ(fv.files[0].type, 0x06u);
  EXPECT_EQ(fv.files[0].guid, "12345678-9abc-def0-aabb-ccdd11223344");

  EXPECT_EQ(fv.files[1].offset, 0x68u);
  EXPECT_EQ(fv.files[1].data_offset, 0x80u);
  EXPECT_EQ(fv.files[1].data_size, 8u);
  EXPECT_EQ(fv.files[1].type, 0x07u);
  EXPECT_EQ(fv.files[1].guid, "deadbeef-1111-2222-0102-030405060708");
}

TEST(UefiFv, RejectsMalformedAndLimitExceededInputs) {
  std::vector<std::byte> tiny(16, std::byte{0});
  auto r_trunc = parse_uefi_fv(tiny);
  ASSERT_FALSE(r_trunc.has_value());
  EXPECT_EQ(r_trunc.diagnostic().code, "uefi_fv.truncated");

  auto bad_sig = build_synthetic_fv();
  bad_sig[0x28] = std::byte{'X'};
  auto r_sig = parse_uefi_fv(bad_sig);
  ASSERT_FALSE(r_sig.has_value());
  EXPECT_EQ(r_sig.diagnostic().code, "uefi_fv.bad_signature");

  auto bad_cksum = build_synthetic_fv();
  bad_cksum[0x32] = static_cast<std::byte>(static_cast<std::uint8_t>(bad_cksum[0x32]) ^ 1U);
  auto r_ck = parse_uefi_fv(bad_cksum);
  ASSERT_FALSE(r_ck.has_value());
  EXPECT_EQ(r_ck.diagnostic().code, "uefi_fv.bad_checksum");

  auto overflow_len = build_synthetic_fv();
  put_u64_le(overflow_len, 0x20, 0x10000ULL);
  fix_fv_checksum(overflow_len, 0x48);
  auto r_ov = parse_uefi_fv(overflow_len);
  ASSERT_FALSE(r_ov.has_value());
  EXPECT_EQ(r_ov.diagnostic().code, "uefi_fv.truncated");

  auto bad_file = build_synthetic_fv();
  put_u24_le(bad_file, 0x48 + 0x14, 0x500);
  auto r_bf = parse_uefi_fv(bad_file);
  ASSERT_FALSE(r_bf.has_value());
  EXPECT_EQ(r_bf.diagnostic().code, "uefi_fv.file_out_of_bounds");

  const auto valid = build_synthetic_fv();
  UefiFvLimits tiny_lim;
  tiny_lim.max_files = 1;
  auto r_lim = parse_uefi_fv(valid, tiny_lim);
  ASSERT_FALSE(r_lim.has_value());
  EXPECT_EQ(r_lim.diagnostic().code, "uefi_fv.limit_exceeded");
}

TEST(UefiFv, ScansEmbeddedVolumeAtNonZeroOffset) {
  const auto fv_bytes = build_synthetic_fv();
  std::vector<std::byte> flash(0x40 + fv_bytes.size() + 0x20, std::byte{0xFF});
  std::copy(fv_bytes.begin(), fv_bytes.end(), flash.begin() + 0x40);
  auto scanned = scan_uefi_fvs(flash);
  ASSERT_TRUE(scanned.has_value());
  ASSERT_EQ(scanned.value().size(), 1u);
  EXPECT_EQ(scanned.value()[0].offset, 0x40u);
  EXPECT_EQ(scanned.value()[0].files.size(), 2u);
}

TEST(UefiFv, ScansEveryVolumeWithinTheChecksumBudget) {
  const auto fv_bytes = build_synthetic_fv();
  std::vector<std::byte> flash = fv_bytes;
  flash.resize((flash.size() + 7U) & ~std::size_t{7U}, std::byte{0xFF});
  const std::size_t second = flash.size();
  flash.insert(flash.end(), fv_bytes.begin(), fv_bytes.end());
  auto scanned = scan_uefi_fvs(flash);
  ASSERT_TRUE(scanned.has_value());
  ASSERT_EQ(scanned.value().size(), 2u);
  EXPECT_EQ(scanned.value()[0].offset, 0u);
  EXPECT_EQ(scanned.value()[1].offset, second);

  UefiFvLimits tight;
  tight.max_checksum_bytes = scanned.value()[0].header_length;
  auto bounded = scan_uefi_fvs(flash, tight);
  ASSERT_FALSE(bounded.has_value());
  EXPECT_EQ(bounded.diagnostic().code, "uefi_fv.limit_exceeded");
}

}  // namespace
}  // namespace donkey
