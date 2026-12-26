#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

#include "donkey/binary/eh_frame.h"
#include "donkey/binary/image.h"
#include "donkey/binary/lsda.h"

namespace {

std::vector<std::byte> bytes_of(std::initializer_list<unsigned> values) {
  std::vector<std::byte> out;
  for (const unsigned value : values) {
    out.push_back(static_cast<std::byte>(value & 0xFFU));
  }
  return out;
}

void append_u32(std::vector<std::byte>& out, std::uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) {
    out.push_back(static_cast<std::byte>((value >> shift) & 0xFFU));
  }
}

constexpr std::uint64_t kAddress = 0x400000;
constexpr std::uint64_t kFunctionStart = 0x401000;

}  // namespace

// The LSDA of a real C++ fixture (hierarchy-aarch64-nopie, GCC 13.3 AArch64, -O0) hand-decoded
// from its `.gcc_except_table` bytes: ff ff 01 0b ac 01 20 8c 02 00 ac 02 04 00 00.
// LPStart and TType are omitted, the call-site encoding is uleb128 and the table is 11 bytes:
// (172, 32, 268, 0), (300, 4, 0, 0), then the terminator 0 and one byte of padding. The function
// is use_hierarchy at 0x400a84, so the first range is 0x400b30..0x400b50 with landing pad
// 0x400b90, and the second is 0x400bb0..0x400bb4 (the _Unwind_Resume call) with no landing pad.
TEST(Lsda, ReadsTheFixtureCallSites) {
  const std::string path = std::string(DONKEY_FIXTURE_DIR) + "/rtti/hierarchy-aarch64-nopie";
  auto loaded = donkey::load_binary(path);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  auto frames = donkey::read_eh_frame_of_image(loaded.value().image, loaded.value().data.span());
  ASSERT_TRUE(frames.has_value()) << frames.diagnostic().message;
  std::uint64_t lsda_address = 0;
  for (const donkey::EhFrameFunction& frame : frames.value().functions) {
    if (frame.start == 0x400a84) {
      lsda_address = frame.lsda;
    }
  }
  ASSERT_EQ(lsda_address, 0x401324U) << "the LSDA pointer of use_hierarchy";
  auto lsda = donkey::read_lsda_of_image(loaded.value().image, loaded.value().data.span(),
                                         lsda_address, 0x400a84);
  ASSERT_TRUE(lsda.has_value()) << lsda.diagnostic().message;
  EXPECT_FALSE(lsda.value().header.has_lpstart);
  EXPECT_EQ(lsda.value().header.ttype_encoding, 0xffU);
  EXPECT_EQ(lsda.value().header.call_site_encoding, 0x01U);
  ASSERT_EQ(lsda.value().call_sites.size(), 2U);
  EXPECT_EQ(lsda.value().call_sites[0].start, 0x400b30U);
  EXPECT_EQ(lsda.value().call_sites[0].length, 0x20U);
  EXPECT_EQ(lsda.value().call_sites[0].landing_pad, 0x400b90U);
  EXPECT_EQ(lsda.value().call_sites[0].action, 0U);
  EXPECT_EQ(lsda.value().call_sites[1].start, 0x400bb0U);
  EXPECT_EQ(lsda.value().call_sites[1].length, 0x4U);
  EXPECT_EQ(lsda.value().call_sites[1].landing_pad, 0U);
}

TEST(Lsda, ReadsLPStartTTypeAndUlebCallSites) {
  // LPStart (pcrel sdata4) at 0x401000, TType encoding 0x1b with a type table at 0x400018, a
  // uleb128 call-site table of 13 bytes: (0x10, 0x20, 0x30, 1), (0x50, 8, 0, 0), (0x60, 4, 1, 0)
  // and the terminator. The cleanup marker 1 gives no landing pad.
  const auto bytes = bytes_of({0x1b, 0xff, 0x0f, 0x00, 0x00,  // LPStart: 0x401000
                               0x1b, 0x11,                    // TType: encoding, offset
                               0x01, 0x0d,                    // call-site encoding, table length
                               0x10, 0x20, 0x30, 0x01, 0x50, 0x08, 0x00,
                               0x00, 0x60, 0x04, 0x01, 0x00, 0x00,  // terminator and padding
                               0x01, 0x02,                          // action table
                               0x02, 0x80, 0x00});  // type table: length, two entries
  auto result = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().header.has_lpstart);
  EXPECT_EQ(result.value().header.lpstart, 0x401000U);
  EXPECT_EQ(result.value().header.ttype_encoding, 0x1bU);
  EXPECT_EQ(result.value().header.ttype, 0x400018U);
  EXPECT_EQ(result.value().header.call_site_encoding, 0x01U);
  ASSERT_EQ(result.value().call_sites.size(), 3U);
  EXPECT_EQ(result.value().call_sites[0].start, 0x401010U);
  EXPECT_EQ(result.value().call_sites[0].length, 0x20U);
  EXPECT_EQ(result.value().call_sites[0].landing_pad, 0x401030U);
  EXPECT_EQ(result.value().call_sites[0].action, 1U);
  EXPECT_EQ(result.value().call_sites[1].start, 0x401050U);
  EXPECT_EQ(result.value().call_sites[1].landing_pad, 0U);
  EXPECT_EQ(result.value().call_sites[2].start, 0x401060U);
  EXPECT_EQ(result.value().call_sites[2].landing_pad, 0U) << "the cleanup marker is no address";
}

