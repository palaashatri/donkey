#include "donkey/project/types.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/pdb.h"

namespace donkey {
namespace {

/// Deepest chain of types that layout follows, and the most a valid type may
/// contain by value. Matches the nesting limit of the declaration parser.
constexpr int kMaxNesting = 64;

template <typename T>
Result<T> fail(std::string code, std::string message) {
  return make_error<T>(Status::InvalidInput, std::move(code), std::move(message));
}

std::string describe(TypeId id, const TypeDefinition* definition) {
  if (definition != nullptr && !definition->name.empty()) {
    return "'" + definition->name + "'";
  }
  return "type #" + std::to_string(id.value());
}

bool valid_integer_size(std::uint64_t size) {
  return size == 1 || size == 2 || size == 4 || size == 8 || size == 16;
}

bool valid_float_size(std::uint64_t size) {
  return size == 4 || size == 8 || size == 16;
}

bool valid_enum_size(std::uint64_t size) {
  return size == 1 || size == 2 || size == 4 || size == 8;
}

bool valid_pointer_size(std::uint64_t size) {
  return size == 4 || size == 8;
}

std::uint64_t round_up(std::uint64_t value, std::uint64_t alignment) {
  return (value + alignment - 1) / alignment * alignment;
}

struct Layout {
  std::uint64_t size = 0;
  std::uint64_t alignment = 1;
};

/// The layout of an integer, float, enum or pointer: its size, and an alignment that is the size
/// unless the table gives a smaller one. A stored alignment must be a power of two no larger than
/// the size, so a scalar can be aligned less than its size but never more.
Result<Layout> scalar_layout(const TypeDefinition& definition, const std::string& name) {
  const std::uint64_t alignment =
      definition.alignment == 0 ? definition.size : definition.alignment;
  if (alignment == 0 || (alignment & (alignment - 1)) != 0 || alignment > definition.size) {
    return fail<Layout>("type.bad_alignment",
                        name + " is aligned to " + std::to_string(alignment) +
                            " bytes; a scalar of " + std::to_string(definition.size) +
                            " bytes is aligned to a power of two no larger than its size");
  }
  return Layout{definition.size, alignment};
}

/// The array of unknown bound that `id` names, directly or through typedefs; null when it names
/// none. Such an array has no size of its own: a struct may end with one (a flexible array member),
/// and anywhere else its layout is refused.
const TypeDefinition* unbounded_array(const std::map<TypeId, TypeDefinition>& types, TypeId id) {
  for (int hop = 0; hop < kMaxNesting && id.valid(); ++hop) {
    const auto found = types.find(id);
    if (found == types.end()) {
      return nullptr;
    }
    if (found->second.kind == TypeKind::Array) {
      return found->second.count_known ? nullptr : &found->second;
    }
    if (found->second.kind != TypeKind::Typedef) {
      return nullptr;
    }
    id = found->second.target;
  }
  return nullptr;
}

/// The size and alignment of a type, checked as it is computed. Void (id 0) is
/// size 0. Each struct or union is laid out from its members: they must sit at
/// aligned offsets (a union member at zero), and the stored size must be the
/// padded end of the last member.
/// Whether a + b does not fit in 64 bits. Offsets and sizes come from untrusted DWARF, so a sum
/// that wraps must be refused rather than validated as small.
bool sum_overflows(std::uint64_t a, std::uint64_t b) {
  return a > std::numeric_limits<std::uint64_t>::max() - b;
}

/// Whether `id` names an integer or enum type, through typedefs: the only types a bit-field holds.
bool integer_container(const std::map<TypeId, TypeDefinition>& types, TypeId id) {
  for (int depth = 0; depth <= kMaxNesting; ++depth) {
    const auto found = types.find(id);
    if (found == types.end()) {
      return false;
    }
    switch (found->second.kind) {
      case TypeKind::Integer:
      case TypeKind::Enum:
        return true;
      case TypeKind::Typedef:
        id = found->second.target;
        continue;
      default:
        return false;
    }
  }
  return false;
}

/// The layouts one computation has settled (G05-T1). A type shared by several members is laid out
/// once per computation, not once per path to it, so the work follows the size of the type graph
/// rather than the number of paths through it. `height` is how many levels a settled layout
/// reaches below its type, so it still obeys the nesting limit from every depth it is reused at.
/// Only successes are kept: a failure ends the computation that found it.
struct LayoutMemo {
  struct Entry {
    Layout layout;
    int height = 0;
  };
  std::map<TypeId, Entry> settled;
  int deepest = 0;  ///< the deepest level the computation in progress has reached
};

Result<Layout> layout_compute(const std::map<TypeId, TypeDefinition>& types, TypeId id, int depth,
                              LayoutMemo& memo);

Result<Layout> layout_of(const std::map<TypeId, TypeDefinition>& types, TypeId id, int depth,
                         LayoutMemo& memo) {
  if (!id.valid()) {
    return Layout{};
  }
  if (depth > kMaxNesting) {
    return fail<Layout>("type.nesting_too_deep", "types nest deeper than 64 levels");
  }
  if (const auto settled = memo.settled.find(id); settled != memo.settled.end()) {
    if (depth + settled->second.height > kMaxNesting) {
      return fail<Layout>("type.nesting_too_deep", "types nest deeper than 64 levels");
    }
    memo.deepest = std::max(memo.deepest, depth + settled->second.height);
    return settled->second.layout;
  }
  const int outer = memo.deepest;
  memo.deepest = depth;
  auto result = layout_compute(types, id, depth, memo);
  const int reached = memo.deepest;
  memo.deepest = std::max(outer, reached);
  if (result) {
    memo.settled.emplace(id, LayoutMemo::Entry{result.value(), reached - depth});
  }
  return result;
}

Result<Layout> layout_compute(const std::map<TypeId, TypeDefinition>& types, TypeId id, int depth,
                              LayoutMemo& memo) {
  if (!id.valid()) {
    return Layout{};
  }
  if (depth > kMaxNesting) {
    return fail<Layout>("type.nesting_too_deep", "types nest deeper than 64 levels");
  }
  const auto found = types.find(id);
  if (found == types.end()) {
    return fail<Layout>("type.missing",
                        "type #" + std::to_string(id.value()) + " is not in the table");
  }
  const TypeDefinition& definition = found->second;
  const std::string name = describe(id, &definition);
  switch (definition.kind) {
    case TypeKind::Void:
      if (definition.size != 0) {
        return fail<Layout>("type.void_size", name + " is void and has a size");
      }
      return Layout{};
    case TypeKind::Integer:
      if (!valid_integer_size(definition.size)) {
        return fail<Layout>("type.bad_integer_size",
                            name + " is an integer of " + std::to_string(definition.size) +
                                " bytes; the ABI sizes are 1, 2, 4, 8 and 16");
      }
      return scalar_layout(definition, name);
    case TypeKind::Float:
      if (!valid_float_size(definition.size)) {
        return fail<Layout>("type.bad_float_size", name + " is a float of " +
                                                       std::to_string(definition.size) +
                                                       " bytes; the sizes are 4, 8 and 16");
      }
      return scalar_layout(definition, name);
    case TypeKind::Enum:
      if (!valid_enum_size(definition.size)) {
        return fail<Layout>("type.bad_enum_size", name + " is an enum of " +
                                                      std::to_string(definition.size) +
                                                      " bytes; the sizes are 1, 2, 4 and 8");
      }
      return scalar_layout(definition, name);
    case TypeKind::Pointer:
      if (!valid_pointer_size(definition.size)) {
        return fail<Layout>("type.bad_pointer_size", name + " is a pointer of " +
                                                         std::to_string(definition.size) +
                                                         " bytes; the sizes are 4 and 8");
      }
      return scalar_layout(definition, name);
    case TypeKind::Typedef:
      return layout_of(types, definition.target, depth + 1, memo);
    case TypeKind::Array: {
      if (!definition.target.valid()) {
        return fail<Layout>("type.array_without_element", name + " has no element type");
      }
      if (!definition.count_known) {
        return fail<Layout>("type.incomplete_array",
                            name + " is an array of unknown bound and has no size");
      }
      auto element = layout_of(types, definition.target, depth + 1, memo);
      if (!element) {
        return element;
      }
      const std::uint64_t element_size = element.value().size;
      if (definition.count != 0 &&
          element_size > std::numeric_limits<std::uint64_t>::max() / definition.count) {
        return fail<Layout>("type.too_large", name + " is larger than 64 bits can count");
      }
      return Layout{definition.count * element_size, element.value().alignment};
    }
    case TypeKind::Function:
      return fail<Layout>("type.function_by_value",
                          name + " is a function; a function has no size by value");
    case TypeKind::Struct:
    case TypeKind::Union: {
      if (!definition.complete) {
        // Only declared (`struct opaque;`): a pointer to it is fine, an object of it is not.
        return fail<Layout>("type.incomplete",
                            name + " is only declared, so it has no size or layout");
      }
      const bool is_union = definition.kind == TypeKind::Union;
      if (definition.fields.empty() && definition.alignment == 0 &&
          (definition.size == 0 || definition.size == 1)) {
        // No members: an empty C struct has size 0, and an empty C++ class has the ABI's
        // minimum of one byte. Either is accepted as declared.
        return Layout{definition.size, 1};
      }
      if (definition.fields.empty()) {
        // An empty record with its own alignment: a power of two, and a size of 0 (C) or of its
        // one byte padded to that alignment (C++).
        const std::uint64_t aligned = definition.alignment;
        if (aligned == 0 || (aligned & (aligned - 1)) != 0) {
          return fail<Layout>(
              "type.bad_alignment",
              name + " is aligned to " + std::to_string(aligned) + ", not a power of two");
        }
        if (definition.size != 0 && definition.size != aligned) {
          return fail<Layout>("type.size_mismatch",
                              name + " is " + std::to_string(definition.size) +
                                  " bytes; an empty record aligned to " + std::to_string(aligned) +
                                  " is 0 or " + std::to_string(aligned));
        }
        return Layout{definition.size, aligned};
      }
      std::uint64_t alignment = 1;
      std::uint64_t end = 0;
      for (const TypeField& field : definition.fields) {
        if (!field.type.valid()) {
          return fail<Layout>("type.void_member",
                              name + " has a member '" + field.name + "' of type void");
        }
        if (field.padding) {
          // An unnamed bit-field: it ends where its bits end (a zero-width one at `offset`), and
          // it does not align the record.
          if (!field.name.empty()) {
            return fail<Layout>(
                "type.named_padding",
                name + " has a padding bit-field with the name '" + field.name + "'");
          }
          if (!integer_container(types, field.type)) {
            return fail<Layout>("type.bad_bit_field",
                                name + " has an unnamed bit-field whose type is not an integer");
          }
          auto container = layout_of(types, field.type, depth + 1, memo);
          if (!container) {
            return container;
          }
          const std::uint64_t container_bits = container.value().size * 8;
          if (field.bit_size > 64 || field.bit_offset > 7 ||
              (field.bit_size == 0 && field.bit_offset != 0) ||
              static_cast<std::uint64_t>(field.bit_offset) + field.bit_size > container_bits ||
              (is_union && field.offset != 0)) {
            return fail<Layout>("type.bad_bit_field",
                                name + " has an unnamed bit-field that does not fit its type");
          }
          const std::uint64_t bytes =
              (static_cast<std::uint64_t>(field.bit_offset) + field.bit_size + 7) / 8;
          if (sum_overflows(field.offset, bytes)) {
            return fail<Layout>("type.member_overflow",
                                name + " has an unnamed bit-field whose offset wraps past 64 bits");
          }
          end = std::max(end, field.offset + bytes);
          continue;
        }
        // A flexible array member: the last member of a struct, of an array of unknown bound. It
        // adds no size of its own, but its element sets the alignment, and it sits at an aligned
        // offset.
        if (const TypeDefinition* unbounded = unbounded_array(types, field.type);
            unbounded != nullptr) {
          const bool last = &field == &definition.fields.back();
          if (is_union || !last || field.bit_size != 0) {
            return fail<Layout>(
                "type.flexible_member_not_last",
                name + " has an array member '" + field.name +
                    "' of unknown bound; only the last member of a struct may be one");
          }
          auto element = layout_of(types, unbounded->target, depth + 1, memo);
          if (!element) {
            return element;
          }
          const std::uint64_t element_alignment = element.value().alignment;
          if (element_alignment == 0 || field.offset % element_alignment != 0) {
            return fail<Layout>("type.misaligned_field",
                                name + " has member '" + field.name + "' at offset " +
                                    std::to_string(field.offset) + ", not aligned to " +
                                    std::to_string(element_alignment));
          }
          alignment = std::max(alignment, element_alignment);
          end = std::max(end, field.offset);
          continue;
        }
        auto member = layout_of(types, field.type, depth + 1, memo);
        if (!member) {
          return member;
        }
        const Layout& layout = member.value();
        std::uint64_t member_end = 0;
        if (field.bit_size != 0) {
          if (!integer_container(types, field.type)) {
            return fail<Layout>("type.bad_bit_field", name + " has a bit-field '" + field.name +
                                                          "' whose type is not an integer");
          }
          const std::uint64_t container_bits = layout.size * 8;
          if (field.bit_size > 64 || field.bit_offset > 7 ||
              static_cast<std::uint64_t>(field.bit_offset) + field.bit_size > container_bits) {
            return fail<Layout>("type.bad_bit_field", name + " has a bit-field '" + field.name +
                                                          "' that does not fit its type");
          }
          const std::uint64_t bytes =
              (static_cast<std::uint64_t>(field.bit_offset) + field.bit_size + 7) / 8;
          if (sum_overflows(field.offset, bytes)) {
            return fail<Layout>("type.member_overflow", name + " has a member '" + field.name +
                                                            "' whose offset wraps past 64 bits");
          }
          member_end = field.offset + bytes;
        } else {
          if (is_union && field.offset != 0) {
            return fail<Layout>("type.union_member_offset",
                                name + " has member '" + field.name + "' at offset " +
                                    std::to_string(field.offset) + "; union members sit at 0");
          }
          if (layout.alignment == 0 || field.offset % layout.alignment != 0) {
            return fail<Layout>("type.misaligned_field",
                                name + " has member '" + field.name + "' at offset " +
                                    std::to_string(field.offset) + ", not aligned to " +
                                    std::to_string(layout.alignment));
          }
          if (sum_overflows(field.offset, layout.size)) {
            return fail<Layout>("type.member_overflow", name + " has a member '" + field.name +
                                                            "' whose offset wraps past 64 bits");
          }
          member_end = field.offset + layout.size;
        }
        end = std::max(end, member_end);
        alignment = std::max(alignment, layout.alignment);
      }
      if (definition.alignment != 0) {
        // The ABI aligns the record more than its members (AAPCS64 unnamed bit-fields).
        if ((definition.alignment & (definition.alignment - 1)) != 0 ||
            definition.alignment < alignment) {
          return fail<Layout>("type.bad_alignment",
                              name + " is aligned to " + std::to_string(definition.alignment) +
                                  ", not a power of two at least its members' alignment " +
                                  std::to_string(alignment));
        }
        alignment = definition.alignment;
      }
      if (sum_overflows(end, alignment - 1)) {
        return fail<Layout>("type.member_overflow", name + " is too large to round up");
      }
      const std::uint64_t computed = round_up(end, alignment);
      if (computed != definition.size) {
        return fail<Layout>("type.size_mismatch", name + " is " + std::to_string(definition.size) +
                                                      " bytes but its members need " +
                                                      std::to_string(computed));
      }
      return Layout{definition.size, alignment};
    }
  }
  return fail<Layout>("type.unknown_kind", name + " has an unknown kind");
}

/// True for a function type, or a typedef that names one. Such a type has no size,
/// so it is checked where it is used by value and not as a type in its own right.
/// Whether `id` names, through typedefs, a struct or union that is only declared.
bool names_incomplete_record(const std::map<TypeId, TypeDefinition>& types, TypeId id) {
  for (int hop = 0; hop < kMaxNesting && id.valid(); ++hop) {
    const auto found = types.find(id);
    if (found == types.end()) {
      return false;
    }
    if (found->second.kind == TypeKind::Struct || found->second.kind == TypeKind::Union) {
      return !found->second.complete;
    }
    if (found->second.kind != TypeKind::Typedef) {
      return false;
    }
    id = found->second.target;
  }
  return false;
}

bool names_a_function(const std::map<TypeId, TypeDefinition>& types, TypeId id) {
  for (int hop = 0; hop < kMaxNesting && id.valid(); ++hop) {
    const auto found = types.find(id);
    if (found == types.end()) {
      return false;
    }
    if (found->second.kind == TypeKind::Function) {
      return true;
    }
    if (found->second.kind != TypeKind::Typedef) {
      return false;
    }
    id = found->second.target;
  }
  return false;
}

/// The types a type contains by value: those whose layout it needs. A pointer
/// or a function does not contain its target, so it does not appear here.
std::vector<TypeId> by_value_children(const TypeDefinition& definition) {
  std::vector<TypeId> children;
  switch (definition.kind) {
    case TypeKind::Struct:
    case TypeKind::Union:
      for (const TypeField& field : definition.fields) {
        if (field.type.valid()) {
          children.push_back(field.type);
        }
      }
      break;
    case TypeKind::Array:
    case TypeKind::Typedef:
      if (definition.target.valid()) {
        children.push_back(definition.target);
      }
      break;
    default:
      break;
  }
  return children;
}

/// Resolves qualifiers to the type they qualify. An offset with no entry is kept,
/// so the reference it came from fails validation instead of disappearing.
std::uint64_t resolve_qualifiers(const DebugInfo& info, std::uint64_t offset) {
  for (int hop = 0; hop < kMaxNesting && offset != 0; ++hop) {
    const auto found = info.types.find(offset);
    if (found == info.types.end()) {
      return offset;
    }
    const DebugTypeKind kind = found->second.kind;
    if (kind != DebugTypeKind::Const && kind != DebugTypeKind::Volatile &&
        kind != DebugTypeKind::Restrict) {
      return offset;
    }
    offset = found->second.target;
  }
  return offset;
}

TypeId dwarf_id(std::uint64_t offset) {
  return TypeId(offset + 1);
}

/// The id of the part type a complex or imaginary base type is built from. The high bit keeps it
/// apart from every DWARF offset.
TypeId dwarf_part_id(std::uint64_t offset) {
  return TypeId(offset + 1 + (std::uint64_t{1} << 62));
}

TypeId dwarf_reference(const DebugInfo& info, std::uint64_t offset) {
  const std::uint64_t resolved = resolve_qualifiers(info, offset);
  return resolved == 0 ? TypeId{} : dwarf_id(resolved);
}

bool is_qualifier(DebugTypeKind kind) {
  return kind == DebugTypeKind::Const || kind == DebugTypeKind::Volatile ||
         kind == DebugTypeKind::Restrict;
}

}  // namespace

const char* type_kind_name(TypeKind kind) noexcept {
  switch (kind) {
    case TypeKind::Void:
      return "void";
    case TypeKind::Integer:
      return "integer";
    case TypeKind::Float:
      return "float";
    case TypeKind::Pointer:
      return "pointer";
    case TypeKind::Array:
      return "array";
    case TypeKind::Struct:
      return "struct";
    case TypeKind::Union:
      return "union";
    case TypeKind::Enum:
      return "enum";
    case TypeKind::Typedef:
      return "typedef";
    case TypeKind::Function:
      return "function";
  }
  return "unknown";
}

const char* type_provenance_name(TypeProvenance provenance) noexcept {
  switch (provenance) {
    case TypeProvenance::User:
      return "user";
    case TypeProvenance::Dwarf:
      return "dwarf";
    case TypeProvenance::Pdb:
      return "pdb";
    case TypeProvenance::Inferred:
      return "inferred";
    case TypeProvenance::Library:
      return "library";
  }
  return "unknown";
}

void TypeTable::put(TypeDefinition definition) {
  const TypeId id = definition.id;
  types_[id] = std::move(definition);
}

bool TypeTable::remove(TypeId id) {
  return types_.erase(id) != 0;
}

namespace {

/// `budget` is shared by the whole declaration: each type printed spends one, so a callback whose
/// parameters are callbacks cannot grow the text exponentially. When it runs out, `...` stands for
/// the rest.
/// Types one printed declaration may spell out (c_declaration_at's budget).
constexpr std::size_t kMaxDeclarationTypes = 4096;

std::string c_declaration_at(const TypeTable& table, TypeId id, const std::string& declarator,
                             unsigned depth, std::size_t& budget) {
  const auto with = [&](std::string base) {
    return declarator.empty() ? base : base + " " + declarator;
  };
  if (!id.valid()) {
    return with("void");
  }
  if (depth >= 32 || budget == 0) {
    return with("...");
  }
  --budget;
  const TypeDefinition* type = table.find(id);
  if (type == nullptr) {
    return with("?");
  }
  const auto tagged = [&](const char* keyword) {
    if (type->typedef_named && !type->name.empty()) {
      return with(type->name);  // `typedef struct { ... } item;` is `item`, not `struct item`
    }
    return with(std::string(keyword) + " " + (type->name.empty() ? "<anonymous>" : type->name));
  };
  switch (type->kind) {
    case TypeKind::Void:
    case TypeKind::Integer:
    case TypeKind::Float:
    case TypeKind::Typedef:
      return with(type->name.empty() ? std::string("?") : type->name);
    case TypeKind::Struct:
      return tagged("struct");
    case TypeKind::Union:
      return tagged("union");
    case TypeKind::Enum:
      return tagged("enum");
    case TypeKind::Pointer: {
      const TypeDefinition* target = table.find(type->target);
      const bool wraps = target != nullptr &&
                         (target->kind == TypeKind::Array || target->kind == TypeKind::Function);
      const std::string inner = "*" + declarator;
      return c_declaration_at(table, type->target, wraps ? "(" + inner + ")" : inner, depth + 1,
                              budget);
    }
    case TypeKind::Array:
      return c_declaration_at(
          table, type->target,
          declarator + "[" + (type->count_known ? std::to_string(type->count) : std::string()) +
              "]",
          depth + 1, budget);
    case TypeKind::Function: {
      std::string parameters;
      for (const TypeField& field : type->fields) {
        if (!parameters.empty()) {
          parameters += ", ";
        }
        parameters += c_declaration_at(table, field.type, field.name, depth + 1, budget);
      }
      if (type->variadic) {
        parameters += parameters.empty() ? "..." : ", ...";
      }
      if (parameters.empty()) {
        parameters = "void";
      }
      return c_declaration_at(table, type->target, declarator + "(" + parameters + ")", depth + 1,
                              budget);
    }
  }
  return with("?");
}

}  // namespace

std::string c_declaration(const TypeTable& table, TypeId id, const std::string& declarator) {
  std::size_t budget = kMaxDeclarationTypes;
  return c_declaration_at(table, id, declarator, 0, budget);
}

const TypeDefinition* TypeTable::find(TypeId id) const {
  const auto found = types_.find(id);
  return found == types_.end() ? nullptr : &found->second;
}

std::vector<TypeDefinition> TypeTable::list() const {
  std::vector<TypeDefinition> out;
  out.reserve(types_.size());
  for (const auto& [id, definition] : types_) {
    out.push_back(definition);
  }
  return out;
}

TypeId TypeTable::next_id() const {
  return types_.empty() ? TypeId(1) : TypeId(types_.rbegin()->first.value() + 1);
}

Result<void> TypeTable::validate() const {
  for (const auto& [id, definition] : types_) {
    const std::string name = describe(id, &definition);
    if (!id.valid()) {
      return fail<void>("type.bad_id", "a type has id " + std::to_string(id.value()));
    }
    if (definition.kind == TypeKind::Array && !definition.target.valid()) {
      return fail<void>("type.array_without_element", name + " has no element type");
    }
    if (definition.target.valid() && types_.find(definition.target) == types_.end()) {
      return fail<void>("type.missing", name + " refers to type #" +
                                            std::to_string(definition.target.value()) +
                                            ", which is not in the table");
    }
    if (!definition.complete &&
        ((definition.kind != TypeKind::Struct && definition.kind != TypeKind::Union) ||
         !definition.fields.empty() || definition.size != 0)) {
      return fail<void>("type.bad_incomplete",
                        name +
                            " is marked as only declared, but is not a struct or union "
                            "without members and size");
    }
    if (!definition.fields.empty() && definition.kind != TypeKind::Struct &&
        definition.kind != TypeKind::Union && definition.kind != TypeKind::Function) {
      return fail<void>("type.unexpected_fields",
                        name + " is a " + type_kind_name(definition.kind) + " and has members");
    }
    for (const TypeField& field : definition.fields) {
      if (!field.type.valid() || types_.find(field.type) == types_.end()) {
        return fail<void>("type.missing", name + " has member '" + field.name +
                                              "' of a type that is not in the table");
      }
    }
  }

  // A type may not contain itself by value: the depth-first search over by-value
  // edges must not meet a type on its own path. Iterative, so a long chain of
  // types cannot exhaust the stack.
  enum class Mark : std::uint8_t { Unvisited, OnPath, Done };
  std::map<TypeId, Mark> marks;
  for (const auto& [root, root_definition] : types_) {
    if (marks[root] != Mark::Unvisited) {
      continue;
    }
    std::vector<std::pair<TypeId, std::vector<TypeId>>> path;
    path.push_back({root, by_value_children(root_definition)});
    marks[root] = Mark::OnPath;
    while (!path.empty()) {
      auto& [current, pending] = path.back();
      if (pending.empty()) {
        marks[current] = Mark::Done;
        path.pop_back();
        continue;
      }
      const TypeId next = pending.back();
      pending.pop_back();
      const Mark mark = marks[next];
      if (mark == Mark::OnPath) {
        const TypeDefinition* definition = find(next);
        return fail<void>("type.contains_itself",
                          describe(next, definition) +
                              " contains itself by value; a struct may hold a pointer to itself, "
                              "not itself");
      }
      if (mark == Mark::Done) {
        continue;
      }
      const TypeDefinition* definition = find(next);
      marks[next] = Mark::OnPath;
      path.push_back({next, by_value_children(*definition)});
    }
  }

  // One memo for the whole pass: each type is laid out once however many types use it.
  LayoutMemo memo;
  for (const auto& [id, definition] : types_) {
    // A function has no size, an array of unknown bound has none of its own, and neither has a
    // record that is only declared: each is checked where a complete type uses it by value.
    if (names_a_function(types_, id) || unbounded_array(types_, id) != nullptr ||
        names_incomplete_record(types_, id)) {
      continue;
    }
    auto layout = layout_of(types_, id, 0, memo);
    if (!layout) {
      return make_error<void>(layout.diagnostic().status, layout.diagnostic().code,
                              layout.diagnostic().message);
    }
  }
  return Result<void>();
}

Result<std::uint64_t> TypeTable::size_of(TypeId id) const {
  LayoutMemo memo;
  auto layout = layout_of(types_, id, 0, memo);
  if (!layout) {
    return make_error<std::uint64_t>(layout.diagnostic().status, layout.diagnostic().code,
                                     layout.diagnostic().message);
  }
  return layout.value().size;
}

Result<std::uint64_t> TypeTable::alignment_of(TypeId id) const {
  LayoutMemo memo;
  auto layout = layout_of(types_, id, 0, memo);
  if (!layout) {
    return make_error<std::uint64_t>(layout.diagnostic().status, layout.diagnostic().code,
                                     layout.diagnostic().message);
  }
  return layout.value().alignment;
}

TypeTable types_from_debug_info(const DebugInfo& info) {
  TypeTable table;
  for (const auto& [offset, source] : info.types) {
    if (is_qualifier(source.kind)) {
      continue;  // a qualifier names the type it qualifies; see dwarf_reference
    }
    TypeDefinition definition;
    definition.id = dwarf_id(offset);
    definition.provenance = TypeProvenance::Dwarf;
    definition.name = source.name;
    definition.size = source.byte_size;
    definition.alignment = source.alignment;
    switch (source.kind) {
      case DebugTypeKind::Void:
      case DebugTypeKind::Unspecified:
        definition.kind = TypeKind::Void;
        definition.size = 0;
        break;
      case DebugTypeKind::Base:
        // DW_ATE: 2 boolean, 4 float, 5 signed, 6 signed_char, 7 unsigned,
        // 8 unsigned_char, 16 UTF. Anything else is taken as unsigned.
        if (source.encoding == 3 || source.encoding == 9) {
          // A complex value is two floats side by side and an imaginary value is one float. Both
          // are kept as an array of their parts: the layout matches the compiler's, and no scalar
          // type is claimed for them.
          const bool complex = source.encoding == 3;
          TypeDefinition part;
          part.id = dwarf_part_id(offset);
          part.kind = TypeKind::Float;
          part.provenance = TypeProvenance::Dwarf;
          part.name = source.name + " (part)";
          part.size = complex ? source.byte_size / 2 : source.byte_size;
          table.put(std::move(part));
          definition.kind = TypeKind::Array;
          definition.target = dwarf_part_id(offset);
          definition.count = complex ? 2 : 1;
          definition.size = 0;
          break;
        }
        if (source.encoding == 4) {
          definition.kind = TypeKind::Float;
        } else {
          definition.kind = TypeKind::Integer;
          definition.is_signed = source.encoding == 5 || source.encoding == 6;
        }
        break;
      case DebugTypeKind::Pointer:
      case DebugTypeKind::Reference:
        definition.kind = TypeKind::Pointer;
        definition.target = dwarf_reference(info, source.target);
        break;
      case DebugTypeKind::Typedef:
        definition.kind = TypeKind::Typedef;
        definition.target = dwarf_reference(info, source.target);
        break;
      case DebugTypeKind::Struct:
      case DebugTypeKind::Class:
      case DebugTypeKind::Union:
        definition.kind = source.kind == DebugTypeKind::Union ? TypeKind::Union : TypeKind::Struct;
        for (const DebugMember& member : source.members) {
          TypeField field;
          field.name = member.name;
          field.offset = member.offset;
          field.type = member.type == 0 ? TypeId{} : dwarf_reference(info, member.type);
          definition.fields.push_back(std::move(field));
        }
        break;
      case DebugTypeKind::Enum:
        definition.kind = TypeKind::Enum;
        break;
      case DebugTypeKind::Array:
        definition.kind = TypeKind::Array;
        definition.target = dwarf_reference(info, source.target);
        definition.count = source.element_count;
        definition.count_known = source.bound_known;
        definition.size = 0;  // derived from the element
        break;
      case DebugTypeKind::Function:
        definition.kind = TypeKind::Function;
        definition.target = dwarf_reference(info, source.target);
        definition.size = 0;
        // The reader keeps the formal parameters in `members`; they become the function's fields.
        for (const DebugMember& parameter : source.members) {
          TypeField field;
          field.name = parameter.name;
          field.type = parameter.type == 0 ? TypeId{} : dwarf_reference(info, parameter.type);
          definition.fields.push_back(std::move(field));
        }
        break;
      case DebugTypeKind::Const:
      case DebugTypeKind::Volatile:
      case DebugTypeKind::Restrict:
        continue;
    }
    table.put(std::move(definition));
  }
  return table;
}

namespace {

/// The identity of a type when DWARF types are merged: name, size and kind. An unnamed type has
/// no key, so it is never merged with another.
struct TypeKey {
  std::string name;
  std::uint64_t size = 0;
  TypeKind kind = TypeKind::Void;
  bool operator<(const TypeKey& other) const {
    if (name != other.name) {
      return name < other.name;
    }
    if (size != other.size) {
      return size < other.size;
    }
    return static_cast<std::uint8_t>(kind) < static_cast<std::uint8_t>(other.kind);
  }
};

std::optional<TypeKey> type_key(const TypeDefinition& type) {
  if (type.name.empty()) {
    return std::nullopt;
  }
  return TypeKey{type.name, type.size, type.kind};
}

/// The type ids `type` refers to: its target and its members' types.
std::vector<TypeId> referenced_types(const TypeDefinition& type) {
  std::vector<TypeId> out;
  if (type.target.valid()) {
    out.push_back(type.target);
  }
  for (const TypeField& field : type.fields) {
    if (field.type.valid()) {
      out.push_back(field.type);
    }
  }
  return out;
}

/// Whether `validate` checks no layout for `id`: it is a function, an array of unknown bound, or
/// a record that is only declared (directly or through typedefs).
bool checked_without_layout(const TypeTable& table, TypeId id) {
  for (int hop = 0; hop < kMaxNesting && id.valid(); ++hop) {
    const TypeDefinition* type = table.find(id);
    if (type == nullptr) {
      return false;
    }
    if (type->kind == TypeKind::Function || (type->kind == TypeKind::Array && !type->count_known) ||
        ((type->kind == TypeKind::Struct || type->kind == TypeKind::Union) && !type->complete)) {
      return true;
    }
    if (type->kind != TypeKind::Typedef) {
      return false;
    }
    id = type->target;
  }
  return false;
}

/// The most type pairs one shape comparison follows. Types come from untrusted DWARF, and a pair
/// is never followed twice, so the work is bounded by this budget rather than by the input.
constexpr std::size_t kMaxShapePairs = 100'000;

/// Structural equality of two types, each read from its own table (the converted DWARF table and
/// the table it is merged into). Recursive types are compared coinductively: a pair already on
/// the path is assumed equal, which is what makes `struct node { struct node *next; }` from two
/// compilation units compare equal. Names, sizes, alignment, member placement, enumerators and
/// targets all take part, so two types that only share a name and a size are not equal. A type
/// too large to compare within the budget is not equal: both are kept rather than merged on a
/// guess.
class ShapeComparer {
 public:
  ShapeComparer(const TypeTable& left, const TypeTable& right) : left_(left), right_(right) {}

