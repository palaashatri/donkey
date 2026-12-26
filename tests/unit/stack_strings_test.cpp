#include "donkey/ir/stack_strings.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey {
namespace {

TEST(StackStrings, RecoversAsciiAndUtf16LeStringsWithBaseOffsets) {
  const std::vector<std::uint8_t> buf = {
      0x00, 0xFF,                                              // noise
      'h',  'e',  'l', 'l',  'o', 0x00,                        // ASCII @ +2
      0x00, 0x00,                                              // gap
      'W',  0x00, 'i', 0x00, 'd', 0x00, 'e', 0x00, 0x00, 0x00  // UTF-16LE @ +10
  };
  const auto hits = recover_stack_strings(0x7FF000, buf);
  ASSERT_EQ(hits.size(), 2u);
  EXPECT_EQ(hits[0].address, 0x7FF002u);
  EXPECT_EQ(hits[0].text, "hello");
  EXPECT_EQ(hits[0].encoding, "ascii");
  EXPECT_EQ(hits[0].byte_length, 5u);

  EXPECT_EQ(hits[1].address, 0x7FF00Au);
  EXPECT_EQ(hits[1].text, "Wide");
  EXPECT_EQ(hits[1].encoding, "utf16le");
  EXPECT_EQ(hits[1].byte_length, 8u);
}

TEST(StackStrings, RespectsMinLengthAndMaxResults) {
  const std::vector<std::uint8_t> buf = {'a', 'b', 'c', 0,   'o', 'n', 'e',
                                         '!', 0,   't', 'w', 'o', '!'};
  StackStringOptions opts;
  opts.min_length = 4;
  opts.max_results = 1;
  const auto hits = recover_stack_strings(0x1000, buf, opts);
  ASSERT_EQ(hits.size(), 1u);
  EXPECT_EQ(hits[0].text, "one!");
}

TEST(StackStrings, FindsAUtf16StartInsideARejectedRunAndRefusesAWrappingBuffer) {
  const std::vector<std::uint8_t> bytes = {'!', 'T', 0, 'e', 0, 's', 0, 't', 0, 0, 0};
  const auto found = recover_stack_strings(0x100, bytes, {});
  ASSERT_EQ(found.size(), 1u);
  EXPECT_EQ(found[0].text, "Test");
  const std::vector<std::uint8_t> wrap = {0, 'T', 'e', 's', 't', 0};
  EXPECT_TRUE(recover_stack_strings(UINT64_MAX, wrap, {}).empty());
}

}  // namespace
}  // namespace donkey
