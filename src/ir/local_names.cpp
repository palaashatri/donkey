#include "donkey/ir/local_names.h"

#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "registers.h"

namespace donkey {
namespace {

constexpr std::size_t kMaxNameBytes = 128;
constexpr std::uint64_t kMaxArgumentIndex = 1023;
constexpr std::uint64_t kMaxFrameOffset = 1ULL << 40;

const std::set<std::string>& c_keywords() {
  static const std::set<std::string> keywords = {
      "auto",  "bool",     "break",  "case",     "char",   "const",    "continue", "default",
      "do",    "double",   "else",   "enum",     "extern", "false",    "float",    "for",
      "goto",  "if",       "inline", "int",      "long",   "register", "restrict", "return",
      "short", "signed",   "sizeof", "static",   "struct", "switch",   "true",     "typedef",
      "union", "unsigned", "void",   "volatile", "while",  "NULL"};
  return keywords;
}

bool is_c_identifier(const std::string& name) {
  if (name.empty() || name.size() > kMaxNameBytes) {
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

bool is_register_name(const std::string& text) {
  if (text.empty() || text.size() > 16) {
    return false;
  }
  for (const char c : text) {
    const bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    if (!alnum) {
      return false;
    }
  }
  return true;
}

/// Plain decimal digits: no sign, no leading zero, at most 19 digits.
bool parse_digits(const std::string& text, std::uint64_t& value) {
  if (text.empty() || text.size() > 19 || (text.size() > 1 && text[0] == '0')) {
    return false;
  }
  value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    value = value * 10U + static_cast<std::uint64_t>(c - '0');
  }
  return true;
}

/// A parsed key: a parameter index, a frame base register and signed offset, or a register
/// (`base` holds the register name, `is_register` set).
struct Key {
  bool argument = false;
  bool is_register = false;
  std::size_t index = 0;
  std::string base;
  std::int64_t offset = 0;
};

bool parse_key(const std::string& variable, Key& key) {
  if (variable.rfind("arg:", 0) == 0) {
    std::uint64_t index = 0;
    if (!parse_digits(variable.substr(4), index) || index > kMaxArgumentIndex) {
      return false;
    }
    key.argument = true;
    key.index = static_cast<std::size_t>(index);
    return true;
  }
  if (variable.rfind("frame:", 0) == 0) {
    const std::string rest = variable.substr(6);
    const std::size_t colon = rest.find(':');
    if (colon == std::string::npos || !is_register_name(rest.substr(0, colon))) {
      return false;
    }
    std::string digits = rest.substr(colon + 1);
    const bool negative = !digits.empty() && digits[0] == '-';
    if (negative) {
      digits.erase(0, 1);
    }
    std::uint64_t magnitude = 0;
    if (!parse_digits(digits, magnitude) || magnitude > kMaxFrameOffset ||
        (negative && magnitude == 0)) {
      return false;
    }
    key.argument = false;
    key.base = rest.substr(0, colon);
    key.offset =
        negative ? -static_cast<std::int64_t>(magnitude) : static_cast<std::int64_t>(magnitude);
    return true;
  }
  if (variable.rfind("reg:", 0) == 0) {
    // A register name is letters and digits only, so a var_N temporary (its underscore) can
    // never be named this way: its number is allocation order, not an identity.
    const std::string rest = variable.substr(4);
    if (!is_register_name(rest)) {
      return false;
    }
    key.is_register = true;
    key.base = rest;
    return true;
  }
  return false;
}

/// Every register operand of a statement, destination and call arguments included.
template <typename Visit>
void for_each_register_operand(const IrStatement& statement, Visit&& visit) {
  for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
    if (operand->kind == IrOperandKind::Register && !operand->reg.empty()) {
      visit(*operand);
    }
  }
  for (const IrOperand& operand : statement.call_arguments) {
    if (operand.kind == IrOperandKind::Register && !operand.reg.empty()) {
      visit(operand);
    }
  }
}

template <typename Visit>
void for_each_register_operand(IrStatement& statement, Visit&& visit) {
  for (IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
    if (operand->kind == IrOperandKind::Register && !operand->reg.empty()) {
      visit(*operand);
    }
  }
  for (IrOperand& operand : statement.call_arguments) {
    if (operand.kind == IrOperandKind::Register && !operand.reg.empty()) {
      visit(operand);
    }
  }
}

/// Every direct frame memory operand of a statement, destination and call arguments included.
template <typename Visit>
void for_each_memory_operand(const IrStatement& statement, Visit&& visit) {
  for (const IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
    if (operand->kind == IrOperandKind::Memory && operand->index.empty()) {
      visit(*operand);
    }
  }
  for (const IrOperand& operand : statement.call_arguments) {
    if (operand.kind == IrOperandKind::Memory && operand.index.empty()) {
      visit(operand);
    }
  }
}

template <typename Visit>
void for_each_memory_operand(IrStatement& statement, Visit&& visit) {
  for (IrOperand* operand : {&statement.dest, &statement.a, &statement.b, &statement.c}) {
    if (operand->kind == IrOperandKind::Memory && operand->index.empty()) {
      visit(*operand);
    }
  }
  for (IrOperand& operand : statement.call_arguments) {
    if (operand.kind == IrOperandKind::Memory && operand.index.empty()) {
      visit(operand);
    }
  }
}

}  // namespace

bool user_local_name_usable(const std::string& name) noexcept {
  return is_c_identifier(name) && c_keywords().count(name) == 0;
}

Result<LocalNameResult> apply_user_local_names(IrFunction& function,
                                               const std::vector<UserLocalName>& names) {
  // Pass 1: check every name and key before anything changes.
  struct Plan {
    Key key;
    std::string name;
    std::string variable;
  };
  std::vector<Plan> plans;
  std::set<std::string> seen_keys;
  for (const UserLocalName& entry : names) {
    if (!is_c_identifier(entry.name) || c_keywords().count(entry.name) != 0) {
      return make_error<LocalNameResult>(
          Status::InvalidInput, "ir.local_name_invalid",
          "local name '" + entry.name + "' is not a C identifier that is not a keyword");
    }
    Key key;
    if (!parse_key(entry.variable, key)) {
      return make_error<LocalNameResult>(
          Status::InvalidInput, "ir.local_key_invalid",
          "local key '" + entry.variable +
              "' is not arg:<index>, frame:<base>:<offset> or reg:<register>");
    }
    if (!seen_keys.insert(entry.variable).second) {
      return make_error<LocalNameResult>(Status::InvalidInput, "ir.local_name_duplicate",
                                         "local key '" + entry.variable + "' is named twice");
    }
    plans.push_back(Plan{key, entry.name, entry.variable});
  }

  // Pass 2: find the target of each key. A key that names nothing is stale: it is skipped, and
  // the function gets a note for it when the names are applied.
  LocalNameResult result;
  std::map<std::size_t, std::string> parameter_names;
  std::map<std::size_t, std::string> local_names;
  std::map<std::pair<std::string, std::int64_t>, std::string> frame_names;
  std::map<std::string, std::string> register_names;  // register family -> user name
  std::vector<IrLocalVariable> created;
  std::vector<std::string> stale_variables;
  for (const Plan& plan : plans) {
    if (plan.key.argument) {
      if (plan.key.index >= function.parameters.size()) {
        stale_variables.push_back(plan.variable);
        ++result.stale;
        continue;
      }
      parameter_names[plan.key.index] = plan.name;
      ++result.applied;
      continue;
    }
    if (plan.key.is_register) {
      // The register's family: ebx and rbx are one register. Aliases of one family named
      // twice (reg:rbx and reg:ebx) refuse the set, as a repeated key does.
      const std::string family = internal::register_family(plan.key.base);
      if (register_names.count(family) != 0) {
        return make_error<LocalNameResult>(Status::InvalidInput, "ir.local_name_duplicate",
                                           "register '" + family + "' is named twice");
      }
      bool used = false;
      for (const IrBlock& block : function.blocks) {
        for (const IrStatement& statement : block.statements) {
          for_each_register_operand(statement, [&used, &family](const IrOperand& operand) {
            if (internal::register_family(operand.reg) == family) {
              used = true;
            }
          });
        }
      }
      if (!used) {
        stale_variables.push_back(plan.variable);
        ++result.stale;
        continue;
      }
      register_names[family] = plan.name;
      ++result.applied;
      continue;
    }
    std::size_t found = function.local_variables.size();
    for (std::size_t j = 0; j < function.local_variables.size(); ++j) {
      const IrLocalVariable& local = function.local_variables[j];
      if (local.base_reg == plan.key.base && local.offset == plan.key.offset) {
        found = j;
        break;
      }
    }
    if (found != function.local_variables.size()) {
      local_names[found] = plan.name;
      frame_names[{plan.key.base, plan.key.offset}] = plan.name;
      ++result.applied;
      continue;
    }
    // recover_stack_variables does not run on the decompiler's output, so a slot that the function
    // accesses may have no local yet. It becomes one here, with the width of its accesses. A slot
    // that no access uses names nothing.
    std::uint8_t width = 0;
    for (const IrBlock& block : function.blocks) {
      for (const IrStatement& statement : block.statements) {
        for_each_memory_operand(statement, [&](const IrOperand& operand) {
          if (width == 0 && operand.reg == plan.key.base &&
              static_cast<std::int64_t>(operand.constant) == plan.key.offset) {
            width = operand.width != 0 ? operand.width : 4;
          }
        });
      }
    }
    if (width == 0) {
      stale_variables.push_back(plan.variable);
      ++result.stale;
      continue;
    }
    IrLocalVariable local;
    local.name = plan.name;
    local.width = width;
    local.offset = plan.key.offset;
    local.base_reg = plan.key.base;
    created.push_back(std::move(local));
    frame_names[{plan.key.base, plan.key.offset}] = plan.name;
    ++result.applied;
  }
  if (result.applied == 0) {
    // Nothing is renamed, but each stale key is reported in the notes.
    for (const std::string& name : stale_variables) {
      function.add_note("local_key_unknown",
                        "local key '" + name + "' names no local of this function");
    }
    return result;
  }

  // Pass 3: a new name must not equal any name that stays, or any other new name. The names that
  // stay are the unchanged parameters and locals, and the names of frame operands that are not
  // being renamed.
  std::multiset<std::string> applied_names;
  for (const auto& [index, name] : parameter_names) {
    (void)index;
    applied_names.insert(name);
  }
  for (const auto& [index, name] : local_names) {
    (void)index;
    applied_names.insert(name);
  }
  for (const IrLocalVariable& local : created) {
    applied_names.insert(local.name);
  }
  for (const auto& [family, name] : register_names) {
    (void)family;
    applied_names.insert(name);
  }
  std::set<std::string> staying;
  for (std::size_t i = 0; i < function.parameters.size(); ++i) {
    if (parameter_names.count(i) == 0) {
      staying.insert(function.parameters[i].name);
    }
  }
  for (std::size_t j = 0; j < function.local_variables.size(); ++j) {
    if (local_names.count(j) == 0) {
      staying.insert(function.local_variables[j].name);
    }
  }
  for (IrBlock& block : function.blocks) {
    for (IrStatement& statement : block.statements) {
      for_each_memory_operand(statement, [&](const IrOperand& operand) {
        if (operand.name.empty()) {
          return;
        }
        const auto key = std::make_pair(operand.reg, static_cast<std::int64_t>(operand.constant));
        if (frame_names.count(key) == 0) {
          staying.insert(operand.name);
        }
      });
      // A register operand that already carries a display name (a debug name, say) keeps it
      // unless its register is the one being renamed.
      for_each_register_operand(statement, [&staying, &register_names](const IrOperand& operand) {
        if (!operand.name.empty() &&
            register_names.count(internal::register_family(operand.reg)) == 0) {
          staying.insert(operand.name);
        }
      });
    }
  }
  // A call prints its target's name bare (G24-T4), so a local of that name would shadow it.
  for (const auto& entry : function.call_names) {
    staying.insert(entry.second);
  }
  std::set<std::string> distinct(applied_names.begin(), applied_names.end());
  for (const std::string& name : distinct) {
    if (staying.count(name) != 0 || applied_names.count(name) > 1) {
      return make_error<LocalNameResult>(
          Status::InvalidInput, "ir.local_name_collision",
          "local name '" + name + "' is already the name of another local or a called function");
    }
  }

  // Pass 4: apply. The operands of a renamed frame slot take the new name too, because a debug
  // name already on an operand would otherwise win in the printed output.
  for (const auto& [index, name] : parameter_names) {
    function.parameters[index].name = name;
  }
  for (const auto& [index, name] : local_names) {
    function.local_variables[index].name = name;
  }
  for (IrLocalVariable& local : created) {
    function.local_variables.push_back(std::move(local));
  }
  for (const std::string& name : stale_variables) {
    function.add_note("local_key_unknown",
                      "local key '" + name + "' names no local of this function");
  }
  for (IrBlock& block : function.blocks) {
    for (IrStatement& statement : block.statements) {
      for_each_memory_operand(statement, [&](IrOperand& operand) {
        if (operand.name.empty()) {
          return;
        }
        const auto key = std::make_pair(operand.reg, static_cast<std::int64_t>(operand.constant));
        const auto found = frame_names.find(key);
        if (found != frame_names.end()) {
          operand.name = found->second;
        }
      });
    }
  }
  if (!register_names.empty()) {
    for (IrBlock& block : function.blocks) {
      for (IrStatement& statement : block.statements) {
        for_each_register_operand(statement, [&register_names](IrOperand& operand) {
          const auto found = register_names.find(internal::register_family(operand.reg));
          if (found != register_names.end()) {
            operand.name = found->second;
          }
        });
      }
    }
  }
  return result;
}

namespace {

constexpr std::size_t kMaxLocalTypeBytes = 65536;

/// How often `needle` occurs in `text`, counting non-overlapping occurrences.
std::size_t count_occurrences(const std::string& text, std::string_view needle) {
  std::size_t count = 0;
  for (std::size_t at = text.find(needle); at != std::string::npos;
       at = text.find(needle, at + needle.size())) {
    ++count;
  }
  return count;
}

/// The recover_stack_variables fallback name for a literal frame displacement, for a slot that
/// neither a local nor an access names.
std::string fallback_slot_name(std::int64_t offset) {
  char buffer[48];
  if (offset > 0) {
    std::snprintf(buffer, sizeof(buffer), "arg_%llx", static_cast<unsigned long long>(offset));
  } else if (offset < 0) {
    std::snprintf(buffer, sizeof(buffer), "local_%llx", static_cast<unsigned long long>(-offset));
  } else {
    return "saved_fp";
  }
  return buffer;
}

/// `declaration` with kLocalTypeDeclarator replaced by `name` (the caller checked it occurs once).
std::string substitute_declarator(const std::string& declaration, const std::string& name) {
  std::string out = declaration;
  const std::size_t at = out.find(kLocalTypeDeclarator);
  out.replace(at, kLocalTypeDeclarator.size(), name);
  return out;
}

}  // namespace

bool user_local_type_usable(const std::string& declaration) noexcept {
  if (declaration.empty() || declaration.size() > kMaxLocalTypeBytes) {
    return false;
  }
  for (const char c : declaration) {
    const auto byte = static_cast<unsigned char>(c);
    if (byte < 0x20U || byte >= 0x7fU) {
      return false;
    }
  }
  const std::string needle(kLocalTypeDeclarator);
  return count_occurrences(declaration, needle) == 1;
}

Result<LocalNameResult> apply_user_local_types(IrFunction& function,
                                               const std::vector<UserLocalType>& types) {
  // Pass 1: check every declaration and key before anything changes.
  struct Plan {
    Key key;
    std::string declaration;
    std::string variable;
  };
  std::vector<Plan> plans;
  std::set<std::string> seen_keys;
  for (const UserLocalType& entry : types) {
    if (!user_local_type_usable(entry.declaration)) {
      return make_error<LocalNameResult>(Status::InvalidInput, "ir.local_type_invalid",
                                         "local type '" + entry.declaration +
                                             "' is not a declaration around " +
                                             std::string(kLocalTypeDeclarator));
    }
    Key key;
    if (!parse_key(entry.variable, key)) {
      return make_error<LocalNameResult>(
          Status::InvalidInput, "ir.local_key_invalid",
          "local key '" + entry.variable +
              "' is not arg:<index>, frame:<base>:<offset> or reg:<register>");
    }
    if (key.is_register) {
      return make_error<LocalNameResult>(
          Status::InvalidInput, "ir.local_type_unsupported",
          "local key '" + entry.variable +
              "' names a register local, which can be named but not typed yet");
    }
    if (!seen_keys.insert(entry.variable).second) {
      return make_error<LocalNameResult>(Status::InvalidInput, "ir.local_type_duplicate",
                                         "local key '" + entry.variable + "' is typed twice");
    }
    plans.push_back(Plan{key, entry.declaration, entry.variable});
  }

  // Pass 2: find the target of each key. A frame slot with no local yet becomes one (named below)
  // when an access uses it; a key that names nothing is stale.
  LocalNameResult result;
  std::map<std::size_t, std::string> parameter_types;
  std::map<std::size_t, std::string> local_types;
  std::map<std::size_t, std::string> assigned_names;  // existing locals that had no name
  std::vector<IrLocalVariable> created;
  std::map<std::pair<std::string, std::int64_t>, std::string> created_names;
  std::vector<std::string> stale_variables;
  for (const Plan& plan : plans) {
    if (plan.key.argument) {
      if (plan.key.index >= function.parameters.size()) {
        stale_variables.push_back(plan.variable);
        ++result.stale;
        continue;
      }
      parameter_types[plan.key.index] = plan.declaration;
      ++result.applied;
      continue;
    }
    std::size_t found = function.local_variables.size();
    for (std::size_t j = 0; j < function.local_variables.size(); ++j) {
      const IrLocalVariable& local = function.local_variables[j];
      if (local.base_reg == plan.key.base && local.offset == plan.key.offset) {
        found = j;
        break;
      }
    }
    std::uint8_t width = 0;
    std::string access_name;
    for (const IrBlock& block : function.blocks) {
      for (const IrStatement& statement : block.statements) {
        for_each_memory_operand(statement, [&](const IrOperand& operand) {
          if (operand.reg == plan.key.base &&
              static_cast<std::int64_t>(operand.constant) == plan.key.offset) {
            if (width == 0) {
              width = operand.width != 0 ? operand.width : 4;
            }
            if (access_name.empty()) {
              access_name = operand.name;
            }
          }
        });
      }
    }
    if (found != function.local_variables.size()) {
      if (function.local_variables[found].name.empty()) {
        assigned_names[found] =
            !access_name.empty() ? access_name : fallback_slot_name(plan.key.offset);
        created_names[{plan.key.base, plan.key.offset}] = assigned_names[found];
      }
      local_types[found] = plan.declaration;
      ++result.applied;
      continue;
    }
    if (width == 0) {
      stale_variables.push_back(plan.variable);
      ++result.stale;
      continue;
    }
    IrLocalVariable local;
    local.name = !access_name.empty() ? access_name : fallback_slot_name(plan.key.offset);
    local.width = width;
    local.offset = plan.key.offset;
    local.base_reg = plan.key.base;
    // Every created slot is recorded so its accesses are excluded from the staying names in
    // pass 3 and take the slot's name in pass 4, as a user name would leave them.
    created_names[{plan.key.base, plan.key.offset}] = local.name;
    created.push_back(std::move(local));
    // The declaration is substituted in pass 4, once the name above is final.
    local_types[function.local_variables.size() + created.size() - 1] = plan.declaration;
    ++result.applied;
  }
  if (result.applied == 0) {
    for (const std::string& name : stale_variables) {
      function.add_note("local_key_unknown",
                        "local key '" + name + "' names no local of this function");
    }
    return result;
  }

  // Pass 3: a fallback or assigned name must not equal any name that stays, or another new name.
  // Types rename nothing that already has a name, so every existing parameter, local and operand
  // name stays except the operands of slots pass 2 had to name.
  std::multiset<std::string> new_names;
  for (const auto& [index, name] : assigned_names) {
    (void)index;
    new_names.insert(name);
  }
  for (const IrLocalVariable& local : created) {
    new_names.insert(local.name);
  }
  if (!new_names.empty()) {
    std::set<std::string> staying;
    for (const IrParameter& parameter : function.parameters) {
      staying.insert(parameter.name);
    }
    for (const IrLocalVariable& local : function.local_variables) {
      if (!local.name.empty()) {
        staying.insert(local.name);
      }
    }
    for (const IrBlock& block : function.blocks) {
      for (const IrStatement& statement : block.statements) {
        for_each_memory_operand(statement, [&](const IrOperand& operand) {
          if (operand.name.empty()) {
            return;
          }
          const auto key = std::make_pair(operand.reg, static_cast<std::int64_t>(operand.constant));
          if (created_names.count(key) == 0) {
            staying.insert(operand.name);
          }
        });
        // A register the user renamed prints that name too.
        const auto add_register = [&staying](const IrOperand& operand) {
          if (operand.kind == IrOperandKind::Register && !operand.name.empty()) {
            staying.insert(operand.name);
          }
        };
        add_register(statement.dest);
        add_register(statement.a);
        add_register(statement.b);
        add_register(statement.c);
        for (const IrOperand& argument : statement.call_arguments) {
          add_register(argument);
        }
      }
    }
    for (const auto& entry : function.call_names) {
      staying.insert(entry.second);
    }
    const std::set<std::string> distinct(new_names.begin(), new_names.end());
    for (const std::string& name : distinct) {
      if (staying.count(name) != 0 || new_names.count(name) > 1) {
        return make_error<LocalNameResult>(
            Status::InvalidInput, "ir.local_type_collision",
            "local type needs the name '" + name +
                "', which another local or a called function already has");
      }
    }
  }

  // Pass 4: apply. A created or newly named slot's accesses take its name too.
  for (const auto& [index, declaration] : parameter_types) {
    function.parameters[index].user_declaration =
        substitute_declarator(declaration, function.parameters[index].name);
  }
  const std::size_t existing_locals = function.local_variables.size();
  for (const auto& [index, declaration] : local_types) {
    if (index < existing_locals) {
      const auto assigned = assigned_names.find(index);
      const std::string& name = assigned != assigned_names.end()
                                    ? assigned->second
                                    : function.local_variables[index].name;
      if (assigned != assigned_names.end()) {
        function.local_variables[index].name = name;
      }
      function.local_variables[index].user_declaration = substitute_declarator(declaration, name);
    }
  }
  for (IrLocalVariable& local : created) {
    function.local_variables.push_back(local);
  }
  for (std::size_t i = existing_locals; i < function.local_variables.size(); ++i) {
    IrLocalVariable& local = function.local_variables[i];
    const auto typed = local_types.find(i);
    if (typed != local_types.end()) {
      local.user_declaration = substitute_declarator(typed->second, local.name);
    }
  }
  for (const std::string& name : stale_variables) {
    function.add_note("local_key_unknown",
                      "local key '" + name + "' names no local of this function");
  }
  if (!created_names.empty()) {
    for (IrBlock& block : function.blocks) {
      for (IrStatement& statement : block.statements) {
        for_each_memory_operand(statement, [&](IrOperand& operand) {
          const auto key = std::make_pair(operand.reg, static_cast<std::int64_t>(operand.constant));
          const auto found = created_names.find(key);
          if (found != created_names.end()) {
            operand.name = found->second;
          }
        });
      }
    }
  }
  return result;
}

}  // namespace donkey
