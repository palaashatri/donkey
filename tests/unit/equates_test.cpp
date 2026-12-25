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

}  // namespace
}  // namespace donkey
