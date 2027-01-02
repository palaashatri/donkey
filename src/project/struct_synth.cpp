#include "donkey/project/struct_synth.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

bool is_c_keyword(std::string_view name) noexcept {
  static constexpr std::string_view kKeywords[] = {
      "auto",       "break",     "case",           "char",
      "const",      "continue",  "default",        "do",
      "double",     "else",      "enum",           "extern",
      "float",      "for",       "goto",           "if",
      "inline",     "int",       "long",           "register",
      "restrict",   "return",    "short",          "signed",
      "sizeof",     "static",    "struct",         "switch",
      "typedef",    "union",     "unsigned",       "void",
      "volatile",   "while",     "_Alignas",       "_Alignof",
      "_Atomic",    "_Bool",     "_Complex",       "_Generic",
      "_Imaginary", "_Noreturn", "_Static_assert", "_Thread_local",
  };
  for (std::string_view kw : kKeywords) {
    if (name == kw) {
      return true;
    }
  }
  return false;
}

bool is_valid_c_ident(std::string_view name) {
  if (name.empty() || name.size() > 128 || is_c_keyword(name)) {
    return false;
  }
  const char f = name.front();
  if (!((f >= 'A' && f <= 'Z') || (f >= 'a' && f <= 'z') || f == '_')) {
    return false;
  }
  for (char ch : name) {
    const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '_';
    if (!ok) {
      return false;
    }
  }
  return true;
}

std::string hex_offset(std::uint64_t value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "0x%llx", static_cast<unsigned long long>(value));
  return buf;
}

bool is_boolean_type_name(std::string_view name) noexcept {
  return name == "_Bool" || name == "bool";
}

TypeId ensure_uint_type(TypeTable& table, std::uint64_t width) {
  for (const TypeDefinition& def : table.list()) {
    if (def.kind == TypeKind::Integer && !def.is_signed && !def.local && !def.typedef_named &&
        !def.name.empty() && !is_boolean_type_name(def.name) && def.size == width &&
        (def.alignment == 0 || def.alignment == width)) {
      return def.id;
    }
  }
  TypeDefinition def;
  def.id = table.next_id();
  def.kind = TypeKind::Integer;
  def.name = "uint" + std::to_string(width * 8) + "_t";
  def.provenance = TypeProvenance::Inferred;
  def.size = width;
  def.is_signed = false;
  table.put(def);
  return def.id;
}

TypeId ensure_byte_array(TypeTable& table, TypeId u8_id, std::uint64_t count,
                         std::map<std::uint64_t, TypeId>& cache) {
  const auto it = cache.find(count);
  if (it != cache.end()) {
    return it->second;
  }
  TypeDefinition arr;
  arr.id = table.next_id();
  arr.kind = TypeKind::Array;
  arr.provenance = TypeProvenance::Inferred;
  arr.target = u8_id;
  arr.count = count;
  arr.count_known = true;
  arr.size = count;
  table.put(arr);
  cache.emplace(count, arr.id);
  return arr.id;
}

}  // namespace