  bool same(TypeId a, TypeId b) {
    seen_.clear();
    budget_ = kMaxShapePairs;
    return compare(a, b);
  }

 private:
  bool compare(TypeId a, TypeId b) {
    if (!a.valid() || !b.valid()) {
      return a.valid() == b.valid();
    }
    if (budget_ == 0) {
      return false;
    }
    --budget_;
    if (!seen_.insert({a.value(), b.value()}).second) {
      return true;  // assumed equal while its own comparison is in progress
    }
    const TypeDefinition* x = left_.find(a);
    const TypeDefinition* y = right_.find(b);
    if (x == nullptr || y == nullptr) {
      return x == y;
    }
    if (x->kind != y->kind || x->name != y->name || x->size != y->size ||
        x->is_signed != y->is_signed || x->count != y->count || x->count_known != y->count_known ||
        x->variadic != y->variadic || x->alignment != y->alignment || x->complete != y->complete ||
        x->local != y->local || x->typedef_named != y->typedef_named) {
      return false;
    }
    if (!compare(x->target, y->target)) {
      return false;
    }
    if (x->enumerators.size() != y->enumerators.size()) {
      return false;
    }
    for (std::size_t i = 0; i < x->enumerators.size(); ++i) {
      if (x->enumerators[i].name != y->enumerators[i].name ||
          x->enumerators[i].value != y->enumerators[i].value) {
        return false;
      }
    }
    if (x->fields.size() != y->fields.size()) {
      return false;
    }
    for (std::size_t i = 0; i < x->fields.size(); ++i) {
      const TypeField& f = x->fields[i];
      const TypeField& g = y->fields[i];
      if (f.name != g.name || f.offset != g.offset || f.bit_offset != g.bit_offset ||
          f.bit_size != g.bit_size || f.padding != g.padding || !compare(f.type, g.type)) {
        return false;
      }
    }
    return true;
  }

