#include "donkey/ir/prototype.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "ir_internal.h"
#include "registers.h"

namespace donkey {
namespace {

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

/// The member of `layout` that starts at `offset`, or null when there is none.
const IrTypeField* member_at(const IrTypeLayout& layout, std::int64_t offset) {
  if (offset < 0) {
    return nullptr;
  }
  for (const IrTypeField& member : layout.fields) {
    if (member.offset == static_cast<std::uint64_t>(offset)) {
      return &member;
    }
  }
  return nullptr;
}

std::string hex(std::uint64_t value) {
  char buffer[24];
  std::snprintf(buffer, sizeof(buffer), "0x%llx", static_cast<unsigned long long>(value));
  return buffer;
}

/// How a member prints: its name, or the inferred `f_<offset>` when it has none.
std::string member_text(const IrTypeField& member) {
  return member.name.empty() ? "f_" + hex(member.offset) : member.name;
}

// ---- Type flow (G05-T3 step 3) ----
//
// After a prototype is applied, its types flow forward through copies and loads. At each
// point a register either provably holds a typed pointer on every path (a must fact) or it
// does not. A memory access through such a register at a member's offset and width is named
// `p->member`; a load of a pointer member gives the loaded register the pointee's type. Only
// operand names change: the facts never change an operation, a register or a width.

/// What a register holds at a point: the structure it points to and how the pointer prints
/// ("p", "p->next").
struct TypeFact {
  const IrTypeLayout* layout = nullptr;
  std::string name;

  bool operator==(const TypeFact& other) const {
    return layout == other.layout && name == other.name;
  }
};

/// A frame slot a memory operand names exactly: the base register family, the displacement and
/// the width.
struct SlotKey {
  std::string base;
  std::uint64_t offset = 0;
  std::uint8_t width = 0;

  bool operator<(const SlotKey& other) const {
    if (base != other.base) {
      return base < other.base;
    }
    if (offset != other.offset) {
      return offset < other.offset;
    }
    return width < other.width;
  }
  bool operator==(const SlotKey& other) const {
    return base == other.base && offset == other.offset && width == other.width;
  }
};

/// The slot a memory operand names, when it is a plain frame access.
std::optional<SlotKey> slot_of(const IrOperand& operand) {
  if (operand.kind != IrOperandKind::Memory || operand.reg.empty() || !operand.index.empty() ||
      operand.width == 0) {
    return std::nullopt;
  }
  return SlotKey{internal::register_family(operand.reg), operand.constant, operand.width};
}

/// The facts of one point: what each register family holds, and what each frame slot holds. A
/// slot is a copy, so a later write to the register a value was stored from does not change it.
struct TypeFacts {
  std::map<std::string, TypeFact> registers;
  std::map<SlotKey, TypeFact> slots;

