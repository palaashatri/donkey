#include "donkey/project/equates.h"

#include <gtest/gtest.h>

namespace donkey {
namespace {

TEST(Equates, FormatsExactEnumAndDecomposesBitfieldsWithRemainder) {
  EquateTable table;
  EquateSet prot;
  prot.name = "mmap_prot";
  prot.is_bitfield = true;
  prot.width = 4;
  prot.members = {
      {"PROT_NONE", 0x0}, {"PROT_READ", 0x1}, {"PROT_WRITE", 0x2},
      {"PROT_EXEC", 0x4}, {"PROT_RW", 0x3},
  };
  ASSERT_TRUE(table.add_set(prot).has_value());
  ASSERT_TRUE(table.bind(0x401000, 2, "mmap_prot").has_value());

  EXPECT_EQ(table.format_value("mmap_prot", 0x0).value(), "PROT_NONE");
  EXPECT_EQ(table.format_value("mmap_prot", 0x3).value(), "PROT_RW");
  EXPECT_EQ(table.format_value("mmap_prot", 0x7).value(), "PROT_RW | PROT_EXEC");
  EXPECT_EQ(table.format_value("mmap_prot", 0x15).value(), "PROT_EXEC | PROT_READ | 0x10");
  EXPECT_EQ(table.format_operand(0x401000, 2, 0x5).value(), "PROT_EXEC | PROT_READ");
  EXPECT_FALSE(table.format_operand(0x401000, 1, 0x5).has_value());
}

TEST(Equates, RejectsInvalidNamesWidthsAndUnknownSets) {
  EquateTable table;
  EquateSet bad_name;
  bad_name.name = "bad name";
  EXPECT_FALSE(table.add_set(bad_name).has_value());

  EquateSet bad_width;
  bad_width.name = "ok";
  bad_width.width = 3;
  EXPECT_FALSE(table.add_set(bad_width).has_value());

  EXPECT_FALSE(table.bind(0x1000, 0, "missing").has_value());
  EXPECT_FALSE(table.format_value("missing", 1).has_value());

  // Leading-digit names cannot collide with hexadecimal literals.
  EquateSet digit_set;
  digit_set.name = "1BAD";
  EXPECT_FALSE(table.add_set(digit_set).has_value());

  EquateSet digit_member;
  digit_member.name = "flags";
  digit_member.is_bitfield = true;
  digit_member.width = 4;
  digit_member.members = {{"0x10", 0x1}};
  EXPECT_FALSE(table.add_set(digit_member).has_value());

  EquateSet digit_member2;
  digit_member2.name = "flags2";
  digit_member2.width = 4;
  digit_member2.members = {{"1FLAG", 0x1}};
  EXPECT_FALSE(table.add_set(digit_member2).has_value());
}

TEST(Equates, RejectsConflictingDuplicateNamesAndKeepsAliases) {
  EquateTable table;
  EquateSet initial;
  initial.name = "perm";
  initial.is_bitfield = true;
  initial.width = 4;
  initial.members = {{"READ", 0x1}, {"R", 0x1}, {"WRITE", 0x2}, {"READ", 0x1}};
  ASSERT_TRUE(table.add_set(initial).has_value());
  EXPECT_EQ(table.format_value("perm", 0x1).value(), "R");
  EXPECT_EQ(table.format_value("perm", 0x3).value(), "WRITE | R");

  EquateSet conflicting;
  conflicting.name = "perm";
  conflicting.is_bitfield = true;
  conflicting.width = 4;
  conflicting.members = {{"A", 0x1}, {"A", 0x2}};
  auto res = table.add_set(conflicting);
  ASSERT_FALSE(res.has_value());
  EXPECT_EQ(res.diagnostic().code, "equates.conflicting_member");
  // Existing set must remain intact.
  EXPECT_EQ(table.format_value("perm", 0x1).value(), "R");
  EXPECT_EQ(table.format_value("perm", 0x3).value(), "WRITE | R");
}

TEST(Equates, FormatsIntegerRepresentationsAndOperandOverrides) {
  EXPECT_EQ(format_integer_repr(0x2a, 4, IntRepr::Hex).value(), "0x2a");
  EXPECT_EQ(format_integer_repr(0x100, 1, IntRepr::UnsignedDec).value(), "0");
  EXPECT_EQ(format_integer_repr(0x80, 1, IntRepr::SignedDec).value(), "-128");
  EXPECT_EQ(format_integer_repr(0x8000, 2, IntRepr::SignedDec).value(), "-32768");
  EXPECT_EQ(format_integer_repr(0x80000000ULL, 4, IntRepr::SignedDec).value(), "-2147483648");
  EXPECT_EQ(format_integer_repr(0x8000000000000000ULL, 8, IntRepr::SignedDec).value(),
            "-9223372036854775808");
  EXPECT_EQ(format_integer_repr(0, 4, IntRepr::Binary).value(), "0b0");
  EXPECT_EQ(format_integer_repr(0x0a, 4, IntRepr::Binary).value(), "0b1010");
  EXPECT_EQ(format_integer_repr('A', 1, IntRepr::Char).value(), "'A'");
  EXPECT_EQ(format_integer_repr('\n', 1, IntRepr::Char).value(), "'\\n'");
  EXPECT_EQ(format_integer_repr(0x01, 1, IntRepr::Char).value(), "0x1");
  EXPECT_EQ(format_integer_repr(0x41424344ULL, 4, IntRepr::Char).value(), "'ABCD'");
  EXPECT_EQ(format_integer_repr(0x41014344ULL, 4, IntRepr::Char).value(), "0x41014344");
  EXPECT_EQ(format_integer_repr(0, 4, IntRepr::Char).value(), "'\\0'");

  auto bad_width = format_integer_repr(1, 3, IntRepr::Hex);
  ASSERT_FALSE(bad_width.has_value());
  EXPECT_EQ(bad_width.diagnostic().code, "equates.invalid_width");

  EquateTable table;
  EquateSet eq;
  eq.name = "codes";
  eq.width = 4;
  eq.members = {{"OK", 1}};
  ASSERT_TRUE(table.add_set(eq).has_value());
  ASSERT_FALSE(table.set_repr(0x1000, 0, IntRepr::Binary, 3).has_value());
  ASSERT_TRUE(table.set_repr(0x1000, 0, IntRepr::Binary, 4).has_value());
  EXPECT_EQ(table.repr_binding_count(), 1U);
  EXPECT_EQ(table.format_operand(0x1000, 0, 5).value(), "0b101");

  // Equate set binding takes precedence over IntRepr binding.
  ASSERT_TRUE(table.bind(0x1000, 0, "codes").has_value());
  EXPECT_EQ(table.format_operand(0x1000, 0, 1).value(), "OK");

  // Removing the set cleans up its bindings, falling back to IntRepr.
  EXPECT_TRUE(table.remove_set("codes"));
  EXPECT_FALSE(table.remove_set("codes"));
  EXPECT_EQ(table.binding_count(), 0U);
  EXPECT_EQ(table.format_operand(0x1000, 0, 5).value(), "0b101");

  // Removing via an aliased view into the stored long set name must remain safe.
  EquateSet long_eq;
  long_eq.name = std::string(80, 'k');
  long_eq.width = 4;
  long_eq.members = {{"FLAG", 1}};
  ASSERT_TRUE(table.add_set(long_eq).has_value());
  ASSERT_TRUE(table.bind(0x1000, 0, long_eq.name).has_value());
  const EquateSet* stored = table.find_set(long_eq.name);
  ASSERT_NE(stored, nullptr);
  EXPECT_TRUE(table.remove_set(stored->name));
  EXPECT_EQ(table.binding_count(), 0U);
  EXPECT_EQ(table.format_operand(0x1000, 0, 5).value(), "0b101");

  EXPECT_TRUE(table.unbind(0x1000, 0));
  EXPECT_FALSE(table.unbind(0x1000, 0));
  EXPECT_EQ(table.repr_binding_count(), 0U);
  EXPECT_FALSE(table.format_operand(0x1000, 0, 5).has_value());
}

}  // namespace
}  // namespace donkey
