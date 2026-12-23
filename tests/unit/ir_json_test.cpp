#include <gtest/gtest.h>

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "donkey/core/json.h"
#include "donkey/core/version.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/ir_json.h"

namespace {

using donkey::IrBlock;
using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrOperand;
using donkey::IrStatement;
using donkey::JsonValue;

IrStatement statement(IrOp op, IrOperand dest, IrOperand a, IrOperand b, std::uint8_t width,
                      std::uint64_t source_address) {
  IrStatement out;
  out.op = op;
  out.dest = std::move(dest);
  out.a = std::move(a);
  out.b = std::move(b);
  out.width = width;
  out.source_address = source_address;
  return out;
}

IrOperand reg(const char* name, std::uint8_t width) {
  return IrOperand::register_ref(name, width);
}

// A tiny valid function at 0x400100 ("_start" in the plan's golden sketch):
// assign a 64-bit constant, add a parameter register, load a frame slot, call
// a same-image helper, return.
IrFunction golden_function() {
  IrFunction function;
  function.address = 0x400100;
  function.name = "_start";
  function.parameters.push_back(donkey::IrParameter{"a0", 8, "rdi", false, "", ""});
  function.return_width = 8;
  function.signature_inferred = true;
  function.local_variables.push_back(donkey::IrLocalVariable{"v0", 4, -4, "rbp", false, ""});
  donkey::IrPointerStruct pointer_struct;
  pointer_struct.parameter = "a0";
  pointer_struct.base_register = "rdi";
  pointer_struct.type_name = "a0_fields";
  pointer_struct.fields.push_back(donkey::IrStructField{0, 4, ""});
  function.pointer_structs.push_back(std::move(pointer_struct));
  function.call_names[0x400109] = "helper";
  function.unresolved_calls.push_back(
      donkey::IrUnresolvedCall{0x400100,
                               0,
                               donkey::IrUnresolvedCall::Kind::Indirect,
                               donkey::IrUnresolvedCall::OperandClass::None,
                               {},
                               0,
                               ""});

  IrOperand slot = IrOperand::memory_reference("rbp", "", 1, -8, 8);
  slot.name = "v0";

  IrStatement call = statement(IrOp::Call, reg("rax", 8), IrOperand::constant_value(0x400109, 8),
                               IrOperand::none(), 8, 0x400109);
  call.call_arguments.push_back(reg("rdi", 8));
  call.signature_inferred = true;

  IrBlock block;
  block.address = 0x400100;
  block.statements.push_back(statement(IrOp::Assign, reg("rax", 8),
                                       IrOperand::constant_value(0xffffffffffffffffULL, 8),
                                       IrOperand::none(), 8, 0x400100));
  block.statements.push_back(
      statement(IrOp::Add, reg("rax", 8), reg("rax", 8), reg("rdi", 8), 8, 0x400104));
  block.statements.push_back(
      statement(IrOp::Load, reg("rcx", 8), slot, IrOperand::none(), 8, 0x400106));
  block.statements.push_back(std::move(call));
  block.statements.push_back(
      statement(IrOp::Return, IrOperand::none(), reg("rax", 8), IrOperand::none(), 8, 0x40010d));
  function.blocks.push_back(std::move(block));
  return function;
}

JsonValue parsed_json(const IrFunction& function) {
  auto json = donkey::ir_to_json(function);
  EXPECT_TRUE(json.has_value()) << (json ? std::string() : json.diagnostic().code);
  if (!json) {
    return JsonValue{};
  }
  auto parsed = donkey::parse_json(json.value());
  EXPECT_TRUE(parsed.has_value()) << json.value();
  return parsed.has_value() ? parsed.value() : JsonValue{};
}

const JsonValue* member_of(const JsonValue& object, const char* key) {
  return object.find(key);
}

std::string string_of(const JsonValue& object, const char* key) {
  const JsonValue* value = object.find(key);
  return value != nullptr && value->is_string() ? value->text : std::string("<missing>");
}

double number_of(const JsonValue& object, const char* key) {
  const JsonValue* value = object.find(key);
  return value != nullptr && value->is_number() ? value->number : -1.0;
}

bool boolean_of(const JsonValue& object, const char* key) {
  const JsonValue* value = object.find(key);
  return value != nullptr && value->is_bool() && value->boolean;
}

}  // namespace