Result<StructSynthResult> synthesize_struct_type(TypeTable& table, std::string_view struct_name,
                                                 std::span<const ObservedFieldAccess> accesses,
                                                 const StructSynthOptions& options) {
  if (!is_valid_c_ident(struct_name)) {
    return Diagnostic::make(Status::InvalidInput, "struct_synth.invalid_name",
                            "struct name must be a valid C identifier (1..128 chars)");
  }
  for (const TypeDefinition& existing : table.list()) {
    if (existing.local || existing.typedef_named) {
      continue;
    }
    if ((existing.kind == TypeKind::Struct || existing.kind == TypeKind::Union ||
         existing.kind == TypeKind::Enum) &&
        existing.name == struct_name) {
      return Diagnostic::make(
          Status::InvalidInput, "struct_synth.tag_conflict",
          "tag '" + std::string(struct_name) + "' already exists in the type table");
    }
  }
  if (accesses.empty()) {
    return Diagnostic::make(Status::InvalidInput, "struct_synth.empty",
                            "at least one observed field access is required");
  }
  if (accesses.size() > options.max_fields) {
    return Diagnostic::make(Status::ResourceLimit, "struct_synth.too_many_fields",
                            "observed field access count exceeds max_fields");
  }

  struct NormAccess {
    std::uint64_t offset = 0;
    std::uint8_t width = 0;
    std::string name;
  };
  std::vector<NormAccess> norm;
  norm.reserve(accesses.size());
  for (const ObservedFieldAccess& a : accesses) {
    if (a.offset < 0) {
      return Diagnostic::make(Status::InvalidInput, "struct_synth.negative_offset",
                              "negative field offset is not supported in struct synthesis");
    }
    if (a.width != 1 && a.width != 2 && a.width != 4 && a.width != 8) {
      return Diagnostic::make(Status::InvalidInput, "struct_synth.unsupported_width",
                              "field width must be 1, 2, 4, or 8 bytes");
    }
    if (!a.name.empty() && !is_valid_c_ident(a.name)) {
      return Diagnostic::make(Status::InvalidInput, "struct_synth.invalid_field_name",
                              "field name '" + a.name + "' is not a valid C identifier");
    }
    std::uint64_t end = 0;
    if (checked::add_overflow(static_cast<std::uint64_t>(a.offset), a.width, end) ||
        end > options.max_struct_size) {
      return Diagnostic::make(Status::ResourceLimit, "struct_synth.too_large",
                              "field extends past max_struct_size");
    }
    norm.push_back({static_cast<std::uint64_t>(a.offset), a.width, a.name});
  }

  std::sort(norm.begin(), norm.end(), [](const NormAccess& a, const NormAccess& b) {
    if (a.offset != b.offset) {
      return a.offset < b.offset;
    }
    if (a.width != b.width) {
      return a.width < b.width;
    }
    return a.name > b.name;  // Prefer named access over unnamed when coalescing.
  });

  // Coalesce identical (offset, width) accesses and reject any overlap.
  std::vector<NormAccess> unique_accesses;
  unique_accesses.reserve(norm.size());
  for (const NormAccess& item : norm) {
    if (!unique_accesses.empty()) {
      const NormAccess& prev = unique_accesses.back();
      if (prev.offset == item.offset && prev.width == item.width) {
        continue;
      }
      if (item.offset < prev.offset + prev.width) {
        return Diagnostic::make(Status::InvalidInput, "struct_synth.overlapping_fields",
                                "overlapping field accesses at offset " + hex_offset(item.offset));
      }
    }
    unique_accesses.push_back(item);
  }

  // Stage all modifications into a copy so `table` is unchanged on any validation error.
  TypeTable staged = table;
  const TypeId u8_id = ensure_uint_type(staged, 1);
  const std::array<TypeId, 4> uint_ids = {
      u8_id,
      ensure_uint_type(staged, 2),
      ensure_uint_type(staged, 4),
      ensure_uint_type(staged, 8),
  };
  auto scalar_for_width = [&](std::uint8_t w) -> TypeId {
    switch (w) {
      case 1:
        return uint_ids[0];
      case 2:
        return uint_ids[1];
      case 4:
        return uint_ids[2];
      default:
        return uint_ids[3];
    }
  };

  std::map<std::uint64_t, TypeId> byte_array_cache;
  std::set<std::string> used_names;
  auto unique_name = [&](const std::string& base) {
    if (used_names.insert(base).second) {
      return base;
    }
    for (std::size_t suffix = 1;; ++suffix) {
      std::string cand = base + "_" + std::to_string(suffix);
      if (used_names.insert(cand).second) {
        return cand;
      }
    }
  };

  TypeDefinition st;
  st.kind = TypeKind::Struct;
  st.name = std::string(struct_name);
  st.provenance = TypeProvenance::Inferred;
  st.complete = true;

  std::uint64_t cursor = 0;
  std::uint64_t max_align = 1;
  std::size_t padding_count = 0;
  for (const NormAccess& a : unique_accesses) {
    const bool aligned = (a.offset % a.width) == 0;
    const std::uint64_t field_align = aligned ? a.width : 1U;
    if (cursor < a.offset) {
      if (options.insert_gap_padding) {
        const std::uint64_t gap = a.offset - cursor;
        TypeField pad;
        pad.name = unique_name("pad_" + hex_offset(cursor));
        pad.offset = cursor;
        pad.type = gap == 1 ? u8_id : ensure_byte_array(staged, u8_id, gap, byte_array_cache);
        st.fields.push_back(std::move(pad));
        ++padding_count;
        cursor = a.offset;
      } else {
        std::uint64_t natural_offset = 0;
        if (!checked::align_up(cursor, field_align, natural_offset) || natural_offset < a.offset) {
          return Diagnostic::make(Status::InvalidInput, "struct_synth.unrepresentable_gap",
                                  "gap before offset " + hex_offset(a.offset) +
                                      " cannot be represented in C layout without "
                                      "insert_gap_padding");
        }
        cursor = a.offset;
      }
    }
    TypeField field;
    field.name = unique_name(a.name.empty() ? ("field_" + hex_offset(a.offset)) : a.name);
    field.offset = a.offset;
    if (aligned) {
      field.type = scalar_for_width(a.width);
      max_align = std::max<std::uint64_t>(max_align, a.width);
    } else {
      field.type = ensure_byte_array(staged, u8_id, a.width, byte_array_cache);
    }
    st.fields.push_back(std::move(field));
    cursor = a.offset + a.width;
  }

  std::uint64_t final_size = 0;
  if (!checked::align_up(cursor, max_align, final_size) || final_size > options.max_struct_size) {
    return Diagnostic::make(Status::ResourceLimit, "struct_synth.too_large",
                            "aligned synthesized struct exceeds max_struct_size");
  }
  st.size = final_size;
  st.id = staged.next_id();
  const TypeId struct_id = st.id;
  staged.put(std::move(st));

  auto valid = staged.validate();
  if (!valid) {
    return valid.diagnostic();
  }

  table = std::move(staged);
  StructSynthResult res;
  res.struct_id = struct_id;
  res.size = final_size;
  res.field_count = unique_accesses.size();
  res.padding_count = padding_count;
  return res;
}

}  // namespace donkey
