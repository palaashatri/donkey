#include "donkey/ir/ir_json.h"

#include <bit>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/json.h"
#include "donkey/core/version.h"

namespace donkey {
namespace {

std::string hex_value(std::uint64_t value) {
  char buffer[24];
  std::snprintf(buffer, sizeof(buffer), "0x%" PRIx64, value);
  return buffer;
}

std::string quoted_hex(std::uint64_t value) {
  return json_quote_utf8(hex_value(value));
}

std::string boolean(bool value) {
  return value ? "true" : "false";
}

std::string join_items(const std::vector<std::string>& items) {
  std::string out = "[";
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }
    out += items[i];
  }
  out += "]";
  return out;
}

std::string operand_json(const IrOperand& operand) {
  const std::string kind = ir_operand_kind_name(operand.kind);
  switch (operand.kind) {
    case IrOperandKind::None:
      return "{\"kind\": " + json_quote_utf8(kind) + "}";
    case IrOperandKind::Constant:
      return "{\"kind\": " + json_quote_utf8(kind) +
             ", \"constant\": " + quoted_hex(operand.constant) +
             ", \"width\": " + std::to_string(operand.width) + "}";
    case IrOperandKind::Register:
      return "{\"kind\": " + json_quote_utf8(kind) + ", \"reg\": " + json_quote_utf8(operand.reg) +
             ", \"width\": " + std::to_string(operand.width) + "}";
    case IrOperandKind::Memory: {
      // The displacement is stored as the bits of the signed value (ir.h);
      // recover it by reinterpreting those bits.
      const std::int64_t displacement = std::bit_cast<std::int64_t>(operand.constant);
      std::string out = "{\"kind\": " + json_quote_utf8(kind) +
                        ", \"reg\": " + json_quote_utf8(operand.reg) +
                        ", \"index\": " + json_quote_utf8(operand.index) +
                        ", \"scale\": " + std::to_string(operand.scale) +
                        ", \"displacement\": " + std::to_string(displacement) +
                        ", \"width\": " + std::to_string(operand.width);
      if (!operand.name.empty()) {
        out += ", \"name\": " + json_quote_utf8(operand.name);
      }
      out += "}";
      return out;
    }
    case IrOperandKind::Block:
      return "{\"kind\": " + json_quote_utf8(kind) +
             ", \"block\": " + std::to_string(operand.block) + "}";
  }
  return "{\"kind\": " + json_quote_utf8(kind) + "}";
}

bool is_float_op(IrOp op) noexcept {
  switch (op) {
    case IrOp::FAdd:
    case IrOp::FSub:
    case IrOp::FMul:
    case IrOp::FDiv:
    case IrOp::FSqrt:
    case IrOp::FNeg:
    case IrOp::FAbs:
    case IrOp::FCompare:
    case IrOp::IntToFloat:
    case IrOp::UIntToFloat:
    case IrOp::FloatToInt:
    case IrOp::FloatExtend:
    case IrOp::FloatTruncate:
    case IrOp::FMulAdd:
    case IrOp::FMulSub:
      return true;
    default:
      return false;
  }
}

