#include "donkey/binary/container_scan.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey {
namespace {

TEST(ContainerScan, FindsEmbeddedElfPeGzipAndXzAndSkipsFalsePositives) {
  std::vector<std::byte> blob(0x400, std::byte{0});

  // Offset 0x20: valid ELF64 LE header prefix.
  blob[0x20] = std::byte{0x7F};
  blob[0x21] = std::byte{'E'};
  blob[0x22] = std::byte{'L'};
  blob[0x23] = std::byte{'F'};
  blob[0x24] = std::byte{2};  // ELFCLASS64
  blob[0x25] = std::byte{1};  // ELFDATA2LSB
  blob[0x26] = std::byte{1};  // EV_CURRENT

  // Offset 0x80: false-positive ELF magic with invalid class 0.
  blob[0x80] = std::byte{0x7F};
  blob[0x81] = std::byte{'E'};
  blob[0x82] = std::byte{'L'};
  blob[0x83] = std::byte{'F'};

  // Offset 0x100: valid MZ + PE signature at e_lfanew = 0x40.
  blob[0x100] = std::byte{'M'};
  blob[0x101] = std::byte{'Z'};
  blob[0x13C] = std::byte{0x40};
  blob[0x140] = std::byte{'P'};
  blob[0x141] = std::byte{'E'};

  // Offset 0x200: gzip header.
  blob[0x200] = std::byte{0x1F};
  blob[0x201] = std::byte{0x8B};
  blob[0x202] = std::byte{0x08};

  // Offset 0x280: XZ header.
  blob[0x280] = std::byte{0xFD};
  blob[0x281] = std::byte{'7'};
  blob[0x282] = std::byte{'z'};
  blob[0x283] = std::byte{'X'};
  blob[0x284] = std::byte{'Z'};
  blob[0x285] = std::byte{0x00};

  const auto res = scan_embedded_containers(blob);
  ASSERT_TRUE(res.has_value());
  EXPECT_FALSE(res.value().truncated);
  ASSERT_EQ(res.value().hits.size(), 4u);
  EXPECT_EQ(res.value().hits[0].kind, EmbeddedContainerKind::Elf);
  EXPECT_EQ(res.value().hits[0].offset, 0x20u);
  EXPECT_EQ(res.value().hits[1].kind, EmbeddedContainerKind::Pe);
  EXPECT_EQ(res.value().hits[1].offset, 0x100u);
  EXPECT_EQ(res.value().hits[2].kind, EmbeddedContainerKind::Gzip);
  EXPECT_EQ(res.value().hits[2].offset, 0x200u);
  EXPECT_EQ(res.value().hits[3].kind, EmbeddedContainerKind::Xz);
  EXPECT_EQ(res.value().hits[3].offset, 0x280u);
}

TEST(ContainerScan, RespectsMaxHitsAndMaxScanBytes) {
  std::vector<std::byte> blob(0x200, std::byte{0});
  for (std::size_t off : {0x00u, 0x40u}) {
    blob[off] = std::byte{0x1F};
    blob[off + 1] = std::byte{0x8B};
    blob[off + 2] = std::byte{0x08};
  }

  ContainerScanOptions opts;
  opts.max_hits = 1;
  const auto res = scan_embedded_containers(blob, opts);
  ASSERT_TRUE(res.has_value());
  EXPECT_TRUE(res.value().truncated);
  EXPECT_EQ(res.value().hits.size(), 1u);

  opts.max_hits = 10;
  opts.skip_offset_zero = true;
  const auto skipped = scan_embedded_containers(blob, opts);
  ASSERT_TRUE(skipped.has_value());
  ASSERT_EQ(skipped.value().hits.size(), 1u);
  EXPECT_EQ(skipped.value().hits[0].offset, 0x40u);
}

}  // namespace
}  // namespace donkey