TEST(Lsda, ReadsUdata4CallSites) {
  // No LPStart (the function start is the base), no TType, udata4 call sites: one entry of 16
  // bytes and the 4-byte terminator.
  std::vector<std::byte> bytes = bytes_of({0xff, 0xff, 0x03, 0x14});
  for (const std::uint32_t value : {0x10U, 0x20U, 0x40U, 0U, 0U}) {
    append_u32(bytes, value);
  }
  auto result = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().call_sites.size(), 1U);
  EXPECT_EQ(result.value().call_sites[0].start, kFunctionStart + 0x10);
  EXPECT_EQ(result.value().call_sites[0].length, 0x20U);
  EXPECT_EQ(result.value().call_sites[0].landing_pad, kFunctionStart + 0x40);
}

TEST(Lsda, AnOmittedLPStartUsesTheFunctionStart) {
  const auto bytes = bytes_of({0xff, 0xff, 0x01, 0x04, 0x08, 0x10, 0x18, 0x00});
  auto result = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().call_sites.size(), 1U);
  EXPECT_EQ(result.value().call_sites[0].start, kFunctionStart + 0x08);
  EXPECT_EQ(result.value().call_sites[0].landing_pad, kFunctionStart + 0x18);
}

TEST(Lsda, EmptyTableHasNoCallSites) {
  const auto bytes = bytes_of({0xff, 0xff, 0x01, 0x00});
  auto result = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  EXPECT_TRUE(result.value().call_sites.empty());
}

TEST(Lsda, RefusesTruncatedTables) {
  // No header at all.
  auto empty = donkey::read_lsda({}, kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_FALSE(empty.has_value());
  EXPECT_EQ(empty.diagnostic().code, "lsda.truncated");
  // A table length past the bytes.
  auto table = donkey::read_lsda(bytes_of({0xff, 0xff, 0x01, 0x40}), kAddress, kFunctionStart, 8,
                                 donkey::Endian::Little);
  ASSERT_FALSE(table.has_value());
  EXPECT_EQ(table.diagnostic().code, "lsda.truncated");
  // An entry whose fields run past the table.
  auto entry = donkey::read_lsda(bytes_of({0xff, 0xff, 0x01, 0x03, 0x10, 0x20, 0x30}), kAddress,
                                 kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_FALSE(entry.has_value());
  EXPECT_EQ(entry.diagnostic().code, "lsda.truncated");
  // An overlong uleb128.
  std::vector<std::byte> overlong = bytes_of({0xff, 0xff, 0x01});
  for (int i = 0; i < 11; ++i) {
    overlong.push_back(std::byte{0x80});
  }
  auto leb = donkey::read_lsda(overlong, kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_FALSE(leb.has_value());
  EXPECT_EQ(leb.diagnostic().code, "lsda.truncated");
}

TEST(Lsda, RefusesEncodingsItCannotFollow) {
  // The call-site encoding is omitted.
  auto omitted = donkey::read_lsda(bytes_of({0xff, 0xff, 0xff, 0x00}), kAddress, kFunctionStart, 8,
                                   donkey::Endian::Little);
  ASSERT_FALSE(omitted.has_value());
  EXPECT_EQ(omitted.diagnostic().code, "lsda.bad_encoding");
  // An indirect call-site encoding.
  auto indirect = donkey::read_lsda(bytes_of({0xff, 0xff, 0x81, 0x00}), kAddress, kFunctionStart, 8,
                                    donkey::Endian::Little);
  ASSERT_FALSE(indirect.has_value());
  EXPECT_EQ(indirect.diagnostic().code, "lsda.bad_encoding");
  // LPStart with an application this reader does not have (datarel).
  auto datarel = donkey::read_lsda(bytes_of({0x3b, 0x00, 0x00, 0x00, 0x00, 0xff, 0x01, 0x00}),
                                   kAddress, kFunctionStart, 8, donkey::Endian::Little);
  ASSERT_FALSE(datarel.has_value());
  EXPECT_EQ(datarel.diagnostic().code, "lsda.bad_encoding");
}

TEST(Lsda, RefusesMoreCallSitesThanTheLimit) {
  // Two entries, a limit of one.
  const auto bytes =
      bytes_of({0xff, 0xff, 0x01, 0x08, 0x10, 0x20, 0x30, 0x00, 0x40, 0x08, 0x50, 0x00});
  auto result = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little,
                                  /*max_call_sites=*/1);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "lsda.too_many");
}

TEST(Lsda, RefusesAPointerSizeThatIsNeitherFourNorEight) {
  auto result = donkey::read_lsda({}, kAddress, kFunctionStart, 3, donkey::Endian::Little);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "lsda.bad_pointer_size");
}

