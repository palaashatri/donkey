#include "donkey/binary/cpio.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace donkey {
namespace {

void append_hex8(std::vector<std::byte>& out, std::uint32_t value) {
  char buf[9];
  std::snprintf(buf, sizeof(buf), "%08x", value);
  for (int i = 0; i < 8; ++i) {
    out.push_back(static_cast<std::byte>(buf[i]));
  }
}

void append_str(std::vector<std::byte>& out, std::string_view text) {
  for (char ch : text) {
    out.push_back(static_cast<std::byte>(static_cast<unsigned char>(ch)));
  }
}

void pad4(std::vector<std::byte>& out) {
  while ((out.size() & 3U) != 0) {
    out.push_back(std::byte{0});
  }
}

void append_entry(std::vector<std::byte>& out, std::string_view magic, std::string_view name,
                  std::uint32_t mode, std::string_view payload, std::uint32_t check = 0) {
  append_str(out, magic);
  append_hex8(out, 1);           // ino
  append_hex8(out, mode);        // mode
  append_hex8(out, 0);           // uid
  append_hex8(out, 0);           // gid
  append_hex8(out, 1);           // nlink
  append_hex8(out, 1700000000);  // mtime
  append_hex8(out, static_cast<std::uint32_t>(payload.size()));
  append_hex8(out, 0);  // devmajor
  append_hex8(out, 0);  // devminor
  append_hex8(out, 0);  // rdevmajor
  append_hex8(out, 0);  // rdevminor
  append_hex8(out, static_cast<std::uint32_t>(name.size() + 1));
  append_hex8(out, check);
  append_str(out, name);
  out.push_back(std::byte{0});
  pad4(out);
  append_str(out, payload);
  pad4(out);
}

TEST(Cpio, ReadsNewcAndCrcEntriesAndStopsAtTrailer) {
  std::vector<std::byte> buf;
  append_entry(buf, "070701", "bin", 0040755, "");
  append_entry(buf, "070701", "bin/init", 0100755, "hello!");
  append_entry(buf, "070701", "../escape", 0100644, "x");
  append_entry(buf, "070701", "TRAILER!!!", 0, "");

  ASSERT_TRUE(is_cpio(buf));
  auto parsed = read_cpio(buf);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_EQ(parsed.value().format, CpioFormat::Newc);
  EXPECT_FALSE(parsed.value().partial);
  ASSERT_EQ(parsed.value().entries.size(), 3U);
  EXPECT_TRUE(parsed.value().entries[0].is_directory());
  EXPECT_FALSE(parsed.value().entries[0].unsafe_path);
  EXPECT_TRUE(parsed.value().entries[1].is_regular_file());
  EXPECT_EQ(parsed.value().entries[1].filesize, 6U);
  EXPECT_TRUE(parsed.value().entries[1].checksum_valid);
  EXPECT_TRUE(parsed.value().entries[2].unsafe_path);

  std::vector<std::byte> crc;
  const std::string_view body = "abc";  // sum = 97 + 98 + 99 = 294
  append_entry(crc, "070702", "ok.txt", 0100644, body, 294);
  append_entry(crc, "070702", "bad.txt", 0100644, body, 999);
  append_entry(crc, "070702", "TRAILER!!!", 0, "");
  auto crc_res = read_cpio(crc);
  ASSERT_TRUE(crc_res.has_value());
  EXPECT_EQ(crc_res.value().format, CpioFormat::Crc);
  EXPECT_FALSE(crc_res.value().partial);
  ASSERT_EQ(crc_res.value().entries.size(), 2U);
  EXPECT_TRUE(crc_res.value().entries[0].checksum_valid);
  EXPECT_FALSE(crc_res.value().entries[1].checksum_valid);
}

TEST(Cpio, RejectsBadMagicAndReportsPartialOnTruncationOrLimits) {
  const std::vector<std::byte> bad = {std::byte{'x'}, std::byte{'y'}};
  EXPECT_FALSE(is_cpio(bad));
  auto bad_res = read_cpio(bad);
  ASSERT_FALSE(bad_res.has_value());
  EXPECT_EQ(bad_res.diagnostic().code, "cpio.bad_magic");

  std::vector<std::byte> buf;
  append_entry(buf, "070701", "a", 0100644, "1234");
  append_entry(buf, "070701", "b", 0100644, "5678");
  // Missing TRAILER!!! -> partial
  auto no_trailer = read_cpio(buf);
  ASSERT_TRUE(no_trailer.has_value());
  EXPECT_TRUE(no_trailer.value().partial);
  EXPECT_EQ(no_trailer.value().entries.size(), 2U);

  // Truncated second entry -> keeps first, partial
  buf.resize(buf.size() - 2);
  auto trunc = read_cpio(buf);
  ASSERT_TRUE(trunc.has_value());
  EXPECT_TRUE(trunc.value().partial);
  EXPECT_EQ(trunc.value().entries.size(), 1U);

  // Entry limit -> keeps 1, partial
  std::vector<std::byte> limited;
  append_entry(limited, "070701", "a", 0100644, "1");
  append_entry(limited, "070701", "b", 0100644, "2");
  append_entry(limited, "070701", "TRAILER!!!", 0, "");
  CpioOptions opts;
  opts.max_entries = 1;
  auto lim = read_cpio(limited, opts);
  ASSERT_TRUE(lim.has_value());
  EXPECT_TRUE(lim.value().partial);
  EXPECT_EQ(lim.value().entries.size(), 1U);
}

}  // namespace
}  // namespace donkey