// G31-T3 done-when: the golden sketch, compared field by field (not as one
// brittle string). Op/condition names are the stable `ir_op_name` /
// `ir_condition_name` forms; 64-bit constants are hex strings.
TEST(IrJson, GoldenForTinyFunction) {
  const JsonValue root = parsed_json(golden_function());

  EXPECT_EQ(string_of(root, "schema"), donkey::kIrJsonSchema);
  EXPECT_EQ(string_of(root, "schema"), "donkey.ir.v1");
  EXPECT_EQ(string_of(root, "tool_version"), std::string(donkey::version()));
  EXPECT_EQ(string_of(root, "address"), "0x400100");
  EXPECT_EQ(string_of(root, "name"), "_start");
  EXPECT_FALSE(boolean_of(root, "partial"));
  ASSERT_NE(member_of(root, "notes"), nullptr);
  EXPECT_TRUE(member_of(root, "notes")->items.empty());

  const JsonValue* parameters = member_of(root, "parameters");
  ASSERT_NE(parameters, nullptr);
  ASSERT_EQ(parameters->items.size(), 1U);
  EXPECT_EQ(string_of(parameters->items[0], "name"), "a0");
  EXPECT_EQ(number_of(parameters->items[0], "width"), 8);
  EXPECT_EQ(string_of(parameters->items[0], "abi_register"), "rdi");
  EXPECT_FALSE(boolean_of(parameters->items[0], "floating_point"));
  EXPECT_EQ(string_of(parameters->items[0], "pointee_struct"), "");

  EXPECT_EQ(number_of(root, "return_width"), 8);
  EXPECT_FALSE(boolean_of(root, "return_floating_point"));
  EXPECT_TRUE(boolean_of(root, "signature_inferred"));

  const JsonValue* locals = member_of(root, "locals");
  ASSERT_NE(locals, nullptr);
  ASSERT_EQ(locals->items.size(), 1U);
  EXPECT_EQ(string_of(locals->items[0], "name"), "v0");
  EXPECT_EQ(number_of(locals->items[0], "width"), 4);
  EXPECT_EQ(number_of(locals->items[0], "offset"), -4);
  EXPECT_EQ(string_of(locals->items[0], "base_reg"), "rbp");
  EXPECT_FALSE(boolean_of(locals->items[0], "is_parameter"));

  const JsonValue* structs = member_of(root, "pointer_structs");
  ASSERT_NE(structs, nullptr);
  ASSERT_EQ(structs->items.size(), 1U);
  EXPECT_EQ(string_of(structs->items[0], "parameter"), "a0");
  EXPECT_EQ(string_of(structs->items[0], "base_register"), "rdi");
  EXPECT_EQ(string_of(structs->items[0], "type_name"), "a0_fields");
  EXPECT_FALSE(boolean_of(structs->items[0], "applied"));
  const JsonValue* fields = member_of(structs->items[0], "fields");
  ASSERT_NE(fields, nullptr);
  ASSERT_EQ(fields->items.size(), 1U);
  EXPECT_EQ(number_of(fields->items[0], "offset"), 0);
  EXPECT_EQ(number_of(fields->items[0], "width"), 4);
  EXPECT_EQ(string_of(fields->items[0], "name"), "");

  const JsonValue* call_names = member_of(root, "call_names");
  ASSERT_NE(call_names, nullptr);
  EXPECT_EQ(string_of(*call_names, "0x400109"), "helper");

  const JsonValue* unresolved = member_of(root, "unresolved_calls");
  ASSERT_NE(unresolved, nullptr);
  ASSERT_EQ(unresolved->items.size(), 1U);
  EXPECT_EQ(string_of(unresolved->items[0], "address"), "0x400100");
  EXPECT_EQ(string_of(unresolved->items[0], "target"), "0x0");
  EXPECT_EQ(string_of(unresolved->items[0], "kind"), "indirect");
  EXPECT_EQ(string_of(unresolved->items[0], "name"), "");

  const JsonValue* blocks = member_of(root, "blocks");
  ASSERT_NE(blocks, nullptr);
  ASSERT_EQ(blocks->items.size(), 1U);
  EXPECT_EQ(string_of(blocks->items[0], "address"), "0x400100");
  const JsonValue* statements = member_of(blocks->items[0], "statements");
  ASSERT_NE(statements, nullptr);
  ASSERT_EQ(statements->items.size(), 5U);

  const JsonValue& assign = statements->items[0];
  EXPECT_EQ(string_of(assign, "op"), "assign");
  const JsonValue* dest = member_of(assign, "dest");
  ASSERT_NE(dest, nullptr);
  EXPECT_EQ(string_of(*dest, "kind"), "register");
  EXPECT_EQ(string_of(*dest, "reg"), "rax");
  EXPECT_EQ(number_of(*dest, "width"), 8);
  const JsonValue* constant = member_of(assign, "a");
  ASSERT_NE(constant, nullptr);
  EXPECT_EQ(string_of(*constant, "kind"), "constant");
  EXPECT_EQ(string_of(*constant, "constant"), "0xffffffffffffffff");  // past 2^63, still exact
  EXPECT_EQ(number_of(*constant, "width"), 8);
  EXPECT_EQ(string_of(*member_of(assign, "b"), "kind"), "none");
  EXPECT_EQ(string_of(*member_of(assign, "c"), "kind"), "none");
  EXPECT_EQ(string_of(assign, "condition"), "none");
  EXPECT_EQ(number_of(assign, "width"), 8);
  EXPECT_EQ(string_of(assign, "source_address"), "0x400100");
  EXPECT_EQ(member_of(assign, "text"), nullptr);
  EXPECT_EQ(member_of(assign, "float_model"), nullptr);
  EXPECT_EQ(member_of(assign, "switch_cases"), nullptr);
  EXPECT_EQ(member_of(assign, "call_arguments"), nullptr);
  EXPECT_EQ(member_of(assign, "merged_width"), nullptr);
  EXPECT_EQ(member_of(assign, "writes_flags"), nullptr);
  EXPECT_EQ(member_of(assign, "unreachable"), nullptr);

  const JsonValue& add = statements->items[1];
  EXPECT_EQ(string_of(add, "op"), "add");
  EXPECT_EQ(string_of(*member_of(add, "b"), "kind"), "register");
  EXPECT_EQ(string_of(*member_of(add, "b"), "reg"), "rdi");

  const JsonValue& load = statements->items[2];
  EXPECT_EQ(string_of(load, "op"), "load");
  const JsonValue* memory = member_of(load, "a");
  ASSERT_NE(memory, nullptr);
  EXPECT_EQ(string_of(*memory, "kind"), "memory");
  EXPECT_EQ(string_of(*memory, "reg"), "rbp");
  EXPECT_EQ(string_of(*memory, "index"), "");
  EXPECT_EQ(number_of(*memory, "scale"), 1);
  EXPECT_EQ(number_of(*memory, "displacement"), -8);
  EXPECT_EQ(number_of(*memory, "width"), 8);
  EXPECT_EQ(string_of(*memory, "name"), "v0");

  const JsonValue& call = statements->items[3];
  EXPECT_EQ(string_of(call, "op"), "call");
  EXPECT_EQ(string_of(*member_of(call, "a"), "kind"), "constant");
  EXPECT_EQ(string_of(*member_of(call, "a"), "constant"), "0x400109");
  const JsonValue* arguments = member_of(call, "call_arguments");
  ASSERT_NE(arguments, nullptr);
  ASSERT_EQ(arguments->items.size(), 1U);
  EXPECT_EQ(string_of(arguments->items[0], "kind"), "register");
  EXPECT_EQ(string_of(arguments->items[0], "reg"), "rdi");
  EXPECT_TRUE(boolean_of(call, "signature_inferred"));
  EXPECT_FALSE(boolean_of(call, "no_return"));
  ASSERT_NE(member_of(call, "call_writes"), nullptr);
  EXPECT_TRUE(member_of(call, "call_writes")->items.empty());
  EXPECT_EQ(member_of(call, "call_model"), nullptr);
  EXPECT_EQ(member_of(call, "signature_source"), nullptr);

  EXPECT_EQ(string_of(statements->items[4], "op"), "return");
}

