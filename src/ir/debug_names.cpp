#include "donkey/ir/debug_names.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "donkey/ir/stack_delta.h"
#include "registers.h"

namespace donkey {
namespace {

constexpr std::size_t kMaxTypeDepth = 64;

bool is_identifier(const std::string& name) {
  if (name.empty()) {
    return false;
  }
  for (std::size_t i = 0; i < name.size(); ++i) {
    const char c = name[i];
    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    const bool digit = c >= '0' && c <= '9';
    if (!letter && !(digit && i > 0)) {
      return false;
    }
  }
  return true;
}

/// The size and class of a scalar debug type, following typedefs and qualifiers. False
/// for a structure, union, array, function or unknown type.
bool scalar_of(const DebugInfo& info, std::uint64_t type, std::uint8_t& width, bool& floating) {
  for (std::size_t depth = 0; depth < kMaxTypeDepth && type != 0; ++depth) {
    const auto found = info.types.find(type);
    if (found == info.types.end()) {
      return false;
    }
    const DebugType& debug = found->second;
    if (debug.kind == DebugTypeKind::Typedef || debug.kind == DebugTypeKind::Const ||
        debug.kind == DebugTypeKind::Volatile || debug.kind == DebugTypeKind::Restrict) {
      type = debug.target;
      continue;
    }
    if (debug.kind != DebugTypeKind::Base && debug.kind != DebugTypeKind::Pointer &&
        debug.kind != DebugTypeKind::Enum) {
      return false;
    }
    if (debug.byte_size == 0 || debug.byte_size > 16) {
      return false;
    }
    width = static_cast<std::uint8_t>(debug.byte_size);
    floating = debug.kind == DebugTypeKind::Base &&
               (debug.name == "float" || debug.name == "double" || debug.name == "long double");
    return true;
  }
  return false;
}

/// Adds two signed 64-bit integers, returning false instead of overflowing.
bool checked_add_i64(std::int64_t a, std::int64_t b, std::int64_t& out) {
  if ((b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) ||
      (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b)) {
    return false;
  }
  out = a + b;
  return true;
}

/// Whether `name` is what some call of `function` prints for its target.
bool names_a_call(const IrFunction& function, const std::string& name) {
  for (const auto& entry : function.call_names) {
    if (entry.second == name) {
      return true;
    }
  }
  return false;
}

}  // namespace

Result<bool> apply_debug_stack_names(IrFunction& function, const DebugFunction& debug,
                                     const DebugInfo& info, Architecture architecture) {
  // The frame slots that can be named: one scalar slot per CFA offset, with an identifier
  // name. An offset held by two slots, or by a slot that is not a scalar, names nothing.
  struct Slot {
    std::string name;
    std::uint8_t width = 0;
    bool usable = false;
  };
  std::map<std::int64_t, Slot> slots;
  std::map<std::int64_t, std::size_t> occurrences;
  for (const DebugStackSlot& slot : debug.stack_slots) {
    ++occurrences[slot.cfa_offset];
    Slot& entry = slots[slot.cfa_offset];
    std::uint8_t width = 0;
    bool floating = false;
    // A slot named like a called function would read as that function where a call prints it
    // bare (G24-T4): it keeps its frame name.
    entry.usable = is_identifier(slot.name) && !names_a_call(function, slot.name) &&
                   scalar_of(info, slot.type, width, floating);
    entry.name = slot.name;
    entry.width = width;
  }

  // The stack pointer's and frame pointer's offsets at every statement (G24-T6). A slot's CFA
  // offset is its distance from the CFA, which is the entry stack pointer plus the return
  // address the call pushed (none on AArch64). Unlike a linear scan over the statements, the
  // dataflow follows each path, so a branch that changes the stack pointer on one side only is
  // unknown at the join instead of being added to everything after it.
  const StackDeltas deltas = stack_deltas(function, architecture);
  const auto cfa_base = -static_cast<std::int64_t>(deltas.return_address_size);
  const std::string stack_family = architecture == Architecture::AArch64 ? "sp" : "rsp";
  const std::string frame_family = architecture == Architecture::AArch64 ? "x29" : "rbp";

  bool named = false;
  for (std::size_t block = 0; block < function.blocks.size(); ++block) {
    IrBlock& body = function.blocks[block];
    for (std::size_t index = 0; index < body.statements.size(); ++index) {
      IrStatement& statement = body.statements[index];
      const StackDelta* delta = deltas.statement(static_cast<std::uint32_t>(block), index);
      if (delta == nullptr) {
        continue;
      }
      const auto name_operand = [&](IrOperand& operand) {
        if (operand.kind != IrOperandKind::Memory || operand.reg.empty() ||
            !operand.index.empty()) {
          return;
        }
        const std::string family = internal::register_family(operand.reg);
        std::optional<std::int64_t> base;
        if (family == stack_family) {
          base = delta->before;
        } else if (family == frame_family && block < deltas.frame_pointer.size() &&
                   index < deltas.frame_pointer[block].size()) {
          base = deltas.frame_pointer[block][index];
        } else {
          return;
        }
        if (!base.has_value()) {
          return;
        }
        const auto displacement = static_cast<std::int64_t>(operand.constant);
        std::int64_t offset_from_entry = 0;
        std::int64_t cfa_offset = 0;
        if (!checked_add_i64(cfa_base, *base, offset_from_entry) ||
            !checked_add_i64(offset_from_entry, displacement, cfa_offset)) {
          return;
        }
        const auto found = slots.find(cfa_offset);
        if (found == slots.end() || !found->second.usable || occurrences[cfa_offset] != 1 ||
            found->second.width != operand.width) {
          return;
        }
        operand.name = found->second.name;
        named = true;
      };
      for (IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        name_operand(*operand);
      }
      for (IrOperand& argument : statement.call_arguments) {
        name_operand(argument);
      }
    }
  }
  return named;
}

Result<bool> apply_debug_parameter_names(IrFunction& function, const DebugFunction& debug,
                                         const DebugInfo& info) {
  const auto refuse = [&function](const char* code, std::string message) {
    return make_error<bool>(Status::InvalidInput, code, std::move(message), function.address);
  };

  if (debug.parameters.size() != function.parameters.size()) {
    return refuse("ir.debug_names_arity", "the debug information has " +
                                              std::to_string(debug.parameters.size()) +
                                              " parameters and the function has " +
                                              std::to_string(function.parameters.size()));
  }

  std::vector<std::string> names;
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    const DebugParameter& parameter = debug.parameters[i];
    const IrParameter& inferred = function.parameters[i];
    const std::string where = "parameter " + std::to_string(i);

    std::uint8_t width = 0;
    bool floating = false;
    if (!scalar_of(info, parameter.type, width, floating)) {
      return refuse("ir.debug_names_type",
                    where + " ('" + parameter.name +
                        "') is not a scalar, so it cannot be matched to a register");
    }
    if (width != inferred.width || floating != inferred.floating_point) {
      return refuse("ir.debug_names_type", where + " is " + std::to_string(width) +
                                               " bytes in the debug information, " +
                                               "but the function reads it in " +
                                               std::to_string(inferred.width) + " bytes");
    }
    if (!is_identifier(parameter.name)) {
      return refuse("ir.debug_names_name", "'" + parameter.name + "' is not a C identifier");
    }
    if (std::find(names.begin(), names.end(), parameter.name) != names.end()) {
      return refuse("ir.debug_names_name",
                    "the name '" + parameter.name + "' is used by two parameters");
    }
    if (names_a_call(function, parameter.name)) {
      // A call prints its target bare (G24-T4): a parameter of that name would read as the callee.
      return refuse("ir.debug_names_name",
                    "the name '" + parameter.name + "' is the name of a called function");
    }
    names.push_back(parameter.name);
  }

  // Everything checks out. Pointer structures refer to parameters by name, so they follow.
  std::vector<std::string> inferred_names;
  for (const IrParameter& parameter : function.parameters) {
    inferred_names.push_back(parameter.name);
  }
  for (IrPointerStruct& recovered : function.pointer_structs) {
    const auto index = std::find(inferred_names.begin(), inferred_names.end(), recovered.parameter);
    if (index != inferred_names.end()) {
      recovered.parameter = names[static_cast<std::size_t>(index - inferred_names.begin())];
    }
  }
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    function.parameters[i].name = names[i];
  }
  function.add_note("debug_param_names", "parameter names come from the debug information");
  return true;
}

}  // namespace donkey