std::string statement_json(const IrStatement& statement) {
  std::vector<std::string> fields;
  fields.push_back("\"op\": " + json_quote_utf8(ir_op_name(statement.op)));
  fields.push_back("\"dest\": " + operand_json(statement.dest));
  fields.push_back("\"a\": " + operand_json(statement.a));
  fields.push_back("\"b\": " + operand_json(statement.b));
  fields.push_back("\"c\": " + operand_json(statement.c));
  fields.push_back("\"condition\": " + json_quote_utf8(ir_condition_name(statement.condition)));
  fields.push_back("\"width\": " + std::to_string(statement.width));
  fields.push_back("\"source_address\": " + quoted_hex(statement.source_address));

  // Conditional emission: a field appears only for the op it belongs to (and,
  // for flags and strings, only when it carries information beyond the
  // default). Nothing is invented for an op that does not model it.
  if (statement.merged_width != 0) {
    fields.push_back("\"merged_width\": " + std::to_string(statement.merged_width));
  }
  if (statement.lane_width != 0) {
    fields.push_back("\"lane_width\": " + std::to_string(statement.lane_width));
  }
  if (statement.op == IrOp::Unsupported) {
    fields.push_back("\"text\": " + json_quote_utf8(statement.text));
  }
  if (statement.op == IrOp::Switch) {
    std::vector<std::string> cases;
    for (const IrSwitchCase& switch_case : statement.switch_cases) {
      cases.push_back("{\"value\": " + quoted_hex(switch_case.value) +
                      ", \"target_block\": " + std::to_string(switch_case.target_block) + "}");
    }
    fields.push_back("\"switch_cases\": " + join_items(cases));
  }
  if (is_float_op(statement.op)) {
    fields.push_back("\"float_model\": " +
                     json_quote_utf8(ir_float_model_name(statement.float_model)));
  }
  if (statement.op == IrOp::Call) {
    std::vector<std::string> arguments;
    for (const IrOperand& argument : statement.call_arguments) {
      arguments.push_back(operand_json(argument));
    }
    fields.push_back("\"call_arguments\": " + join_items(arguments));
    fields.push_back("\"signature_inferred\": " + boolean(statement.signature_inferred));
    fields.push_back("\"no_return\": " + boolean(statement.no_return));
    if (!statement.call_model.empty()) {
      fields.push_back("\"call_model\": " + json_quote_utf8(statement.call_model));
    }
    if (!statement.signature_source.empty()) {
      fields.push_back("\"signature_source\": " + json_quote_utf8(statement.signature_source));
    }
    std::vector<std::string> writes;
    for (const std::string& name : statement.call_writes) {
      writes.push_back(json_quote_utf8(name));
    }
    fields.push_back("\"call_writes\": " + join_items(writes));
    if (!statement.virtual_call_name.empty()) {
      fields.push_back("\"virtual_call_name\": " + json_quote_utf8(statement.virtual_call_name));
    }
  }
  if (!statement.writes_flags) {
    fields.push_back("\"writes_flags\": false");
  }
  if (statement.unreachable) {
    fields.push_back("\"unreachable\": true");
  }

  std::string out = "{";
  for (std::size_t i = 0; i < fields.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }
    out += fields[i];
  }
  out += "}";
  return out;
}

}  // namespace