  const TypeTable& left_;
  const TypeTable& right_;
  std::set<std::pair<std::uint64_t, std::uint64_t>> seen_;
  std::size_t budget_ = kMaxShapePairs;
};

/// Whether the values a type row stores fit the storage integer range (see write_type_rows in
/// project.cpp, which refuses the whole transaction when one does not). The layout can fit
/// 64 bits while a stored count does not, so the storage bound is checked here, per type.
bool storable(const TypeDefinition& type) {
  constexpr std::uint64_t kMaxStored =
      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
  if (type.id.value() > kMaxStored || type.size > kMaxStored || type.count > kMaxStored ||
      type.alignment > kMaxStored) {
    return false;
  }
  for (const TypeField& field : type.fields) {
    if (field.offset > kMaxStored) {
      return false;
    }
  }
  return true;
}

/// A name short enough for a diagnostic line.
std::string bounded_name(const std::string& name) {
  constexpr std::size_t kMaxName = 120;
  return name.size() <= kMaxName ? name : name.substr(0, kMaxName) + "...";
}

/// A DWARF reference for a diagnostic message: ids of the converted table are DIE offsets plus
/// one, and a part type (the high bit) has no offset.
std::string reference_text(TypeId id) {
  if (id.value() >= (std::uint64_t{1} << 62)) {
    return "part type #" + std::to_string(id.value());
  }
  return "DWARF offset " + std::to_string(id.value() - 1);
}

std::string describe_definition(const TypeDefinition& type) {
  const std::string kind = type_kind_name(type.kind);
  return type.name.empty() ? kind + " #" + std::to_string(type.id.value())
                           : kind + " '" + bounded_name(type.name) + "'";
}

}  // namespace

TypeTable attach_debug_types(const TypeTable& existing, const DebugInfo& info,
                             DebugTypeAttach* summary, std::vector<Diagnostic>* diagnostics) {
  DebugTypeAttach counts;
  if (summary != nullptr) {
    *summary = counts;  // a caller's summary never keeps the counts of an earlier attachment
  }
  TypeTable dwarf = types_from_debug_info(info);

  // Which types refer to each type, so that dropping one re-checks only what depends on it.
  std::map<TypeId, std::vector<TypeId>> dependents;
  std::vector<TypeId> all;
  for (const TypeDefinition& type : dwarf.list()) {
    all.push_back(type.id);
    for (const TypeId reference : referenced_types(type)) {
      dependents[reference].push_back(type.id);
    }
  }
  std::deque<TypeId> queue(all.begin(), all.end());
  std::set<TypeId> queued(all.begin(), all.end());
  auto drop = [&](TypeId id, std::string reason) {
    const TypeDefinition* type = dwarf.find(id);
    if (type == nullptr) {
      return;
    }
    // A DWARF offset is the id minus one; a part type (the high bit set) has no offset.
    std::optional<std::uint64_t> offset;
    if (id.value() < (std::uint64_t{1} << 62)) {
      offset = id.value() - 1;
    }
    if (diagnostics != nullptr) {
      diagnostics->push_back(Diagnostic::make(
          Status::Partial, "type.dwarf_skipped",
          "skipped DWARF " + describe_definition(*type) + ": " + std::move(reason), offset));
    }
    ++counts.skipped;
    dwarf.remove(id);
    for (const TypeId dependent : dependents[id]) {
      if (queued.insert(dependent).second) {
        queue.push_back(dependent);
      }
    }
  };
  // The reader records a bit-field's byte offset but not its bit placement, so a type with one
  // would be attached as ordinary members of the wrong size. Such a type is skipped instead, with
  // everything that depends on it.
  for (const auto& [key, source] : info.types) {
    for (const DebugMember& member : source.members) {
      if (member.bit_field) {
        drop(dwarf_reference(info, key),
             "a bit-field member's bit placement is not recorded by the DWARF reader");
        break;
      }
    }
  }

  while (!queue.empty()) {
    const TypeId id = queue.front();
    queue.pop_front();
    queued.erase(id);
    const TypeDefinition* type = dwarf.find(id);
    if (type == nullptr) {
      continue;  // dropped with the type it depended on
    }
    std::string missing;
    // A parameter whose type the reader did not record cannot be checked against the ABI, and it
    // must not hide behind the function's exemption from layout checks.
    if (type->kind == TypeKind::Function) {
      for (const TypeField& parameter : type->fields) {
        if (!parameter.type.valid()) {
          missing = "parameter '" + bounded_name(parameter.name) +
                    "' has a type the DWARF reader did not record";
          break;
        }
      }
    }
    if (type->target.valid() && dwarf.find(type->target) == nullptr) {
      missing = "its target type is at " + reference_text(type->target) +
                ", which the DWARF reader did not record";
    }
    for (const TypeField& field : type->fields) {
      if (missing.empty() && field.type.valid() && dwarf.find(field.type) == nullptr) {
        missing = "member '" + bounded_name(field.name) + "' has a type at " +
                  reference_text(field.type) + ", which the DWARF reader did not record";
      }
    }
    if (missing.empty() && !storable(*type)) {
      missing = "a size, count, alignment or offset does not fit the storage integer range";
    }
    if (!missing.empty()) {
      drop(id, std::move(missing));
      continue;
    }
    if (checked_without_layout(dwarf, id)) {
      continue;
    }
    if (auto layout = dwarf.size_of(id); !layout) {
      drop(id, layout.diagnostic().message);
    }
  }

  // The table is merged, not replaced: user types and type libraries stay. Should a type the
  // checks above accepted still fail the whole-table validation, nothing is merged rather than
  // storing an invalid table.
  if (auto valid = dwarf.validate(); !valid) {
    if (diagnostics != nullptr) {
      diagnostics->push_back(
          Diagnostic::make(Status::InternalError, "type.dwarf_merge_invalid",
                           "no DWARF type was attached: the converted table is not valid: " +
                               valid.diagnostic().message));
    }
    counts.skipped += dwarf.size();
    if (summary != nullptr) {
      *summary = counts;
    }
    return existing;
  }

  // The table is merged, not replaced: user types and type libraries stay. A type joins only a
  // member of its (name, size, kind) bucket that is structurally equal to it, so two local
  // `struct S` with different members are kept apart while the same struct from two compilation
  // units keeps one entry.
  TypeTable merged = existing;
  struct Candidate {
    bool dwarf = false;
    TypeId id{};
  };
  std::map<TypeKey, std::vector<Candidate>> buckets;
  for (const TypeDefinition& type : existing.list()) {
    if (auto key = type_key(type)) {
      buckets[std::move(*key)].push_back({false, type.id});
    }
  }
  ShapeComparer within_dwarf(dwarf, dwarf);
  ShapeComparer against_existing(dwarf, existing);
  std::map<TypeId, TypeId> remap;
  std::vector<TypeId> fresh;
  TypeId next = merged.next_id();
  for (const TypeDefinition& type : dwarf.list()) {
    const auto key = type_key(type);
    bool matched = false;
    if (key) {
      for (const Candidate& candidate : buckets[*key]) {
        const bool equal = candidate.dwarf ? within_dwarf.same(type.id, candidate.id)
                                           : against_existing.same(type.id, candidate.id);
        if (!equal) {
          continue;
        }
        remap.emplace(type.id, candidate.dwarf ? remap.at(candidate.id) : candidate.id);
        ++counts.reused;
        matched = true;
        break;
      }
    }
    if (matched) {
      continue;
    }
    remap.emplace(type.id, next);
    if (key) {
      buckets[*key].push_back({true, type.id});
    }
    fresh.push_back(type.id);
    next = TypeId(next.value() + 1);
  }
  const auto final_id = [&remap](TypeId id) {
    const auto found = remap.find(id);
    return found == remap.end() ? id : found->second;
  };
  for (const TypeId id : fresh) {
    TypeDefinition copy = *dwarf.find(id);
    copy.id = final_id(id);
    copy.target = final_id(copy.target);
    for (TypeField& field : copy.fields) {
      field.type = final_id(field.type);
    }
    merged.put(std::move(copy));
    ++counts.added;
  }

  // The merged table is validated before it is returned: if it is not valid, nothing is attached
  // (the import still succeeds) and a diagnostic says why. A malformed type is never fatal.
  if (auto valid = merged.validate(); !valid) {
    if (diagnostics != nullptr) {
      diagnostics->push_back(
          Diagnostic::make(Status::InternalError, "type.dwarf_merge_invalid",
                           "no DWARF type was attached: the merged table is not valid: " +
                               valid.diagnostic().message));
    }
    counts.skipped += counts.added;
    counts.added = 0;
    counts.reused = 0;
    if (summary != nullptr) {
      *summary = counts;
    }
    return existing;
  }
  if (summary != nullptr) {
    *summary = counts;
  }
  return merged;
}

bool TypeTable::names_function(TypeId id) const {
  return names_a_function(types_, id);
}

namespace {

/// The id of a CodeView primitive type: its index with bit 61 set, apart from every record index.
constexpr std::uint64_t kPdbPrimitiveBase = std::uint64_t{1} << 61;

/// The CodeView primitive types (index below 0x1000). The low byte is the kind; bits 8 to 10 are
/// the mode, which is direct for a value, 4 for a 32-bit pointer and 6 for a 64-bit pointer.
struct PdbPrimitive {
  std::uint32_t code = 0;
  const char* name = "";
  TypeKind kind = TypeKind::Integer;
  std::uint64_t size = 0;
  bool is_signed = false;
};

constexpr PdbPrimitive kPdbPrimitives[] = {
    {0x03, "void", TypeKind::Void, 0, false},
    {0x10, "signed char", TypeKind::Integer, 1, true},
    {0x20, "unsigned char", TypeKind::Integer, 1, false},
    {0x30, "bool", TypeKind::Integer, 1, false},
    {0x70, "char", TypeKind::Integer, 1, true},
    {0x71, "wchar_t", TypeKind::Integer, 2, false},
    {0x11, "short", TypeKind::Integer, 2, true},
    {0x21, "unsigned short", TypeKind::Integer, 2, false},
    {0x72, "int16", TypeKind::Integer, 2, true},
    {0x73, "uint16", TypeKind::Integer, 2, false},
    {0x12, "long", TypeKind::Integer, 4, true},
    {0x13, "unsigned long", TypeKind::Integer, 4, false},
    {0x74, "int", TypeKind::Integer, 4, true},
    {0x75, "unsigned int", TypeKind::Integer, 4, false},
    {0x76, "int64", TypeKind::Integer, 8, true},
    {0x77, "uint64", TypeKind::Integer, 8, false},
    {0x40, "float", TypeKind::Float, 4, false},
    {0x41, "double", TypeKind::Float, 8, false},
};

const PdbPrimitive* find_primitive(std::uint32_t code) {
  for (const PdbPrimitive& primitive : kPdbPrimitives) {
    if (primitive.code == code) {
      return &primitive;
    }
  }
  return nullptr;
}

bool is_qualifier_kind(const std::string& kind) {
  return kind == "const" || kind == "volatile" || kind == "const volatile" || kind == "unaligned";
}

/// Converts PDB records into table entries, on demand, from the type a reference names.
class PdbMapper {
 public:
  PdbMapper(const PdbInfo& info, std::vector<Diagnostic>* unmapped)
      : info_(info), unmapped_(unmapped) {
    for (const PdbType& type : info.types) {
      if (!type.forward) {
        records_[type.index] = &type;
      }
    }
    for (const PdbDerived& derived : info.derived) {
      derived_[derived.index] = &derived;
    }
    // A forward reference names the complete type of the same group and name (struct and class
    // share a group, since the other kinds are their own).
    for (const PdbType& forward : info.types) {
      if (!forward.forward) {
        continue;
      }
      for (const PdbType& complete : info.types) {
        if (!complete.forward && complete.name == forward.name &&
            group(complete) == group(forward)) {
          forward_to_complete_[forward.index] = complete.index;
          break;
        }
      }
    }
    for (const PdbVtShape& shape : info.vtshapes) {
      vtshapes_.insert(shape.index);
    }
    // The name of a method's function type, for the table entry: "Shape::area".
    for (const PdbType& type : info.types) {
      for (const PdbMethod& method : type.methods) {
        method_names_.emplace(method.type, type.name + "::" + method.name);
      }
    }
  }

