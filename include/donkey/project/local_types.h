#pragma once

// Turning what a user typed for a local's type (G12-T3) into the stored declaration template
// (LocalType::type). Two inputs are accepted, and nothing else is parsed:
//   - the name of a type already in the store (the first type with that name, as
//     `project type apply` chooses), which covers typedefs, arrays and function pointers that
//     were added with `project type add`; and
//   - a declaration snippet: a type specifier with optional pointer stars, as in `char *`,
//     `unsigned long` or `struct point *`, checked by wrapping it in a typedef and giving it to
//     the bounded C declaration parser (parse_c_declarations, G05-T2) against the store.
// A snippet or name that the parser or the store does not know is refused, as is a function
// type, `void`, and an incomplete struct or union used by value. Array and function-pointer
// declarator suffixes are not snippet syntax; they reach a local through a typedef name.

#include <string>
#include <string_view>
#include <vector>

#include "donkey/project/cdecl.h"
#include "donkey/project/project.h"
#include "donkey/project/types.h"

namespace donkey {

/// What resolve_local_type produced: the stored template, and the types the snippet declared
/// (a struct definition in the snippet, say) that the caller stores in the type store with the
/// same transaction that resolves, so the template's names keep resolving. The typedef the
/// snippet was wrapped in is not among them.
struct ResolvedLocalType {
  std::string declaration_template;
  std::vector<TypeDefinition> added;
};

/// Resolves `text` against `known` (the project's type store) under `options`. Errors are
/// `InvalidInput` with a code under `project.local_type_` for a bad shape or an unusable type,
/// or the parser's own `cdecl.` diagnostic for a snippet it refuses.
[[nodiscard]] Result<ResolvedLocalType> resolve_local_type(std::string_view text,
                                                           const TypeTable& known,
                                                           const CDeclarationOptions& options = {});

/// Resolves one type of the store by id, for a surface that chose a row rather than typed a
/// name (G05-T4): the same shape checks and declaration template as resolving its name, but
/// exact when two types share a name. `added` is always empty. An id the store does not hold is
/// refused with `project.local_type_unknown`.
[[nodiscard]] Result<ResolvedLocalType> resolve_local_type_id(TypeId id, const TypeTable& known);

/// The parser options for the images of a project, as `project type add` computes them: the
/// layouts of the one ABI every image follows, or the defaults (LP64, bit-fields refused) when
/// the images follow none or several.
[[nodiscard]] CDeclarationOptions cdecl_options_for_images(const std::vector<ProjectImage>& images);

/// The parser options for one image, by the format, architecture and bits its record carries.
[[nodiscard]] CDeclarationOptions cdecl_options_for_image(std::string_view format,
                                                          std::string_view architecture,
                                                          unsigned bits);

}  // namespace donkey
