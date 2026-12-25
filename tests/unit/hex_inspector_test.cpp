#include "hex_inspector.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

namespace donkey::ui {
namespace {

const HexInspectorRow& require_row(const HexInspectorSnapshot& snap, std::string_view name) {
  for (const HexInspectorRow& row : snap.rows) {
    if (row.type_name == name) {
      return row;
    }
  }
  ADD_FAILURE() << "missing row: " << name;
  static const HexInspectorRow kEmpty{};
  return kEmpty;
}

TEST(HexInspector, DecodesLittleAndBigEndianIntegersAndFloats) {
  const std::array<std::uint8_t, 8> data = {0x80, 0x3F, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04};
  const auto le = inspect_hex_bytes(data, Endian::Little);
  EXPECT_EQ(require_row(le, "int8").value, "-128 (0x80)");
  EXPECT_EQ(require_row(le, "uint8").value, "128 (0x80)");
  EXPECT_EQ(require_row(le, "uint16").value, "16256 (0x3f80)");

  const auto be = inspect_hex_bytes(data, Endian::Big);
  EXPECT_EQ(require_row(be, "uint16").value, "32831 (0x803f)");

  const float f = 1.5f;
  std::array<std::uint8_t, 4> fbytes{};
  std::memcpy(fbytes.data(), &f, sizeof(f));
  const auto fsnap = inspect_hex_bytes(fbytes, Endian::Little);
  EXPECT_TRUE(require_row(fsnap, "float32").available);
  EXPECT_EQ(require_row(fsnap, "float32").value, "1.5");
  EXPECT_FALSE(require_row(fsnap, "float64").available);
  EXPECT_EQ(require_row(fsnap, "float64").value, "-");

  const double d = -2.25;
  std::array<std::uint8_t, 8> dbytes{};
  std::memcpy(dbytes.data(), &d, sizeof(d));
  const auto dsnap = inspect_hex_bytes(dbytes, Endian::Little);
  EXPECT_TRUE(require_row(dsnap, "float64").available);
  EXPECT_EQ(require_row(dsnap, "float64").value, "-2.25");
}

TEST(HexInspector, HandlesLeb128StringsAndShortBuffersHonestly) {
  const std::array<std::uint8_t, 2> uleb = {0xE5, 0x8E};  // truncated
  const auto trunc = inspect_hex_bytes(uleb, Endian::Little);
  EXPECT_FALSE(require_row(trunc, "ULEB128").available);
  EXPECT_EQ(require_row(trunc, "ULEB128").value, "(truncated)");

  const std::array<std::uint8_t, 3> valid = {0xE5, 0x8E, 0x26};  // 624485
  const auto ok = inspect_hex_bytes(valid, Endian::Little);
  EXPECT_TRUE(require_row(ok, "ULEB128").available);
  EXPECT_EQ(require_row(ok, "ULEB128").value, "624485 (0x98765)");

  const std::array<std::uint8_t, 1> neg = {0x7F};  // -1 SLEB128
  const auto sneg = inspect_hex_bytes(neg, Endian::Little);
  EXPECT_TRUE(require_row(sneg, "SLEB128").available);
  EXPECT_EQ(require_row(sneg, "SLEB128").value, "-1 (0xffffffffffffffff)");

  const std::array<std::uint8_t, 11> ovf = {0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
                                            0x80, 0x80, 0x80, 0x80, 0x01};
  const auto osnap = inspect_hex_bytes(ovf, Endian::Little);
  EXPECT_FALSE(require_row(osnap, "ULEB128").available);
  EXPECT_EQ(require_row(osnap, "ULEB128").value, "(overflow)");
  EXPECT_FALSE(require_row(osnap, "SLEB128").available);
  EXPECT_EQ(require_row(osnap, "SLEB128").value, "(overflow)");

  const std::array<std::uint8_t, 8> utf16 = {'H', 0, 'i', 0, '!', 0, 0, 0};
  const auto usnap = inspect_hex_bytes(utf16, Endian::Little);
  EXPECT_EQ(require_row(usnap, "UTF-16LE").value, "u\"Hi!\"");

  const std::array<std::uint8_t, 4> ascii = {'A', 'B', '\n', 0};
  const auto asnap = inspect_hex_bytes(ascii, Endian::Little);
  EXPECT_EQ(require_row(asnap, "ASCII / UTF-8").value, "\"AB\\n\"");

  const auto empty = inspect_hex_bytes({}, Endian::Little);
  for (const HexInspectorRow& row : empty.rows) {
    EXPECT_FALSE(row.available);
    EXPECT_EQ(row.value, "-");
  }
}

}  // namespace
}  // namespace donkey::ui