  TypeTable run() {
    for (const PdbType& type : info_.types) {
      if (!type.forward) {
        map(type.index, 0);
      }
    }
    for (const PdbDerived& derived : info_.derived) {
      map(derived.index, 0);
    }
    return std::move(table_);
  }

 private:
  static std::string group(const PdbType& type) {
    return type.kind == "union" ? "union" : type.kind == "enum" ? "enum" : "struct";
  }

  /// The index a reference finally names: qualifiers are transparent, and a forward reference is
  /// its complete type.
  std::uint32_t resolve(std::uint32_t index) const {
    for (int hops = 0; hops < 32 && index >= 0x1000; ++hops) {
      const auto derived = derived_.find(index);
      if (derived != derived_.end() && is_qualifier_kind(derived->second->kind)) {
        index = derived->second->referent;
        continue;
      }
      const auto complete = forward_to_complete_.find(index);
      if (complete != forward_to_complete_.end()) {
        index = complete->second;
        continue;
      }
      break;
    }
    return index;
  }

  /// The name of a type reference, for a base-class field: the record's name, or "base".
  std::string name_of(std::uint32_t reference) const {
    const auto record = records_.find(resolve(reference));
    if (record != records_.end() && !record->second->name.empty()) {
      return record->second->name;
    }
    return "base";
  }

