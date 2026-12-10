#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "donkey/ir/ir.h"
#include "donkey/ir/local_names.h"

namespace {

using donkey::IrBlock;
using donkey::IrFunction;
using donkey::IrLocalVariable;
using donkey::IrOperand;
using donkey::IrParameter;
using donkey::IrStatement;
using donkey::UserLocalName;

/// Two parameters, one frame slot at rbp-8, and one statement that touches the slot. The operand
/// already carries a debug name, which a user name must replace.
IrFunction sample_function() {
  IrFunction function;
  IrParameter first;
  first.name = "a0";
  first.abi_register = "rdi";
  IrParameter second;
  second.name = "a1";
  second.abi_register = "rsi";
  function.parameters = {first, second};

  IrLocalVariable slot;
  slot.name = "local_8";
  slot.width = 4;
  slot.offset = -8;
  slot.base_reg = "rbp";
  function.local_variables.push_back(slot);

  IrStatement statement;
  statement.dest = IrOperand::memory_reference("rbp", "", 1, -8, 4);
  statement.dest.name = "dbg_total";
  IrBlock block;
  block.statements.push_back(statement);
  function.blocks.push_back(block);
  return function;
}

}  // namespace

TEST(LocalNames, ParameterAndFrameNamesApplyAndTheOperandsFollow) {
  IrFunction function = sample_function();
  const auto applied = donkey::apply_user_local_names(
      function, {UserLocalName{"arg:0", "count"}, UserLocalName{"frame:rbp:-8", "total"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(applied.value().applied, 2U);
  EXPECT_EQ(applied.value().stale, 0U);
  EXPECT_EQ(function.parameters[0].name, "count");
  EXPECT_EQ(function.parameters[1].name, "a1");
  EXPECT_EQ(function.local_variables[0].name, "total");
  // The debug name on the operand is replaced, because it would otherwise win in the output.
  EXPECT_EQ(function.blocks[0].statements[0].dest.name, "total");
}

TEST(LocalNames, KeysThatNameNothingAreStaleAndTheRestStillApply) {
  IrFunction function = sample_function();
  const auto applied = donkey::apply_user_local_names(
      function, {UserLocalName{"arg:5", "x"}, UserLocalName{"frame:rsp:16", "y"},
                 UserLocalName{"arg:1", "second"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(applied.value().applied, 1U);
  EXPECT_EQ(applied.value().stale, 2U);
  EXPECT_EQ(function.parameters[1].name, "second");
  EXPECT_EQ(function.local_variables[0].name, "local_8");
}

TEST(LocalNames, NothingThatMatchesChangesNothing) {
  IrFunction function = sample_function();
  const IrFunction before = sample_function();
  const auto applied = donkey::apply_user_local_names(function, {UserLocalName{"arg:9", "x"}});
  ASSERT_TRUE(applied.has_value());
  EXPECT_EQ(applied.value().applied, 0U);
  EXPECT_EQ(function.parameters[0].name, before.parameters[0].name);
  EXPECT_EQ(function.blocks[0].statements[0].dest.name, "dbg_total");
}

TEST(LocalNames, AKeywordOrANonIdentifierRefusesTheWholeSet) {
  IrFunction function = sample_function();
  const IrFunction before = sample_function();
  const auto refused = donkey::apply_user_local_names(
      function, {UserLocalName{"arg:0", "ok"}, UserLocalName{"arg:1", "int"}});
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "ir.local_name_invalid");
  EXPECT_EQ(function.parameters[0].name, before.parameters[0].name);

  const auto digit_first = donkey::apply_user_local_names(function, {UserLocalName{"arg:0", "1x"}});
  ASSERT_FALSE(digit_first.has_value());
  EXPECT_EQ(digit_first.diagnostic().code, "ir.local_name_invalid");
}

TEST(LocalNames, AMalformedOrRepeatedKeyIsRefused) {
  for (const char* key : {"arg:", "arg:x", "frame:rbp", "frame:rbp:08", "frame:rbp:-0", "frame::8",
                          "frame:r-p:8", "local:1", "arg:1024"}) {
    IrFunction function = sample_function();
    const auto refused = donkey::apply_user_local_names(function, {UserLocalName{key, "name"}});
    ASSERT_FALSE(refused.has_value()) << key;
    EXPECT_EQ(refused.diagnostic().code, "ir.local_key_invalid") << key;
  }

  IrFunction function = sample_function();
  const auto repeated = donkey::apply_user_local_names(
      function, {UserLocalName{"arg:0", "a"}, UserLocalName{"arg:0", "b"}});
  ASSERT_FALSE(repeated.has_value());
  EXPECT_EQ(repeated.diagnostic().code, "ir.local_name_duplicate");
}

TEST(LocalNames, ANameThatCollidesIsRefusedWithoutChangingTheFunction) {
  // Renaming parameter 0 to the name that parameter 1 keeps collides with it.
  IrFunction function = sample_function();
  const auto collide = donkey::apply_user_local_names(function, {UserLocalName{"arg:0", "a1"}});
  ASSERT_FALSE(collide.has_value());
  EXPECT_EQ(collide.diagnostic().code, "ir.local_name_collision");
  EXPECT_EQ(function.parameters[0].name, "a0");

  // Two new names that are equal collide with each other.
  const auto same = donkey::apply_user_local_names(
      function, {UserLocalName{"arg:0", "shared"}, UserLocalName{"frame:rbp:-8", "shared"}});
  ASSERT_FALSE(same.has_value());
  EXPECT_EQ(same.diagnostic().code, "ir.local_name_collision");
  EXPECT_EQ(function.local_variables[0].name, "local_8");
}

TEST(LocalNames, ANameThatAnotherOperandKeepsIsRefused) {
  // The operand at rbp-8 is renamed, but a second operand at rbp-16 keeps its name, so taking that
  // name for the slot at rbp-8 is a collision.
  IrFunction function = sample_function();
  IrStatement other;
  other.dest = IrOperand::memory_reference("rbp", "", 1, -16, 4);
  other.dest.name = "kept";
  function.blocks[0].statements.push_back(other);
  const auto collide =
      donkey::apply_user_local_names(function, {UserLocalName{"frame:rbp:-8", "kept"}});
  ASSERT_FALSE(collide.has_value());
  EXPECT_EQ(collide.diagnostic().code, "ir.local_name_collision");
}

TEST(LocalNames, AFrameSlotWithoutALocalGetsOneFromItsAccesses) {
  // The decompiler does not recover locals, so the slot an access uses is created with the
  // width of that access, and it is declared like any other local.
  IrFunction function = sample_function();
  function.local_variables.clear();
  const auto applied =
      donkey::apply_user_local_names(function, {UserLocalName{"frame:rbp:-8", "total"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(applied.value().applied, 1U);
  ASSERT_EQ(function.local_variables.size(), 1U);
  EXPECT_EQ(function.local_variables[0].name, "total");
  EXPECT_EQ(function.local_variables[0].width, 4);
  EXPECT_EQ(function.local_variables[0].base_reg, "rbp");
  EXPECT_EQ(function.local_variables[0].offset, -8);
  EXPECT_FALSE(function.local_variables[0].is_parameter);
  EXPECT_EQ(function.blocks[0].statements[0].dest.name, "total");
}

// G12-T3 types: a stored template declares the local with its final name substituted, and the
// printer shows it in the signature and the declaration lines. An untyped local is unchanged.
TEST(LocalTypes, ParameterAndFrameTypesApplyAndPrint) {
  IrFunction function = sample_function();
  const auto applied = donkey::apply_user_local_types(
      function, {donkey::UserLocalType{"arg:0", "char *__donkey_local_type__"},
                 donkey::UserLocalType{"frame:rbp:-8", "int __donkey_local_type__[4]"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(applied.value().applied, 2U);
  EXPECT_EQ(function.parameters[0].user_declaration, "char *a0");
  EXPECT_EQ(function.parameters[1].user_declaration, "");
  EXPECT_EQ(function.local_variables[0].user_declaration, "int local_8[4]");
  // Give the sample a body the verifier accepts, so the printer runs.
  function.name = "sample";
  function.return_width = 8;
  IrStatement assign;
  assign.op = donkey::IrOp::Assign;
  assign.dest = IrOperand::register_ref("rax", 8);
  assign.a = IrOperand::constant_value(1, 8);
  assign.width = 8;
  IrStatement ret;
  ret.op = donkey::IrOp::Return;
  ret.a = IrOperand::register_ref("rax", 8);
  ret.width = 8;
  function.blocks[0].statements = {assign, ret};
  const auto printed = donkey::format_pseudocode(function);
  ASSERT_TRUE(printed.has_value()) << printed.diagnostic().message;
  EXPECT_NE(printed.value().find("char *a0"), std::string::npos);
  EXPECT_NE(printed.value().find("u64 a1"), std::string::npos);
  EXPECT_NE(printed.value().find("int local_8[4];"), std::string::npos);
}

// A type is set for a slot before it has a user name: the declaration substitutes whatever name
// the local finally has, including a fallback name for a slot only an access names.
TEST(LocalTypes, AFrameSlotWithoutALocalGetsOneWithAFallbackName) {
  IrFunction function = sample_function();
  function.local_variables.clear();
  function.blocks[0].statements[0].dest.name.clear();
  const auto applied = donkey::apply_user_local_types(
      function, {donkey::UserLocalType{"frame:rbp:-8", "int *__donkey_local_type__"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  ASSERT_EQ(function.local_variables.size(), 1U);
  EXPECT_EQ(function.local_variables[0].name, "local_8");
  EXPECT_EQ(function.local_variables[0].user_declaration, "int *local_8");
  EXPECT_EQ(function.blocks[0].statements[0].dest.name, "local_8");
}

TEST(LocalTypes, ANameAppliedFirstIsTheNameATypeDeclares) {
  IrFunction function = sample_function();
  ASSERT_TRUE(
      donkey::apply_user_local_names(function, {UserLocalName{"arg:0", "count"}}).has_value());
  const auto applied = donkey::apply_user_local_types(
      function, {donkey::UserLocalType{"arg:0", "char *__donkey_local_type__"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(function.parameters[0].user_declaration, "char *count");
}

TEST(LocalTypes, BadTemplatesKeysAndDuplicatesRefuseTheWholeSet) {
  for (const char* declaration : {"int x", "int __donkey_local_type__ __donkey_local_type__", "",
                                  "int __donkey_local_type__\n"}) {
    IrFunction function = sample_function();
    const auto refused =
        donkey::apply_user_local_types(function, {donkey::UserLocalType{"arg:0", declaration}});
    ASSERT_FALSE(refused.has_value()) << declaration;
    EXPECT_EQ(refused.diagnostic().code, "ir.local_type_invalid") << declaration;
    EXPECT_EQ(function.parameters[0].user_declaration, "");
  }
  {
    IrFunction function = sample_function();
    const auto refused = donkey::apply_user_local_types(
        function, {donkey::UserLocalType{"local:1", "int __donkey_local_type__"}});
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.diagnostic().code, "ir.local_key_invalid");
  }
  {
    IrFunction function = sample_function();
    const auto refused = donkey::apply_user_local_types(
        function, {donkey::UserLocalType{"arg:0", "int __donkey_local_type__"},
                   donkey::UserLocalType{"arg:0", "long __donkey_local_type__"}});
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.diagnostic().code, "ir.local_type_duplicate");
    EXPECT_EQ(function.parameters[0].user_declaration, "");
  }
}

TEST(LocalTypes, KeysThatNameNothingAreStaleAndUsableChecksTheTemplate) {
  IrFunction function = sample_function();
  const auto applied = donkey::apply_user_local_types(
      function, {donkey::UserLocalType{"arg:9", "int __donkey_local_type__"},
                 donkey::UserLocalType{"arg:1", "long __donkey_local_type__"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(applied.value().applied, 1U);
  EXPECT_EQ(applied.value().stale, 1U);
  EXPECT_EQ(function.parameters[1].user_declaration, "long a1");
  EXPECT_FALSE(donkey::user_local_type_usable("int x"));
  EXPECT_TRUE(donkey::user_local_type_usable("int __donkey_local_type__"));
}

TEST(LocalNames, AStaleKeyLeavesANoteAndTheRestApplies) {
  IrFunction function = sample_function();
  const auto applied = donkey::apply_user_local_names(
      function, {UserLocalName{"frame:rsp:16", "gone"}, UserLocalName{"arg:1", "second"}});
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  EXPECT_EQ(applied.value().applied, 1U);
  EXPECT_EQ(applied.value().stale, 1U);
  EXPECT_EQ(function.parameters[1].name, "second");
  EXPECT_EQ(function.local_variables.size(), 1U);
  ASSERT_EQ(function.notes.size(), 1U);
  EXPECT_NE(function.notes[0].find("frame:rsp:16"), std::string::npos);
}