// G31-T3 done-when: every op and operand kind has a stable, unique name, so a
// new op without a name (or a colliding one) fails here rather than silently
// renumbering the schema.
TEST(IrJson, EveryOpHasAStableName) {
  std::set<std::string> op_names;
  for (int value = static_cast<int>(IrOp::Nop); value <= static_cast<int>(IrOp::PackedUnpackHigh);
       ++value) {
    const std::string name = donkey::ir_op_name(static_cast<IrOp>(value));
    ASSERT_FALSE(name.empty());
    ASSERT_NE(name, "unknown");
    EXPECT_TRUE(op_names.insert(name).second) << "duplicate op name: " << name;
  }
  std::set<std::string> kind_names;
  for (int value = static_cast<int>(donkey::IrOperandKind::None);
       value <= static_cast<int>(donkey::IrOperandKind::Block); ++value) {
    const std::string name =
        donkey::ir_operand_kind_name(static_cast<donkey::IrOperandKind>(value));
    ASSERT_FALSE(name.empty());
    ASSERT_NE(name, "unknown");
    EXPECT_TRUE(kind_names.insert(name).second) << "duplicate kind name: " << name;
  }
  std::set<std::string> condition_names;
  for (int value = static_cast<int>(donkey::IrCondition::None);
       value <= static_cast<int>(donkey::IrCondition::NoParity); ++value) {
    const std::string name = donkey::ir_condition_name(static_cast<donkey::IrCondition>(value));
    ASSERT_FALSE(name.empty());
    EXPECT_TRUE(condition_names.insert(name).second) << "duplicate condition name: " << name;
  }
  EXPECT_EQ(std::string(donkey::ir_float_model_name(donkey::IrFloatModel::X86)), "x86");
  EXPECT_EQ(std::string(donkey::ir_float_model_name(donkey::IrFloatModel::AArch64)), "aarch64");
}