  void unmapped(std::uint32_t index, const std::string& reason) {
    if (unmapped_ != nullptr) {
      unmapped_->push_back(Diagnostic::make(Status::Partial, "pdb.type_unmapped",
                                            "type 0x" + hex(index) + " is not mapped: " + reason,
                                            index));
    }
  }

  static std::string hex(std::uint32_t value) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string text;
    do {
      text.insert(text.begin(), kDigits[value & 0xfU]);
      value >>= 4U;
    } while (value != 0);
    return text;
  }

  /// The size of a type reference, or nothing when it has none (a function, a void, or an
  /// unmapped kind).
  std::optional<std::uint64_t> size_of(std::uint32_t reference, int depth) const {
    if (depth > 64) {
      return std::nullopt;
    }
    const std::uint32_t index = resolve(reference);
    if (index < 0x1000) {
      const std::uint32_t mode = (index >> 8U) & 0x7U;
      const PdbPrimitive* primitive = find_primitive(index & 0xffU);
      if (primitive == nullptr) {
        return std::nullopt;
      }
      if (mode == 4) {
        return std::uint64_t{4};
      }
      if (mode == 6) {
        return std::uint64_t{8};
      }
      return primitive->size == 0 ? std::nullopt : std::optional<std::uint64_t>(primitive->size);
    }
    const auto derived = derived_.find(index);
    if (derived != derived_.end()) {
      if (derived->second->kind == "pointer" || derived->second->kind == "reference" ||
          derived->second->kind == "array") {
        return derived->second->size == 0 ? std::nullopt
                                          : std::optional<std::uint64_t>(derived->second->size);
      }
      return std::nullopt;
    }
    const auto record = records_.find(index);
    if (record == records_.end()) {
      return std::nullopt;
    }
    if (record->second->kind == "enum") {
      return size_of(record->second->underlying, depth + 1);
    }
    return record->second->size == 0 ? std::nullopt
                                     : std::optional<std::uint64_t>(record->second->size);
  }