Result<std::string> ir_to_json(const IrFunction& function) {
  auto verified = verify_ir(function);
  if (!verified) {
    return make_error<std::string>(verified.diagnostic().status, verified.diagnostic().code,
                                   verified.diagnostic().message, verified.diagnostic().offset);
  }

  std::vector<std::string> notes;
  for (const std::string& note : function.notes) {
    notes.push_back(json_quote_utf8(note));
  }

  std::vector<std::string> structured_notes;
  std::set<std::string> structured_texts;
  for (const IrNote& note : function.structured_notes) {
    structured_texts.insert(note.text);
    std::string item =
        "{\"code\": " + json_quote_utf8(note.code) + ", \"text\": " + json_quote_utf8(note.text);
    if (note.address.has_value()) {
      item += ", \"address\": " + quoted_hex(*note.address);
    }
    item += "}";
    structured_notes.push_back(std::move(item));
  }
  for (const std::string& note : function.notes) {
    if (!structured_texts.contains(note)) {
      structured_notes.push_back("{\"code\": \"note\", \"text\": " + json_quote_utf8(note) + "}");
    }
  }

  std::vector<std::string> parameters;
  for (const IrParameter& parameter : function.parameters) {
    parameters.push_back("{\"name\": " + json_quote_utf8(parameter.name) +
                         ", \"width\": " + std::to_string(parameter.width) +
                         ", \"abi_register\": " + json_quote_utf8(parameter.abi_register) +
                         ", \"floating_point\": " + boolean(parameter.floating_point) +
                         ", \"pointee_struct\": " + json_quote_utf8(parameter.pointee_struct) +
                         "}");
  }

  std::vector<std::string> locals;
  for (const IrLocalVariable& local : function.local_variables) {
    locals.push_back("{\"name\": " + json_quote_utf8(local.name) + ", \"width\": " +
                     std::to_string(local.width) + ", \"offset\": " + std::to_string(local.offset) +
                     ", \"base_reg\": " + json_quote_utf8(local.base_reg) +
                     ", \"is_parameter\": " + boolean(local.is_parameter) + "}");
  }

  std::vector<std::string> pointer_structs;
  for (const IrPointerStruct& pointer_struct : function.pointer_structs) {
    std::vector<std::string> fields;
    for (const IrStructField& field : pointer_struct.fields) {
      fields.push_back("{\"offset\": " + std::to_string(field.offset) +
                       ", \"width\": " + std::to_string(field.width) +
                       ", \"name\": " + json_quote_utf8(field.name) + "}");
    }
    pointer_structs.push_back(
        "{\"parameter\": " + json_quote_utf8(pointer_struct.parameter) +
        ", \"base_register\": " + json_quote_utf8(pointer_struct.base_register) +
        ", \"type_name\": " + json_quote_utf8(pointer_struct.type_name) + ", \"applied\": " +
        boolean(pointer_struct.applied) + ", \"fields\": " + join_items(fields) + "}");
  }

  std::vector<std::string> call_name_items;
  for (const auto& [address, name] : function.call_names) {
    call_name_items.push_back(quoted_hex(address) + ": " + json_quote_utf8(name));
  }
  std::string call_names = "{";
  for (std::size_t i = 0; i < call_name_items.size(); ++i) {
    if (i != 0) {
      call_names += ", ";
    }
    call_names += call_name_items[i];
  }
  call_names += "}";

  std::vector<std::string> unresolved_calls;
  for (const IrUnresolvedCall& call : function.unresolved_calls) {
    unresolved_calls.push_back(
        "{\"address\": " + quoted_hex(call.address) + ", \"target\": " + quoted_hex(call.target) +
        ", \"kind\": " + json_quote_utf8(unresolved_call_kind_name(call.kind)) +
        ", \"name\": " + json_quote_utf8(call.name) + "}");
  }

  std::vector<std::string> blocks;
  for (const IrBlock& block : function.blocks) {
    std::vector<std::string> statements;
    for (const IrStatement& statement : block.statements) {
      statements.push_back(statement_json(statement));
    }
    blocks.push_back("{\"address\": " + quoted_hex(block.address) +
                     ", \"statements\": " + join_items(statements) + "}");
  }

  return std::string("{\"schema\": ") + json_quote_utf8(kIrJsonSchema) +
         ", \"tool_version\": " + json_quote_utf8(version()) +
         ", \"address\": " + quoted_hex(function.address) +
         ", \"name\": " + json_quote_utf8(function.name) +
         ", \"partial\": " + boolean(function.partial) + ", \"notes\": " + join_items(notes) +
         ", \"structured_notes\": " + join_items(structured_notes) +
         ", \"parameters\": " + join_items(parameters) +
         ", \"return_width\": " + std::to_string(function.return_width) +
         ", \"return_floating_point\": " + boolean(function.return_floating_point) +
         ", \"signature_inferred\": " + boolean(function.signature_inferred) +
         ", \"locals\": " + join_items(locals) +
         ", \"pointer_structs\": " + join_items(pointer_structs) +
         ", \"call_names\": " + call_names +
         ", \"unresolved_calls\": " + join_items(unresolved_calls) +
         ", \"blocks\": " + join_items(blocks) + "}";
}

}  // namespace donkey