// G31-T3 done-when: a Partial function still yields honest IR.
TEST(IrJson, PartialKeepsNotes) {
  IrFunction function = golden_function();
  function.partial = true;
  function.notes = {"one unsupported instruction", "a second reason"};

  const JsonValue root = parsed_json(function);
  EXPECT_TRUE(boolean_of(root, "partial"));
  const JsonValue* notes = member_of(root, "notes");
  ASSERT_NE(notes, nullptr);
  ASSERT_EQ(notes->items.size(), 2U);
  EXPECT_EQ(notes->items[0].text, "one unsupported instruction");
  EXPECT_EQ(notes->items[1].text, "a second reason");
  ASSERT_NE(member_of(root, "blocks"), nullptr);
  EXPECT_FALSE(member_of(root, "blocks")->items.empty());
}

// G31-T3 done-when: a verifier failure emits nothing.
TEST(IrJson, VerifierFailureEmitsNothing) {
  IrFunction function = golden_function();
  function.blocks[0].statements[0].dest = IrOperand::none();  // an assign with no destination
  auto json = donkey::ir_to_json(function);
  EXPECT_FALSE(json.has_value());
  if (!json) {
    EXPECT_EQ(json.diagnostic().code, "ir.malformed_assign");
  }
}

// A name holding invalid UTF-8 bytes is written with U+FFFD, so the JSON is
// always valid UTF-8 (the shared core quoter, as in every RPC response).
TEST(IrJson, InvalidUtf8NameIsReplaced) {
  IrFunction function = golden_function();
  function.name = std::string("bad") + '\xff' + "name";
  const JsonValue root = parsed_json(function);
  EXPECT_EQ(string_of(root, "name"), std::string("bad\xef\xbf\xbdname"));
}