  std::optional<TypeId> map_primitive(std::uint32_t index) {
    const std::uint32_t mode = (index >> 8U) & 0x7U;
    const PdbPrimitive* primitive = find_primitive(index & 0xffU);
    if (primitive == nullptr) {
      unmapped(index, "an unknown primitive type");
      return std::nullopt;
    }
    if (mode == 0) {
      if (primitive->kind == TypeKind::Void) {
        return TypeId{};  // void is the id 0
      }
      return primitive_definition(*primitive, primitive->kind, primitive->size,
                                  primitive->is_signed, index);
    }
    if (mode == 4 || mode == 6) {
      // A pointer to a primitive: the pointee is the primitive itself, and its size is the mode's.
      const std::optional<TypeId> target =
          primitive->kind == TypeKind::Void
              ? std::optional<TypeId>(TypeId{})
              : primitive_definition(*primitive, primitive->kind, primitive->size,
                                     primitive->is_signed, index & 0xffU);
      if (!target) {
        return std::nullopt;
      }
      TypeDefinition definition;
      definition.id = TypeId(kPdbPrimitiveBase + index);
      definition.kind = TypeKind::Pointer;
      definition.provenance = TypeProvenance::Pdb;
      definition.name = std::string(primitive->name) + " *";
      definition.size = mode == 6 ? 8 : 4;
      definition.target = target.value();
      table_.put(std::move(definition));
      return TypeId(kPdbPrimitiveBase + index);
    }
    unmapped(index, "a primitive pointer of a segmented mode");
    return std::nullopt;
  }