TEST(Lsda, AnImageWithoutTheLsdaAddressRefusesIt) {
  donkey::BinaryImage image;
  image.bits = 64;
  auto missing = donkey::read_lsda_of_image(image, {}, 0, kFunctionStart);
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "lsda.missing");
  auto outside = donkey::read_lsda_of_image(image, {}, 0x1000, kFunctionStart);
  ASSERT_FALSE(outside.has_value());
  EXPECT_EQ(outside.diagnostic().code, "lsda.outside_file");
}

// The LSDA's fields follow the image's byte order.
TEST(Lsda, ReadsABigEndianTable) {
  std::vector<std::byte> bytes = bytes_of({0xff, 0xff, 0x03, 0x14});
  for (const std::uint32_t value : {0x10U, 0x20U, 0x40U, 0U, 0U}) {
    for (int shift = 24; shift >= 0; shift -= 8) {
      bytes.push_back(static_cast<std::byte>((value >> shift) & 0xFFU));
    }
  }
  auto result = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Big);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().message;
  ASSERT_EQ(result.value().call_sites.size(), 1U);
  EXPECT_EQ(result.value().call_sites[0].start, kFunctionStart + 0x10);
  EXPECT_EQ(result.value().call_sites[0].landing_pad, kFunctionStart + 0x40);
}

TEST(Lsda, RefusesOverflowingTenthByteLeb128) {
  // 10-byte ULEB128 with 10th byte 0x02 overflows 64 bits.
  {
    std::vector<std::byte> bytes = bytes_of({0xff, 0xff, 0x01});
    for (int i = 0; i < 9; ++i) {
      bytes.push_back(std::byte{0x80});
    }
    bytes.push_back(std::byte{0x02});
    auto res = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "lsda.truncated");
  }
  // 10-byte SLEB128 with invalid sign-extension 10th byte (0x02 and 0x7e), as LPStart.
  for (const unsigned last_byte : {0x02U, 0x7eU}) {
    std::vector<std::byte> bytes = bytes_of({0x09});
    for (int i = 0; i < 9; ++i) {
      bytes.push_back(std::byte{0xff});
    }
    bytes.push_back(static_cast<std::byte>(last_byte));
    for (const std::byte b : bytes_of({0xff, 0x01, 0x00})) {
      bytes.push_back(b);
    }
    auto res = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
    ASSERT_FALSE(res.has_value()) << last_byte;
    EXPECT_EQ(res.diagnostic().code, "lsda.truncated") << last_byte;
  }
  // Valid 10-byte SLEB128 LPStart values: -1 (0xff * 9, 0x7f) and 0 (0x80 * 9, 0x00).
  for (const bool negative : {true, false}) {
    std::vector<std::byte> bytes = bytes_of({0x09});
    for (int i = 0; i < 9; ++i) {
      bytes.push_back(negative ? std::byte{0xff} : std::byte{0x80});
    }
    bytes.push_back(negative ? std::byte{0x7f} : std::byte{0x00});
    for (const std::byte b : bytes_of({0xff, 0x01, 0x00})) {
      bytes.push_back(b);
    }
    auto res = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
    ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
    EXPECT_EQ(res.value().header.lpstart, negative ? ~std::uint64_t{0} : std::uint64_t{0});
  }
  // An action that overflows 64 bits is refused, whatever the call-site encoding.
  {
    std::vector<std::byte> bytes = bytes_of({0xff, 0xff, 0x01, 0x0d, 0x04, 0x10, 0x01});
    for (int i = 0; i < 9; ++i) {
      bytes.push_back(std::byte{0x80});
    }
    bytes.push_back(std::byte{0x02});
    auto res = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "lsda.truncated");
  }
  // The action is ULEB128 even when the call sites are SLEB128: 0x7f is 127, not -1.
  {
    const auto bytes = bytes_of({0xff, 0xff, 0x09, 0x04, 0x10, 0x01, 0x02, 0x7f});
    auto res = donkey::read_lsda(bytes, kAddress, kFunctionStart, 8, donkey::Endian::Little);
    ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
    ASSERT_EQ(res.value().call_sites.size(), 1U);
    EXPECT_EQ(res.value().call_sites.at(0).action, 127U);
  }
}

TEST(Lsda, RefusesUnsupportedFormatEncodingsAsBadEncoding) {
  auto bad_cs = donkey::read_lsda(bytes_of({0xff, 0xff, 0x05, 0x00}), kAddress, kFunctionStart, 8,
                                  donkey::Endian::Little);
  ASSERT_FALSE(bad_cs.has_value());
  EXPECT_EQ(bad_cs.status(), donkey::Status::Unsupported);
  EXPECT_EQ(bad_cs.diagnostic().code, "lsda.bad_encoding");

  auto bad_lp = donkey::read_lsda(bytes_of({0x07, 0xff, 0x01, 0x00}), kAddress, kFunctionStart, 8,
                                  donkey::Endian::Little);
  ASSERT_FALSE(bad_lp.has_value());
  EXPECT_EQ(bad_lp.status(), donkey::Status::Unsupported);
  EXPECT_EQ(bad_lp.diagnostic().code, "lsda.bad_encoding");
}
