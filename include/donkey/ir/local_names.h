#pragma once

// User names and types for the locals of a recovered function (G12-T3). A name is for display only:
// the registers, statements, types and layouts of the IR do not change. The names are applied after
// the debug names of the same function, so a user name replaces a debug name. A user type is a
// print-only annotation in the same sense: it changes the declaration the printer shows for the
// local, never a statement, a width the evaluator uses, or a verdict of the verifier.

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/core/result.h"
#include "donkey/ir/ir.h"

namespace donkey {

/// A user name for one local. `variable` is "arg:<index>" for the parameter at that index of
/// IrFunction::parameters, "frame:<base register>:<signed offset>" for the local whose base
/// register and offset are those of an IrLocalVariable, or "reg:<register>" for a register-resident
/// local (G12-T3): every operand of that register's family in the function takes the name. The
/// same keys are stored by the project (donkey::LocalName).
struct UserLocalName {
  std::string variable;
  std::string name;
};

struct LocalNameResult {
  /// Parameters, frame slots and registers that were named.
  std::size_t applied = 0;
  /// Keys that name nothing: a parameter index the function does not have, a frame slot that no
  /// access uses, or a register no operand uses. They are skipped, and the function gets a note
  /// for each one.
  std::size_t stale = 0;
};

/// True when `name` is a C identifier of at most 128 bytes that is not a C keyword: the names that
/// apply_user_local_names accepts.
[[nodiscard]] bool user_local_name_usable(const std::string& name) noexcept;

/// Applies `names` to `function`. A frame slot that the function accesses but that has no local
/// yet becomes one, with the width of its accesses, so the decompiler declares it. A `reg:` key
/// names a register, not a recovered variable: every register operand of that register's family
/// (aliases such as ebx for rbx included, and call arguments) takes the name, wherever it stands,
/// and the register still prints its own name where it is part of a memory address. The key is
/// the register alone, like a frame slot's base and offset: it survives re-analysis because the
/// family comes from the machine operands, not from a temporary's number. No key names a
/// `var_N` temporary, whose number is lifter allocation order and so changes when the lifter
/// does. The whole set is refused, and the function is left as it was, when a name is not a C
/// identifier or is a C keyword, when a key is malformed or given twice, or when an applied name
/// equals another parameter or local name of the function. Refusals are `InvalidInput` with a
/// code under `ir.local_name_`.
[[nodiscard]] Result<LocalNameResult> apply_user_local_names(
    IrFunction& function, const std::vector<UserLocalName>& names);

/// The declarator a user local type is written around (G12-T3). A stored type is the whole C
/// declaration of one local with this name where the local's name belongs: `char *` typed by the
/// user is stored as "char *__donkey_local_type__", an array type stored from the type store as
/// "int __donkey_local_type__[4]". Substituting the local's final name gives the declaration the
/// printer shows, so a type may be set before the local it names has a user name. Producing the
/// stored text from what the user typed (a type-store name or a declaration snippet) is the
/// caller's work, through the type store and its C declaration parser; this header only fixes
/// the shape.
inline constexpr std::string_view kLocalTypeDeclarator = "__donkey_local_type__";

/// True when `declaration` has the stored shape above: non-empty, at most 65536 bytes, printable
/// ASCII with no line break, and containing kLocalTypeDeclarator exactly once.
[[nodiscard]] bool user_local_type_usable(const std::string& declaration) noexcept;

/// A user type for one local, keyed as UserLocalName. `declaration` is a stored declaration in
/// the shape user_local_type_usable accepts.
struct UserLocalType {
  std::string variable;
  std::string declaration;
};

/// Applies `types` to `function`, after its user names: each applied local's user_declaration
/// becomes the stored declaration with the local's final name substituted for
/// kLocalTypeDeclarator, which is what the printer shows in the signature or the declaration
/// lines. A frame slot that the function accesses but that has no local yet becomes one, named
/// by an operand that already carries a name or, failing that, by the recover_stack_variables
/// fallback for its offset, and its accesses take that name, as apply_user_local_names leaves
/// them. The whole set is refused, and the function is left as it was, when a declaration is not
/// in the stored shape, when a key is malformed or given twice, or when a fallback name would
/// collide with a name the function keeps. A key that names nothing is stale, noted on the
/// function as for user names. A `reg:` key is refused (`ir.local_type_unsupported`): a register
/// local can be named but has nowhere for a declaration to print yet. Other refusals are
/// `InvalidInput` with a code under `ir.local_type_` (or `ir.local_key_invalid` for a malformed
/// key).
[[nodiscard]] Result<LocalNameResult> apply_user_local_types(
    IrFunction& function, const std::vector<UserLocalType>& types);

}  // namespace donkey