  std::optional<TypeId> primitive_definition(const PdbPrimitive& primitive, TypeKind kind,
                                             std::uint64_t size, bool is_signed,
                                             std::uint32_t index) {
    TypeDefinition definition;
    definition.id = TypeId(kPdbPrimitiveBase + index);
    definition.kind = kind;
    definition.provenance = TypeProvenance::Pdb;
    definition.name = primitive.name;
    definition.size = size;
    definition.is_signed = is_signed;
    table_.put(std::move(definition));
    return TypeId(kPdbPrimitiveBase + index);
  }

  /// The table id of a type reference, mapping the type on first use. A reference to a type that
  /// cannot be mapped is nothing, and the reason is reported once, where the type is first named.
  std::optional<TypeId> map(std::uint32_t reference, int depth) {
    if (depth > 64) {
      return std::nullopt;
    }
    const std::uint32_t index = resolve(reference);
    if (index < 0x1000) {
      return map_primitive(index);
    }
    const auto known = memo_.find(index);
    if (known != memo_.end()) {
      return known->second;
    }
    if (in_progress_.count(index) != 0) {
      return TypeId(index);  // a type that refers to itself through a pointer
    }
    in_progress_.insert(index);
    const std::optional<TypeId> result = map_record(index, depth + 1);
    in_progress_.erase(index);
    memo_[index] = result;
    return result;
  }

