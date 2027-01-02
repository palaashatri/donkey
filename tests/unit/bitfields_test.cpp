#include "donkey/project/bitfields.h"
#include "donkey/project/cdecl.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace donkey {
namespace {

TypeTable make_base_table(TypeId& u32_id, TypeId& s32_id, TypeId& u64_id) {
  TypeTable t;
  u32_id = TypeId{1};
  s32_id = TypeId{2};
  u64_id = TypeId{3};
  auto put_int = [&](TypeId id, const char* name, std::uint64_t size, bool is_signed) {
    TypeDefinition def;
    def.id = id;
    def.kind = TypeKind::Integer;
    def.name = name;
    def.provenance = TypeProvenance::User;
    def.size = size;
    def.is_signed = is_signed;
    t.put(std::move(def));
  };
  put_int(u32_id, "uint32_t", 4, false);
  put_int(s32_id, "int32_t", 4, true);
  put_int(u64_id, "uint64_t", 8, false);
  return t;
}

TEST(Bitfields, DecodesLittleAndBigEndianCrossByteAndSignedFields) {
  TypeId u32_id, s32_id, u64_id;
  TypeTable table = make_base_table(u32_id, s32_id, u64_id);

  // Byte 0: 0b11101_101 (low 3 bits = 5, upper 5 bits = 0b11101 = -3 signed)
  // Byte 1: 0xAB
  // Byte 2: 0x0C (12-bit starting at byte 1 bit 0 = 0xCAB)
  const std::array<std::byte, 8> data = {
      std::byte{0xED}, std::byte{0xAB}, std::byte{0x0C}, std::byte{0x00},
      std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x80},
  };

  TypeField f_lo{"lo", 0, u32_id, 0, 3, false};
  auto lo = extract_bitfield(data, table, f_lo, Endian::Little);
  ASSERT_TRUE(lo.has_value());
  EXPECT_EQ(lo.value().raw_unsigned, 5u);
  EXPECT_EQ(lo.value().signed_value, 5);

  TypeField f_neg{"neg", 0, s32_id, 3, 5, false};
  auto neg = extract_bitfield(data, table, f_neg, Endian::Little);
  ASSERT_TRUE(neg.has_value());
  EXPECT_EQ(neg.value().raw_unsigned, 0x1Du);
  EXPECT_EQ(neg.value().signed_value, -3);

  TypeField f_cross{"cross", 1, u32_id, 0, 12, false};
  auto cross = extract_bitfield(data, table, f_cross, Endian::Little);
  ASSERT_TRUE(cross.has_value());
  EXPECT_EQ(cross.value().raw_unsigned, 0xCABu);

  TypeField f_full{"full", 0, u64_id, 0, 64, false};
  auto full = extract_bitfield(data, table, f_full, Endian::Little);
  ASSERT_TRUE(full.has_value());
  EXPECT_EQ(full.value().raw_unsigned, 0x80000000000CABEDULL);

  // Big-endian: byte 0 = 0b101_11010 -> top 3 bits = 5.
  const std::array<std::byte, 2> be = {std::byte{0b10111010}, std::byte{0x80}};
  auto be_val = extract_bitfield(be, table, f_lo, Endian::Big);
  ASSERT_TRUE(be_val.has_value());
  EXPECT_EQ(be_val.value().raw_unsigned, 5u);
}

TEST(Bitfields, ExtractsStructMembersAndRejectsInvalidInputs) {
  TypeId u32_id, s32_id, u64_id;
  TypeTable table = make_base_table(u32_id, s32_id, u64_id);
  TypeDefinition st;
  st.id = TypeId{10};
  st.kind = TypeKind::Struct;
  st.name = "flags_t";
  st.size = 4;
  st.fields = {
      {"a", 0, u32_id, 0, 4, false},
      {"", 0, u32_id, 4, 2, true},  // padding skipped
      {"b", 0, s32_id, 6, 2, false},
  };
  table.put(st);

  // 0b11_00_0101 = 0xC5 -> a = 5, b = 0b11 = -1 signed
  const std::array<std::byte, 4> data = {std::byte{0xC5}, std::byte{0}, std::byte{0}, std::byte{0}};
  auto vals = extract_struct_bitfields(data, table, TypeId{10});
  ASSERT_TRUE(vals.has_value());
  ASSERT_EQ(vals.value().size(), 2u);
  EXPECT_EQ(vals.value()[0].name, "a");
  EXPECT_EQ(vals.value()[0].raw_unsigned, 5u);
  EXPECT_EQ(vals.value()[1].name, "b");
  EXPECT_EQ(vals.value()[1].signed_value, -1);

  EXPECT_EQ(extract_bitfield(data, table, st.fields[1]).diagnostic().code,
            "bitfields.padding_field");
  EXPECT_EQ(extract_bitfield(data, table, {"x", 0, u32_id, 0, 0, false}).diagnostic().code,
            "bitfields.invalid_width");
  EXPECT_EQ(extract_bitfield(data, table, {"x", 0, u32_id, 8, 1, false}).diagnostic().code,
            "bitfields.invalid_offset");
  EXPECT_EQ(extract_bitfield(data, table, {"x", 4, u32_id, 0, 1, false}).diagnostic().code,
            "bitfields.out_of_bounds");
  EXPECT_EQ(extract_struct_bitfields(data, table, u32_id).diagnostic().code,
            "bitfields.not_a_struct");
}

TEST(Bitfields, DecodesParsedNegativeEnumBitfieldAsSigned) {
  TypeTable table;
  CDeclarationOptions opts;
  opts.bit_fields = CBitFieldLayout::SystemV;
  auto parsed = parse_c_declarations(
      "enum E { NEG = -1, ZERO = 0 }; struct S { signed int i:3; enum E e:3; };", table, opts);
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  TypeId struct_id{};
  for (TypeDefinition& def : parsed.value()) {
    if (def.kind == TypeKind::Struct && def.name == "S") {
      struct_id = def.id;
    }
    table.put(std::move(def));
  }
  ASSERT_TRUE(struct_id.valid());
  ASSERT_TRUE(table.validate().has_value());

  // 0x3f = 0b00_111_111 -> i = -1, e = -1.
  const std::array<std::byte, 4> data = {std::byte{0x3F}, std::byte{0}, std::byte{0}, std::byte{0}};
  auto vals = extract_struct_bitfields(data, table, struct_id);
  ASSERT_TRUE(vals.has_value()) << vals.diagnostic().message;
  ASSERT_EQ(vals.value().size(), 2u);
  EXPECT_TRUE(vals.value()[0].is_signed);
  EXPECT_EQ(vals.value()[0].signed_value, -1);
  EXPECT_TRUE(vals.value()[1].is_signed);
  EXPECT_EQ(vals.value()[1].signed_value, -1);
}

}  // namespace
}  // namespace donkey