// Conditional fields follow the plan: switch cases only for Switch, text only
// for Unsupported, float_model only for the float ops, call fields only for
// Call, merged_width only when non-zero, writes_flags/unreachable only when
// false/true.
TEST(IrJson, ConditionalFieldsFollowTheOp) {
  IrFunction function;
  function.address = 0x400100;
  function.name = "conds";

  IrStatement switch_stmt = statement(IrOp::Switch, reg("rax", 8), IrOperand::block_ref(1),
                                      IrOperand::none(), 8, 0x400100);
  switch_stmt.switch_cases = {{5, 1}, {0xffffffffffffffffULL, 1}};
  IrBlock first;
  first.address = 0x400100;
  first.statements.push_back(std::move(switch_stmt));

  IrStatement unsupported = statement(IrOp::Unsupported, IrOperand::none(), IrOperand::none(),
                                      IrOperand::none(), 8, 0x400110);
  unsupported.text = "mystery insn";
  IrBlock second;
  second.address = 0x400120;
  second.statements.push_back(std::move(unsupported));
  second.statements.push_back(statement(IrOp::Return, IrOperand::none(), IrOperand::none(),
                                        IrOperand::none(), 8, 0x400114));
  function.blocks = {first, second};

  const JsonValue root = parsed_json(function);
  const JsonValue* blocks = member_of(root, "blocks");
  ASSERT_NE(blocks, nullptr);
  ASSERT_EQ(blocks->items.size(), 2U);
  const JsonValue* first_statements = member_of(blocks->items[0], "statements");
  ASSERT_NE(first_statements, nullptr);
  ASSERT_EQ(first_statements->items.size(), 1U);
  const JsonValue& switch_json = first_statements->items[0];
  EXPECT_EQ(string_of(switch_json, "op"), "switch");
  EXPECT_EQ(string_of(*member_of(switch_json, "a"), "kind"), "block");
  EXPECT_EQ(number_of(*member_of(switch_json, "a"), "block"), 1);
  const JsonValue* cases = member_of(switch_json, "switch_cases");
  ASSERT_NE(cases, nullptr);
  ASSERT_EQ(cases->items.size(), 2U);
  EXPECT_EQ(string_of(cases->items[0], "value"), "0x5");
  EXPECT_EQ(number_of(cases->items[0], "target_block"), 1);
  EXPECT_EQ(string_of(cases->items[1], "value"), "0xffffffffffffffff");
  EXPECT_EQ(member_of(switch_json, "text"), nullptr);

  const JsonValue* second_statements = member_of(blocks->items[1], "statements");
  ASSERT_NE(second_statements, nullptr);
  ASSERT_EQ(second_statements->items.size(), 2U);
  EXPECT_EQ(string_of(second_statements->items[0], "op"), "unsupported");
  EXPECT_EQ(string_of(second_statements->items[0], "text"), "mystery insn");
  EXPECT_EQ(member_of(second_statements->items[0], "switch_cases"), nullptr);
}

TEST(IrJson, FloatAndCallConditionals) {
  IrFunction function;
  function.address = 0x400100;
  function.name = "conds2";
  IrBlock block;
  block.address = 0x400100;

  IrStatement fadd =
      statement(IrOp::FAdd, reg("xmm0", 8), reg("xmm0", 8), reg("xmm1", 8), 8, 0x400100);
  fadd.float_model = donkey::IrFloatModel::AArch64;
  block.statements.push_back(fadd);

  IrStatement assign =
      statement(IrOp::Assign, reg("rax", 8), reg("rdi", 8), IrOperand::none(), 8, 0x400104);
  assign.merged_width = 4;
  assign.writes_flags = false;
  block.statements.push_back(assign);

  IrStatement call =
      statement(IrOp::Call, IrOperand::none(), IrOperand::constant_value(0x400200, 8),
                IrOperand::none(), 8, 0x400108);
  call.no_return = true;
  block.statements.push_back(call);

  IrStatement unreachable =
      statement(IrOp::Return, IrOperand::none(), IrOperand::none(), IrOperand::none(), 8, 0x40010c);
  unreachable.unreachable = true;
  block.statements.push_back(unreachable);
  function.blocks.push_back(std::move(block));

  const JsonValue root = parsed_json(function);
  const JsonValue* blocks = member_of(root, "blocks");
  ASSERT_NE(blocks, nullptr);
  ASSERT_EQ(blocks->items.size(), 1U);
  const JsonValue* statements = member_of(blocks->items[0], "statements");
  ASSERT_NE(statements, nullptr);
  ASSERT_EQ(statements->items.size(), 4U);

  EXPECT_EQ(string_of(statements->items[0], "op"), "f_add");
  EXPECT_EQ(string_of(statements->items[0], "float_model"), "aarch64");
  EXPECT_EQ(member_of(statements->items[0], "call_arguments"), nullptr);

  EXPECT_EQ(number_of(statements->items[1], "merged_width"), 4);
  ASSERT_NE(member_of(statements->items[1], "writes_flags"), nullptr);
  EXPECT_FALSE(boolean_of(statements->items[1], "writes_flags"));
  EXPECT_EQ(member_of(statements->items[1], "float_model"), nullptr);
  EXPECT_EQ(member_of(statements->items[1], "unreachable"), nullptr);

  EXPECT_EQ(string_of(statements->items[2], "op"), "call");
  EXPECT_TRUE(boolean_of(statements->items[2], "no_return"));
  EXPECT_FALSE(boolean_of(statements->items[2], "signature_inferred"));
  EXPECT_EQ(member_of(statements->items[2], "float_model"), nullptr);

  EXPECT_EQ(string_of(statements->items[3], "op"), "return");
  ASSERT_NE(member_of(statements->items[3], "unreachable"), nullptr);
  EXPECT_TRUE(boolean_of(statements->items[3], "unreachable"));
}