  std::optional<TypeId> map_record(std::uint32_t index, int depth) {
    const auto derived = derived_.find(index);
    if (derived != derived_.end()) {
      return map_derived(*derived->second, depth);
    }
    const auto record = records_.find(index);
    if (record == records_.end()) {
      unmapped(index, "it is not a type this reader describes");
      return std::nullopt;
    }
    const PdbType& type = *record->second;
    if (type.kind == "enum") {
      const auto underlying = map(type.underlying, depth + 1);
      const auto size = size_of(type.underlying, depth + 1);
      if (!underlying || !size) {
        unmapped(index, "its underlying type is not mapped");
        return std::nullopt;
      }
      if (!type.enumerators_complete) {
        unmapped(index, "its enumerators are not all read");
        return std::nullopt;
      }
      TypeDefinition definition;
      definition.id = TypeId(index);
      definition.kind = TypeKind::Enum;
      definition.provenance = TypeProvenance::Pdb;
      definition.name = type.name;
      definition.size = size.value();
      for (const PdbEnumerator& enumerator : type.enumerators) {
        definition.enumerators.push_back(TypeEnumerator{enumerator.name, enumerator.value});
      }
      table_.put(std::move(definition));
      return TypeId(index);
    }
    if (!type.members_complete) {
      unmapped(index, "its fields are not all read");
      return std::nullopt;
    }
    if (type.vftables.size() > 1) {
      for (const PdbVfTable& vftable : type.vftables) {
        if (!vftable.offset_known) {
          unmapped(index, "it has several vfptrs whose offsets the field list does not state");
          return std::nullopt;
        }
      }
    }
    TypeDefinition definition;
    definition.id = TypeId(index);
    definition.kind = type.kind == "union" ? TypeKind::Union : TypeKind::Struct;
    definition.provenance = TypeProvenance::Pdb;
    definition.name = type.name;
    definition.size = type.size;
    for (const PdbBase& base : type.bases) {
      if (base.virtual_base) {
        unmapped(index, "it has a virtual base class, whose offset is not fixed");
        return std::nullopt;
      }
      const auto base_type = map(base.type, depth + 1);
      if (!base_type) {
        unmapped(index, "a base class is not mapped");
        return std::nullopt;
      }
      TypeField field;
      field.name = name_of(base.type);
      field.offset = base.offset;
      field.type = base_type.value();
      definition.fields.push_back(std::move(field));
    }
    for (const PdbVfTable& vftable : type.vftables) {
      const auto pointer = map(vftable.type, depth + 1);
      if (!pointer) {
        unmapped(index, "its virtual function table pointer is not mapped");
        return std::nullopt;
      }
      TypeField field;
      field.name = "__vftable";
      // LF_VFUNCTAB does not state the vfptr's offset: the vfptr a class introduces is at its
      // address point (offset 0). LF_VFUNCOFF states it.
      field.offset = vftable.offset;
      field.type = pointer.value();
      definition.fields.push_back(std::move(field));
    }
    for (const PdbMember& member : type.members) {
      const auto member_type = map(member.type, depth + 1);
      if (!member_type) {
        unmapped(index, "field '" + member.name + "' has a type that is not mapped");
        return std::nullopt;
      }
      TypeField field;
      field.name = member.name;
      field.offset = member.offset;
      field.type = member_type.value();
      definition.fields.push_back(std::move(field));
    }
    // Bases, vfptrs and members come from different parts of the field list: lay them out in
    // address order, as a reader of the layout expects.
    std::stable_sort(
        definition.fields.begin(), definition.fields.end(),
        [](const TypeField& left, const TypeField& right) { return left.offset < right.offset; });
    table_.put(std::move(definition));
    return TypeId(index);
  }

  std::optional<TypeId> map_derived(const PdbDerived& derived, int depth) {
    if (derived.kind == "pointer" || derived.kind == "reference") {
      // A C++ reference is laid out as a pointer, so it is kept as one. A vftable pointer is
      // opaque: its slots are function pointers, so it maps as void *.
      const std::optional<TypeId> target = vtshapes_.count(resolve(derived.referent)) != 0
                                               ? std::optional<TypeId>(TypeId{})
                                               : map(derived.referent, depth + 1);
      if (!target || derived.size == 0) {
        unmapped(derived.index, "its target is not mapped");
        return std::nullopt;
      }
      TypeDefinition definition;
      definition.id = TypeId(derived.index);
      definition.kind = TypeKind::Pointer;
      definition.provenance = TypeProvenance::Pdb;
      definition.size = derived.size;
      definition.target = target.value();
      table_.put(std::move(definition));
      return TypeId(derived.index);
    }
    if (derived.kind == "array") {
      const auto element = map(derived.referent, depth + 1);
      const auto element_size = size_of(derived.referent, depth + 1);
      if (!element || !element_size || derived.size % element_size.value() != 0) {
        unmapped(derived.index,
                 "its element type is not mapped, or the size is not a multiple of it");
        return std::nullopt;
      }
      TypeDefinition definition;
      definition.id = TypeId(derived.index);
      definition.kind = TypeKind::Array;
      definition.provenance = TypeProvenance::Pdb;
      definition.target = element.value();
      definition.count = derived.size / element_size.value();
      table_.put(std::move(definition));
      return TypeId(derived.index);
    }
    if (derived.kind == "procedure") {
      const auto returns = map(derived.referent, depth + 1);
      if (!returns) {
        unmapped(derived.index, "its return type is not mapped");
        return std::nullopt;
      }
      TypeDefinition definition;
      definition.id = TypeId(derived.index);
      definition.kind = TypeKind::Function;
      definition.provenance = TypeProvenance::Pdb;
      definition.target = returns.value();
      for (std::size_t i = 0; i < derived.arguments.size(); ++i) {
        const std::uint32_t argument = derived.arguments[i];
        if (argument == 0 && i + 1 == derived.arguments.size()) {
          definition.variadic = true;  // T_NOTYPE closes a variable argument list
          break;
        }
        const auto parameter = map(argument, depth + 1);
        if (!parameter) {
          unmapped(derived.index, "a parameter type is not mapped");
          return std::nullopt;
        }
        TypeField field;
        field.type = parameter.value();
        definition.fields.push_back(std::move(field));
      }
      table_.put(std::move(definition));
      return TypeId(derived.index);
    }
    if (derived.kind == "member function") {
      const auto returns = map(derived.referent, depth + 1);
      if (!returns) {
        unmapped(derived.index, "its return type is not mapped");
        return std::nullopt;
      }
      TypeDefinition definition;
      definition.id = TypeId(derived.index);
      definition.kind = TypeKind::Function;
      definition.provenance = TypeProvenance::Pdb;
      const auto name = method_names_.find(derived.index);
      if (name != method_names_.end()) {
        definition.name = name->second;
      }
      definition.target = returns.value();
      std::vector<std::uint32_t> parameters;
      if (derived.this_type != 0) {
        parameters.push_back(derived.this_type);  // the implicit object argument
      }
      parameters.insert(parameters.end(), derived.arguments.begin(), derived.arguments.end());
      for (std::size_t i = 0; i < parameters.size(); ++i) {
        const std::uint32_t parameter = parameters[i];
        if (parameter == 0 && i + 1 == parameters.size()) {
          definition.variadic = true;  // T_NOTYPE closes a variable argument list
          break;
        }
        const auto parameter_type = map(parameter, depth + 1);
        if (!parameter_type) {
          unmapped(derived.index, "a parameter type is not mapped");
          return std::nullopt;
        }
        TypeField field;
        field.type = parameter_type.value();
        definition.fields.push_back(std::move(field));
      }
      table_.put(std::move(definition));
      return TypeId(derived.index);
    }
    unmapped(derived.index, "a pointer to a member is not mapped");
    return std::nullopt;
  }

  const PdbInfo& info_;
  std::vector<Diagnostic>* unmapped_;
  TypeTable table_;
  std::map<std::uint32_t, const PdbType*> records_;
  std::map<std::uint32_t, const PdbDerived*> derived_;
  std::map<std::uint32_t, std::uint32_t> forward_to_complete_;
  std::set<std::uint32_t> vtshapes_;
  std::map<std::uint32_t, std::string> method_names_;
  std::map<std::uint32_t, std::optional<TypeId>> memo_;
  std::set<std::uint32_t> in_progress_;
};

}  // namespace

TypeTable types_from_pdb(const PdbInfo& info, std::vector<Diagnostic>* unmapped) {
  PdbMapper mapper(info, unmapped);
  return mapper.run();
}

}  // namespace donkey
