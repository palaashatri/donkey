#include "donkey/project/local_types.h"

#include <algorithm>
#include <cctype>
#include <optional>

#include "donkey/project/typelib.h"
#include "donkey/project/typelib_apply.h"

namespace donkey {
namespace {

// The declarator the stored template is written around; the same text as kLocalTypeDeclarator
// in donkey/ir/local_names.h (repeated here, as in project.cpp, so the project library does
// not depend on the IR library for a constant).
constexpr std::string_view kDeclarator = "__donkey_local_type__";
constexpr std::size_t kMaxLocalTypeTextBytes = 4096;

std::string_view trimmed(std::string_view text) {
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
    text.remove_prefix(1);
  }
  while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
    text.remove_suffix(1);
  }
  return text;
}

Result<void> unusable(std::string message) {
  return make_void_error(Status::InvalidInput, "project.local_type_invalid", std::move(message));
}

/// The type `id` names through typedefs, or nullptr when the chain leaves the table.
const TypeDefinition* through_typedefs(const TypeTable& table, TypeId id) {
  const TypeDefinition* type = table.find(id);
  std::size_t hops = 0;
  while (type != nullptr && type->kind == TypeKind::Typedef && hops < 1024) {
    type = table.find(type->target);
    ++hops;
  }
  return type;
}

/// Refuses a resolved type no local may have: a function type (a local holding one is a
/// function pointer, typed through a pointer typedef), `void`, and an incomplete struct or
/// union used by value (a pointer to one is fine). `what` names the user's text.
Result<void> check_local_shape(const TypeTable& table, TypeId id, std::string_view what) {
  const TypeDefinition* type = through_typedefs(table, id);
  if (type == nullptr) {
    return unusable("local type '" + std::string(what) + "' does not resolve in the type store");
  }
  if (type->kind == TypeKind::Function) {
    return unusable("local type '" + std::string(what) +
                    "' is a function type; type a pointer to a function instead");
  }
  if (type->kind == TypeKind::Void) {
    return unusable("local type '" + std::string(what) + "' is void");
  }
  if ((type->kind == TypeKind::Struct || type->kind == TypeKind::Union) && !type->complete) {
    return unusable("local type '" + std::string(what) +
                    "' is an incomplete struct or union; type a pointer to it instead");
  }
  return Result<void>();
}

}  // namespace

Result<ResolvedLocalType> resolve_local_type(std::string_view text, const TypeTable& known,
                                             const CDeclarationOptions& options) {
  const std::string_view wanted = trimmed(text);
  if (wanted.empty() || wanted.size() > kMaxLocalTypeTextBytes) {
    return make_error<ResolvedLocalType>(
        Status::InvalidInput, "project.local_type_invalid",
        "a local type is a type-store name or a declaration snippet of at most 4096 bytes");
  }
  if (wanted.find(kDeclarator) != std::string_view::npos) {
    return make_error<ResolvedLocalType>(
        Status::InvalidInput, "project.local_type_invalid",
        "a local type may not mention the reserved declarator " + std::string(kDeclarator));
  }

  // A type already in the store, by name: the first with that name, as `project type apply`
  // chooses. A function type's name lands here and is refused by check_local_shape.
  for (const TypeDefinition& type : known.list()) {
    if (type.name != wanted) {
      continue;
    }
    if (auto shape = check_local_shape(known, type.id, wanted); !shape) {
      return shape.diagnostic();
    }
    ResolvedLocalType resolved;
    resolved.declaration_template = c_declaration(known, type.id, std::string(kDeclarator));
    return resolved;
  }

  // A snippet: wrap it in a typedef and let the bounded parser check it against the store. The
  // typedef's target is the local's type; everything else the snippet declared (a struct
  // definition) is returned for the caller to store.
  const std::string wrapped =
      "typedef " + std::string(wanted) + " " + std::string(kDeclarator) + ";\n";
  auto parsed = parse_c_declarations(wrapped, known, options);
  if (!parsed) {
    return make_error<ResolvedLocalType>(parsed.diagnostic().status, parsed.diagnostic().code,
                                         parsed.diagnostic().message);
  }
  TypeTable merged = known;
  TypeId target{};
  ResolvedLocalType resolved;
  for (const TypeDefinition& definition : parsed.value()) {
    merged.put(definition);
    if (definition.name == kDeclarator) {
      // The wrapper itself is not stored. `typedef void __donkey_local_type__;` declares no
      // typedef (void has no declarator), so the definition named for the declarator is itself
      // the resolved type then, and the shape check below refuses it as void.
      target = definition.kind == TypeKind::Typedef ? definition.target : definition.id;
      continue;
    }
    resolved.added.push_back(definition);
  }
  if (!target.valid()) {
    return make_error<ResolvedLocalType>(
        Status::InvalidInput, "project.local_type_invalid",
        "local type '" + std::string(wanted) + "' did not declare a type");
  }
  if (auto shape = check_local_shape(merged, target, wanted); !shape) {
    return make_error<ResolvedLocalType>(shape.diagnostic().status, shape.diagnostic().code,
                                         shape.diagnostic().message);
  }
  resolved.declaration_template = c_declaration(merged, target, std::string(kDeclarator));
  return resolved;
}

Result<ResolvedLocalType> resolve_local_type_id(TypeId id, const TypeTable& known) {
  const TypeDefinition* type = known.find(id);
  if (type == nullptr) {
    return make_error<ResolvedLocalType>(
        Status::InvalidInput, "project.local_type_unknown",
        "the type store has no type with id " + std::to_string(id.value()));
  }
  if (type->name == kDeclarator) {
    // The template would declare the reserved name twice; the text resolver refuses it too.
    return make_error<ResolvedLocalType>(
        Status::InvalidInput, "project.local_type_invalid",
        "a local type may not be named the reserved declarator " + std::string(kDeclarator));
  }
  const std::string_view what = type->name.empty() ? std::string_view("type") : type->name;
  if (auto shape = check_local_shape(known, id, what); !shape) {
    return shape.diagnostic();
  }
  ResolvedLocalType resolved;
  resolved.declaration_template = c_declaration(known, id, std::string(kDeclarator));
  return resolved;
}

CDeclarationOptions cdecl_options_for_image(std::string_view format, std::string_view architecture,
                                            unsigned bits) {
  const ImageAbi abi = image_abi(format, architecture, bits);
  if (abi.abi.empty()) {
    return {};
  }
  // ELF names no platform; Linux and the BSDs share these layouts. Plain char is unsigned only
  // on AArch64 outside Apple's platforms.
  const std::string platform = abi.platform.empty() ? "linux" : abi.platform;
  return declaration_options(abi.abi, platform, architecture != "aarch64" || platform == "macos");
}

CDeclarationOptions cdecl_options_for_images(const std::vector<ProjectImage>& images) {
  std::optional<ImageAbi> project_abi;
  bool one_abi = !images.empty();
  for (const ProjectImage& image : images) {
    const ImageAbi abi = image_abi(image.format, image.architecture, image.bits);
    if (abi.abi.empty() ||
        (project_abi && (project_abi->abi != abi.abi || project_abi->platform != abi.platform))) {
      one_abi = false;
      break;
    }
    project_abi = abi;
  }
  if (!one_abi || !project_abi) {
    return {};
  }
  const std::string platform = project_abi->platform.empty() ? "linux" : project_abi->platform;
  return declaration_options(project_abi->abi, platform,
                             project_abi->architecture != "aarch64" || platform == "macos");
}

}  // namespace donkey