  bool operator==(const TypeFacts& other) const {
    return registers == other.registers && slots == other.slots;
  }
};

const TypeFact* fact_of(const TypeFacts& facts, const std::string& register_name) {
  if (register_name.empty()) {
    return nullptr;
  }
  const auto found = facts.registers.find(internal::register_family(register_name));
  return found == facts.registers.end() ? nullptr : &found->second;
}

/// Whether a write to `written` may change any byte of `slot`. The write is known not to overlap
/// only when both name the same base with no index, and their byte ranges are apart.
bool may_overlap(const IrOperand& written, const SlotKey& slot) {
  if (!written.index.empty() || written.reg.empty() || written.width == 0 ||
      internal::register_family(written.reg) != slot.base) {
    return true;
  }
  const auto start_written = static_cast<std::int64_t>(written.constant);
  const auto start_slot = static_cast<std::int64_t>(slot.offset);
  constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
  if (start_written > kMax - static_cast<std::int64_t>(written.width) ||
      start_slot > kMax - static_cast<std::int64_t>(slot.width)) {
    return true;
  }
  if (start_written >= start_slot) {
    return static_cast<std::uint64_t>(start_written) - static_cast<std::uint64_t>(start_slot) <
           static_cast<std::uint64_t>(slot.width);
  }
  return static_cast<std::uint64_t>(start_slot) - static_cast<std::uint64_t>(start_written) <
         static_cast<std::uint64_t>(written.width);
}

/// The member a memory operand accesses through `fact`, or null when the operand is no plain
/// constant-offset access of a width the layout has at that offset.
const IrTypeField* accessed_member(const IrOperand& operand, const TypeFact& fact) {
  if (operand.kind != IrOperandKind::Memory || !operand.index.empty() || operand.width == 0) {
    return nullptr;
  }
  const IrTypeField* member = member_at(*fact.layout, static_cast<std::int64_t>(operand.constant));
  if (member == nullptr || member->width != operand.width) {
    return nullptr;
  }
  return member;
}

/// Names the memory operands of `statement` that provably access a member of a typed value.
void name_memory_operands(IrStatement& statement, const TypeFacts& facts) {
  auto name = [&facts](IrOperand& operand) {
    if (!operand.name.empty()) {
      return;  // a debug or frame name is already how the operand prints
    }
    const TypeFact* fact = fact_of(facts, operand.reg);
    if (fact == nullptr) {
      return;
    }
    const IrTypeField* member = accessed_member(operand, *fact);
    if (member == nullptr) {
      return;
    }
    operand.name = fact->name + "->" + member_text(*member);
  };
  if (statement.op != IrOp::Lea) {
    name(statement.a);  // a Lea computes an address; it does not access memory
  }
  name(statement.b);
  name(statement.c);
  name(statement.dest);
  for (IrOperand& argument : statement.call_arguments) {
    name(argument);
  }
}

/// The facts after `statement`, given the facts before it.
TypeFacts transfer(const IrStatement& statement, TypeFacts facts) {
  // The value the statement produces, computed before its destination is overwritten.
  std::optional<TypeFact> produced;
  if ((statement.op == IrOp::Assign || statement.op == IrOp::Load) &&
      statement.dest.kind == IrOperandKind::Register && statement.dest.width == 8 &&
      statement.a.kind == IrOperandKind::Memory && statement.a.width == 8 &&
      statement.a.index.empty() && statement.width == 8) {
    if (const TypeFact* base = fact_of(facts, statement.a.reg)) {
      if (const IrTypeField* member = accessed_member(statement.a, *base);
          member != nullptr && member->pointee) {
        produced = TypeFact{member->pointee.get(), base->name + "->" + member_text(*member)};
      }
    }
    if (!produced) {
      // A full-width reload of a slot that holds a typed value is that value. The slot keeps a
      // copy, so this holds even when the register the value came from has been written since:
      // an unoptimised AArch64 build reloads a spilled parameter into x0 and then overwrites x0
      // with each member it reads (G05-T3).
      if (const std::optional<SlotKey> slot = slot_of(statement.a)) {
        if (const auto found = facts.slots.find(*slot); found != facts.slots.end()) {
          produced = found->second;
        }
      }
    }
  } else if (statement.op == IrOp::Assign && statement.dest.kind == IrOperandKind::Register &&
             statement.dest.width == 8 && statement.a.kind == IrOperandKind::Register &&
             statement.a.width == 8) {
    if (const TypeFact* source = fact_of(facts, statement.a.reg)) {
      produced = *source;
    }
  }
  if (statement.op == IrOp::Call || statement.op == IrOp::Unsupported) {
    return TypeFacts{};  // the callee or the unknown statement may write any register or slot
  }
  // The memory a statement writes and the value it writes there: a store's operands, or the
  // destination and source of a memory assignment.
  const IrOperand* written = nullptr;
  const IrOperand* stored = nullptr;
  if (statement.op == IrOp::Store) {
    written = &statement.a;
    stored = &statement.b;
  } else if (statement.op == IrOp::Assign && statement.dest.kind == IrOperandKind::Memory) {
    written = &statement.dest;
    stored = &statement.a;
  }
  // A write to memory may change any slot it overlaps.
  if (written != nullptr) {
    for (auto it = facts.slots.begin(); it != facts.slots.end();) {
      it = may_overlap(*written, it->first) ? facts.slots.erase(it) : std::next(it);
    }
  }
  if (statement.dest.kind == IrOperandKind::Register && !statement.dest.reg.empty()) {
    const std::string written_register = internal::register_family(statement.dest.reg);
    facts.registers.erase(written_register);
    // A slot's address is computed from its base register: a write to it ends those slots.
    for (auto it = facts.slots.begin(); it != facts.slots.end();) {
      it = it->first.base == written_register ? facts.slots.erase(it) : std::next(it);
    }
  }
  if (produced) {
    facts.registers[internal::register_family(statement.dest.reg)] = *produced;
  }
  // A store of a typed 8-byte register gives the slot a copy of that value.
  if (written != nullptr && written->kind == IrOperandKind::Memory && written->width == 8 &&
      stored->kind == IrOperandKind::Register && stored->width == 8 && !stored->reg.empty()) {
    if (const TypeFact* value = fact_of(facts, stored->reg)) {
      if (const std::optional<SlotKey> slot = slot_of(*written)) {
        facts.slots[*slot] = *value;
      }
    }
  }
  return facts;
}

/// The intersection of two facts at a join: a fact survives only when both sides agree.
/// No value means every fact may hold (top), so it constrains nothing.
std::optional<TypeFacts> meet(const std::optional<TypeFacts>& a,
                              const std::optional<TypeFacts>& b) {
  if (!a) {
    return b;
  }
  if (!b) {
    return a;
  }
  TypeFacts out;
  for (const auto& [key, fact] : a->registers) {
    const auto found = b->registers.find(key);
    if (found != b->registers.end() && found->second == fact) {
      out.registers.emplace(key, fact);
    }
  }
  for (const auto& [key, fact] : a->slots) {
    const auto found = b->slots.find(key);
    if (found != b->slots.end() && found->second == fact) {
      out.slots.emplace(key, fact);
    }
  }
  return out;
}

/// The facts at the entry: each pointer parameter is that structure, under its final name.
TypeFacts entry_facts(const IrFunction& function, const std::vector<std::string>& names,
                      const IrPrototype& prototype) {
  TypeFacts facts;
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    const IrPrototypeParameter& declared = prototype.parameters[i];
    if (!declared.pointee || function.parameters[i].abi_register.empty()) {
      continue;
    }
    facts.registers[internal::register_family(function.parameters[i].abi_register)] =
        TypeFact{&*declared.pointee, names[i]};
  }
  return facts;
}

/// Runs the type flow over the blocks of `function` and names the member accesses. The fixed
/// point is a must analysis (the meet is intersection), so a fact holds at a point only when
/// every path to it agrees. It runs after the prototype has been applied; nothing here
/// changes what a statement computes.
void name_followed_members(IrFunction& function, const std::vector<std::string>& names,
                           const IrPrototype& prototype) {
  if (function.blocks.empty()) {
    return;
  }
  const detail::Graph graph = detail::build_graph(function);
  if (!graph.valid) {
    return;
  }
  const std::size_t count = function.blocks.size();
  std::vector<std::optional<TypeFacts>> in(count);   // no value: top
  std::vector<std::optional<TypeFacts>> out(count);  // no value: top
  in[0] = entry_facts(function, names, prototype);

  std::vector<std::size_t> worklist = {0};
  std::vector<unsigned char> queued(count, 0);
  std::vector<unsigned char> seen(count, 0);
  if (!queued.empty()) {
    queued[0] = 1;
  }
  while (!worklist.empty()) {
    const std::size_t block = worklist.back();
    worklist.pop_back();
    queued[block] = 0;

    std::optional<TypeFacts> next;
    if (block == 0) {
      next = in[0];  // the entry's own facts always hold
    }
    for (const std::size_t previous : graph.predecessors[block]) {
      next = meet(next, out[previous]);
    }
    const bool entered = seen[block] != 0;
    seen[block] = 1;
    if (entered && next == in[block]) {
      continue;
    }
    in[block] = next;
    std::optional<TypeFacts> next_out;
    if (next) {
      TypeFacts facts = *next;
      for (const IrStatement& statement : function.blocks[block].statements) {
        facts = transfer(statement, std::move(facts));
      }
      next_out = std::move(facts);
    }
    if (entered && next_out == out[block]) {
      continue;
    }
    out[block] = std::move(next_out);
    for (const std::size_t successor : graph.successors[block]) {
      if (queued[successor] == 0) {
        queued[successor] = 1;
        worklist.push_back(successor);
      }
    }
  }

  for (std::size_t block = 0; block < count; ++block) {
    if (!in[block]) {
      continue;  // unreachable: no fact holds there
    }
    TypeFacts facts = *in[block];
    for (IrStatement& statement : function.blocks[block].statements) {
      name_memory_operands(statement, facts);
      facts = transfer(statement, std::move(facts));
    }
  }
}

}  // namespace

