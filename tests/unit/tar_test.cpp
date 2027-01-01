#include "donkey/binary/tar.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace donkey {
namespace {

void write_octal(std::array<std::byte, 512>& blk, std::size_t offset, std::size_t width,
                 std::uint64_t value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%0*llo", static_cast<int>(width - 1),
                static_cast<unsigned long long>(value));
  std::memcpy(blk.data() + offset, buf, width - 1);
  blk[offset + width - 1] = std::byte{0};
}

void finalize_checksum(std::array<std::byte, 512>& blk) {
  std::memset(blk.data() + 148, ' ', 8);
  std::uint64_t sum = 0;
  for (std::byte b : blk) {
    sum += static_cast<unsigned char>(b);
  }
  write_octal(blk, 148, 7, sum);
  blk[155] = std::byte{' '};
}

void append_tar_entry(std::vector<std::byte>& out, std::string_view name, std::string_view prefix,
                      char typeflag, std::string_view payload, bool gnu = false,
                      std::uint32_t mode = 0644) {
  std::array<std::byte, 512> blk{};
  std::memcpy(blk.data(), name.data(), name.size());
  write_octal(blk, 100, 8, mode);
  write_octal(blk, 108, 8, 0);
  write_octal(blk, 116, 8, 0);
  write_octal(blk, 124, 12, payload.size());
  write_octal(blk, 136, 12, 1700000000);
  blk[156] = static_cast<std::byte>(typeflag);
  if (gnu) {
    std::memcpy(blk.data() + 257, "ustar ", 6);
    std::memcpy(blk.data() + 263, " \0", 2);
  } else {
    std::memcpy(blk.data() + 257, "ustar\0", 6);
    std::memcpy(blk.data() + 263, "00", 2);
    if (!prefix.empty()) {
      std::memcpy(blk.data() + 345, prefix.data(), prefix.size());
    }
  }
  finalize_checksum(blk);
  out.insert(out.end(), blk.begin(), blk.end());
  for (char ch : payload) {
    out.push_back(static_cast<std::byte>(static_cast<unsigned char>(ch)));
  }
  while ((out.size() % 512U) != 0) {
    out.push_back(std::byte{0});
  }
}

void append_trailer(std::vector<std::byte>& out) {
  out.insert(out.end(), 1024, std::byte{0});
}

TEST(Tar, ReadsPosixUstarAndGnuLongNamesAndFlagsUnsafePaths) {
  std::vector<std::byte> archive;
  append_tar_entry(archive, "init", "etc", '0', "ok", false, 0755);
  append_tar_entry(archive, "dir", "", '5', "", false, 0755);
  append_tar_entry(archive, "././@LongLink", "", 'L',
                   std::string_view("very/long/path/file.bin\0", 24), true);
  append_tar_entry(archive, "truncated", "", '0', "data", true);
  append_tar_entry(archive, "../escape", "", '0', "x");
  append_trailer(archive);

  ASSERT_TRUE(is_tar(archive));
  auto parsed = read_tar(archive);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  EXPECT_FALSE(parsed.value().partial);
  ASSERT_EQ(parsed.value().entries.size(), 4U);
  EXPECT_EQ(parsed.value().entries[0].name, "etc/init");
  EXPECT_EQ(parsed.value().entries[0].kind, TarEntryKind::Regular);
  EXPECT_EQ(parsed.value().entries[0].size, 2U);
  EXPECT_FALSE(parsed.value().entries[0].unsafe_path);
  EXPECT_EQ(parsed.value().entries[1].kind, TarEntryKind::Directory);
  EXPECT_EQ(parsed.value().entries[2].name, "very/long/path/file.bin");
  EXPECT_TRUE(parsed.value().entries[3].unsafe_path);
}

TEST(Tar, RejectsBadHeaderAndReportsPartialOnTruncationOrLimits) {
  std::vector<std::byte> junk(512, std::byte{'x'});
  EXPECT_FALSE(is_tar(junk));
  auto bad = read_tar(junk);
  ASSERT_FALSE(bad.has_value());
  EXPECT_EQ(bad.diagnostic().code, "tar.bad_header");

  std::vector<std::byte> archive;
  append_tar_entry(archive, "a", "", '0', "hello");
  auto no_trailer = read_tar(archive);
  ASSERT_TRUE(no_trailer.has_value());
  EXPECT_TRUE(no_trailer.value().partial);
  EXPECT_EQ(no_trailer.value().entries.size(), 1U);

  append_tar_entry(archive, "b", "", '0', "world");
  append_trailer(archive);
  TarOptions opts;
  opts.max_entries = 1;
  auto limited = read_tar(archive, opts);
  ASSERT_TRUE(limited.has_value());
  EXPECT_TRUE(limited.value().partial);
  EXPECT_EQ(limited.value().entries.size(), 1U);
}

}  // namespace
}  // namespace donkey