Result<bool> apply_prototype(IrFunction& function, const IrPrototype& prototype) {
  const auto refuse = [&function](const char* code, std::string message) {
    return make_error<bool>(Status::InvalidInput, code, std::move(message), function.address);
  };

  if (prototype.parameters.size() != function.parameters.size()) {
    return refuse("ir.prototype_arity", "the prototype has " +
                                            std::to_string(prototype.parameters.size()) +
                                            " parameters and the function has " +
                                            std::to_string(function.parameters.size()));
  }
  if (prototype.return_width != function.return_width ||
      (prototype.return_width != 0 &&
       prototype.return_floating_point != function.return_floating_point)) {
    return refuse("ir.prototype_return",
                  "the prototype's return value does not match the value the function returns");
  }

  // Pointer structures are matched by the parameter names the function has now,
  // before any renaming.
  std::vector<std::string> names;
  std::vector<std::ptrdiff_t> recovered_index(function.parameters.size(), -1);
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    const IrParameter& inferred = function.parameters[i];
    const IrPrototypeParameter& declared = prototype.parameters[i];
    const std::string where = "parameter " + std::to_string(i) + " ('" + inferred.name + "')";

    if (declared.width != inferred.width || declared.floating_point != inferred.floating_point) {
      return refuse(
          "ir.prototype_parameter",
          where + " has a different width or class from the function's inferred parameter");
    }
    if (declared.pointee && declared.width != 8) {
      return refuse("ir.prototype_parameter",
                    where + " points to a structure, so it must be 8 bytes wide");
    }
    const std::string final_name = declared.name.empty() ? inferred.name : declared.name;
    if (!is_identifier(final_name)) {
      return refuse("ir.prototype_name", "'" + final_name + "' is not a C identifier");
    }
    if (std::find(names.begin(), names.end(), final_name) != names.end()) {
      return refuse("ir.prototype_name", "the name '" + final_name + "' is used by two parameters");
    }
    names.push_back(final_name);

    for (std::size_t p = 0; p < function.pointer_structs.size(); ++p) {
      if (function.pointer_structs[p].parameter == inferred.name) {
        recovered_index[i] = static_cast<std::ptrdiff_t>(p);
      }
    }
    if (!declared.pointee) {
      continue;  // not a pointer to a named structure: a recovered layout keeps its name
    }
    if (!inferred.pointee_struct.empty() && inferred.pointee_struct != declared.pointee->name) {
      return refuse("ir.prototype_conflict",
                    where + " already has type struct " + inferred.pointee_struct);
    }
    if (recovered_index[i] < 0) {
      continue;  // the function never accesses the structure; only the type is applied
    }
    // Every access the function makes through this parameter must be a scalar member
    // of the named structure, at the same offset and of the same width.
    for (const IrStructField& access :
         function.pointer_structs[static_cast<std::size_t>(recovered_index[i])].fields) {
      const IrTypeField* member = member_at(*declared.pointee, access.offset);
      if (member == nullptr) {
        return refuse("ir.prototype_field", where + " is read at offset " +
                                                hex(static_cast<std::uint64_t>(access.offset)) +
                                                ", which is not a member of struct " +
                                                declared.pointee->name);
      }
      if (member->width != access.width) {
        return refuse("ir.prototype_field",
                      "member '" + member->name + "' of struct " + declared.pointee->name + " is " +
                          std::to_string(member->width) + " bytes, but the function reads " +
                          std::to_string(access.width) + " bytes at that offset");
      }
    }
  }

  // Everything checks out: now change the function. Statements are not touched.
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    IrParameter& parameter = function.parameters[i];
    const IrPrototypeParameter& declared = prototype.parameters[i];
    parameter.name = names[i];
    if (declared.pointee) {
      parameter.pointee_struct = declared.pointee->name;
    }
    if (recovered_index[i] < 0) {
      continue;
    }
    IrPointerStruct& recovered =
        function.pointer_structs[static_cast<std::size_t>(recovered_index[i])];
    recovered.parameter = parameter.name;
    if (!declared.pointee) {
      continue;
    }
    recovered.type_name = declared.pointee->name;
    recovered.applied = true;
    for (IrStructField& field : recovered.fields) {
      if (const IrTypeField* member = member_at(*declared.pointee, field.offset)) {
        field.name = member->name;
      }
    }
  }
  name_followed_members(function, names, prototype);
  if (!prototype.name.empty()) {
    function.add_note(
        "applied_prototype",
        "parameter and return types come from the applied prototype " + prototype.name);
  }
  return true;
}

}  // namespace donkey
