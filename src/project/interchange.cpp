#include "donkey/project/interchange.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "donkey/core/checked.h"
#include "donkey/core/json.h"
#include "donkey/core/version.h"

namespace donkey {
namespace {

constexpr std::uint64_t kMaxStoredInt =
    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
constexpr std::size_t kMaxAnnotationLength = 4096;
constexpr std::size_t kMaxLocalNameBytes = 128;
constexpr std::size_t kMaxLocalTypeBytes = 65536;
constexpr std::size_t kMaxMetadataBytes = 4096;
constexpr std::size_t kMaxTypeNameBytes = 4096;
constexpr std::size_t kMaxShapePairs = 250'000;
constexpr std::string_view kLocalTypeDeclaratorText = "__donkey_local_type__";
constexpr std::string_view kInterchangeToolName = "donkey";

template <typename T>
Result<T> invalid(std::string code, std::string message,
                  std::optional<std::uint64_t> offset = std::nullopt) {
  return Result<T>(
      Diagnostic{Status::InvalidInput, std::move(code), std::move(message), std::move(offset)});
}

template <typename T>
Result<T> limit_error(std::string code, std::string message) {
  return Result<T>(
      Diagnostic{Status::ResourceLimit, std::move(code), std::move(message), std::nullopt});
}

std::string format_hex(std::uint64_t value) {
  std::array<char, 18> buffer{};
  buffer[0] = '0';
  buffer[1] = 'x';
  auto [end, ec] = std::to_chars(buffer.data() + 2, buffer.data() + buffer.size(), value, 16);
  if (ec != std::errc()) {
    return "0x0";
  }
  return std::string(buffer.data(), static_cast<std::size_t>(end - buffer.data()));
}

std::string format_u64(std::uint64_t value) {
  std::array<char, 24> buffer{};
  auto [end, ec] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 10);
  if (ec != std::errc()) {
    return "0";
  }
  return std::string(buffer.data(), static_cast<std::size_t>(end - buffer.data()));
}

std::string format_i64(std::int64_t value) {
  std::array<char, 24> buffer{};
  auto [end, ec] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 10);
  if (ec != std::errc()) {
    return "0";
  }
  return std::string(buffer.data(), static_cast<std::size_t>(end - buffer.data()));
}

bool contains_nul(std::string_view text) noexcept {
  return text.find('\0') != std::string_view::npos;
}

bool is_lower_hex_sha256(std::string_view text) noexcept {
  if (text.size() != 64) {
    return false;
  }
  for (const char c : text) {
    const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    if (!ok) {
      return false;
    }
  }
  return true;
}

bool parse_hex_u64_strict(std::string_view text, std::uint64_t& out) noexcept {
  if (text.size() < 3 || text[0] != '0' || text[1] != 'x') {
    return false;
  }
  const std::string_view digits = text.substr(2);
  if (digits.empty() || digits.size() > 16 || (digits.size() > 1 && digits[0] == '0')) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : digits) {
    std::uint64_t digit = 0;
    if (c >= '0' && c <= '9') {
      digit = static_cast<std::uint64_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      digit = static_cast<std::uint64_t>(c - 'a' + 10);
    } else {
      return false;
    }
    value = (value << 4U) | digit;
  }
  out = value;
  return true;
}

bool parse_decimal_u64_strict(std::string_view text, std::uint64_t& out) noexcept {
  if (text.empty() || (text.size() > 1 && text[0] == '0')) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    std::uint64_t shifted = 0;
    if (checked::mul_overflow(value, 10U, shifted) ||
        checked::add_overflow(shifted, static_cast<std::uint64_t>(c - '0'), value)) {
      return false;
    }
  }
  out = value;
  return true;
}

bool parse_decimal_i64_strict(std::string_view text, std::int64_t& out) noexcept {
  if (text.empty()) {
    return false;
  }
  const bool negative = text[0] == '-';
  const std::string_view digits = negative ? text.substr(1) : text;
  std::uint64_t magnitude = 0;
  if (!parse_decimal_u64_strict(digits, magnitude)) {
    return false;
  }
  if (negative) {
    constexpr std::uint64_t kMaxNegativeMagnitude = kMaxStoredInt + 1U;
    if (magnitude == 0 || magnitude > kMaxNegativeMagnitude) {
      return false;
    }
    if (magnitude == kMaxNegativeMagnitude) {
      out = std::numeric_limits<std::int64_t>::min();
    } else {
      out = -static_cast<std::int64_t>(magnitude);
    }
    return true;
  }
  if (magnitude > kMaxStoredInt) {
    return false;
  }
  out = static_cast<std::int64_t>(magnitude);
  return true;
}

bool is_identifier_char(char c, bool first) noexcept {
  const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
  const bool digit = c >= '0' && c <= '9';
  return letter || (digit && !first);
}

bool local_name_valid(std::string_view name) noexcept {
  if (name.empty() || name.size() > kMaxLocalNameBytes) {
    return false;
  }
  for (std::size_t i = 0; i < name.size(); ++i) {
    if (!is_identifier_char(name[i], i == 0)) {
      return false;
    }
  }
  return true;
}

bool local_type_valid(std::string_view type) noexcept {
  if (type.empty() || type.size() > kMaxLocalTypeBytes) {
    return false;
  }
  std::size_t declarators = 0;
  for (std::size_t i = 0; i < type.size(); ++i) {
    const auto byte = static_cast<unsigned char>(type[i]);
    if (byte < 0x20U || byte >= 0x7fU) {
      return false;
    }
    if (i + kLocalTypeDeclaratorText.size() <= type.size() &&
        type.substr(i, kLocalTypeDeclaratorText.size()) == kLocalTypeDeclaratorText) {
      ++declarators;
      i += kLocalTypeDeclaratorText.size() - 1;
    }
  }
  return declarators == 1;
}

std::optional<AnnotationKind> parse_annotation_kind(std::string_view name) noexcept {
  if (name == "rename") {
    return AnnotationKind::Rename;
  }
  if (name == "comment") {
    return AnnotationKind::Comment;
  }
  if (name == "bookmark") {
    return AnnotationKind::Bookmark;
  }
  if (name == "function") {
    return AnnotationKind::FunctionStart;
  }
  if (name == "code") {
    return AnnotationKind::CodeStart;
  }
  if (name == "data") {
    return AnnotationKind::DataRange;
  }
  return std::nullopt;
}

std::optional<TypeKind> parse_type_kind(std::string_view name) noexcept {
  if (name == "void") {
    return TypeKind::Void;
  }
  if (name == "integer") {
    return TypeKind::Integer;
  }
  if (name == "float") {
    return TypeKind::Float;
  }
  if (name == "pointer") {
    return TypeKind::Pointer;
  }
  if (name == "array") {
    return TypeKind::Array;
  }
  if (name == "struct") {
    return TypeKind::Struct;
  }
  if (name == "union") {
    return TypeKind::Union;
  }
  if (name == "enum") {
    return TypeKind::Enum;
  }
  if (name == "typedef") {
    return TypeKind::Typedef;
  }
  if (name == "function") {
    return TypeKind::Function;
  }
  return std::nullopt;
}

std::optional<TypeProvenance> parse_type_provenance(std::string_view name) noexcept {
  if (name == "user") {
    return TypeProvenance::User;
  }
  if (name == "dwarf") {
    return TypeProvenance::Dwarf;
  }
  if (name == "pdb") {
    return TypeProvenance::Pdb;
  }
  if (name == "inferred") {
    return TypeProvenance::Inferred;
  }
  if (name == "library") {
    return TypeProvenance::Library;
  }
  return std::nullopt;
}

const char* type_application_kind_name(TypeApplicationKind kind) noexcept {
  return kind == TypeApplicationKind::FunctionPrototype ? "prototype" : "data";
}

std::optional<TypeApplicationKind> parse_type_application_kind(std::string_view name) noexcept {
  if (name == "prototype") {
    return TypeApplicationKind::FunctionPrototype;
  }
  if (name == "data") {
    return TypeApplicationKind::DataSlot;
  }
  return std::nullopt;
}

bool check_exact_keys(const JsonValue& object, std::initializer_list<std::string_view> allowed,
                      std::string& error_message) {
  if (!object.is_object()) {
    error_message = "expected a JSON object";
    return false;
  }
  for (const std::string& key : object.keys) {
    if (std::find(allowed.begin(), allowed.end(), std::string_view(key)) == allowed.end()) {
      error_message = "unexpected field '" + key + "'";
      return false;
    }
  }
  for (const std::string_view required : allowed) {
    if (object.find(required) == nullptr) {
      error_message = "missing required field '" + std::string(required) + "'";
      return false;
    }
  }
  return true;
}

bool read_string(const JsonValue& object, std::string_view key, std::size_t max_bytes,
                 std::string& out, std::string& error_message) {
  const JsonValue* value = object.find(key);
  if (value == nullptr || !value->is_string()) {
    error_message = "field '" + std::string(key) + "' must be a string";
    return false;
  }
  if (value->text.size() > max_bytes) {
    error_message = "field '" + std::string(key) + "' exceeds maximum length";
    return false;
  }
  if (contains_nul(value->text)) {
    error_message = "field '" + std::string(key) + "' must not contain NUL bytes";
    return false;
  }
  out = value->text;
  return true;
}

bool read_bool(const JsonValue& object, std::string_view key, bool& out,
               std::string& error_message) {
  const JsonValue* value = object.find(key);
  if (value == nullptr || !value->is_bool()) {
    error_message = "field '" + std::string(key) + "' must be a boolean";
    return false;
  }
  out = value->boolean;
  return true;
}

bool read_u64(const JsonValue& object, std::string_view key, std::uint64_t& out,
              std::string& error_message) {
  const JsonValue* value = object.find(key);
  if (value == nullptr || !value->is_number() || !parse_decimal_u64_strict(value->text, out)) {
    error_message = "field '" + std::string(key) + "' must be an unsigned decimal integer";
    return false;
  }
  return true;
}

bool read_i64(const JsonValue& object, std::string_view key, std::int64_t& out,
              std::string& error_message) {
  const JsonValue* value = object.find(key);
  if (value == nullptr || !value->is_number() || !parse_decimal_i64_strict(value->text, out)) {
    error_message = "field '" + std::string(key) + "' must be a signed 64-bit decimal integer";
    return false;
  }
  return true;
}

bool read_hex_address(const JsonValue& object, std::string_view key, std::uint64_t& out,
                      std::string& error_message) {
  const JsonValue* value = object.find(key);
  if (value == nullptr || !value->is_string() || !parse_hex_u64_strict(value->text, out)) {
    error_message = "field '" + std::string(key) + "' must be a lowercase 0x hex address";
    return false;
  }
  if (out > kMaxStoredInt) {
    error_message = "field '" + std::string(key) + "' exceeds project storage integer range";
    return false;
  }
  return true;
}

bool read_array(const JsonValue& object, std::string_view key, const JsonValue*& out,
                std::string& error_message) {
  const JsonValue* value = object.find(key);
  if (value == nullptr || !value->is_array()) {
    error_message = "field '" + std::string(key) + "' must be an array";
    return false;
  }
  out = value;
  return true;
}

void sort_bundle(AnnotationBundle& bundle) {
  std::sort(bundle.annotations.begin(), bundle.annotations.end(),
            [](const Annotation& a, const Annotation& b) {
              return std::make_tuple(a.address, std::string_view(annotation_kind_name(a.kind))) <
                     std::make_tuple(b.address, std::string_view(annotation_kind_name(b.kind)));
            });
  std::sort(bundle.local_names.begin(), bundle.local_names.end(),
            [](const LocalName& a, const LocalName& b) {
              return std::tie(a.function_address, a.variable) <
                     std::tie(b.function_address, b.variable);
            });
  std::sort(bundle.local_types.begin(), bundle.local_types.end(),
            [](const LocalType& a, const LocalType& b) {
              return std::tie(a.function_address, a.variable) <
                     std::tie(b.function_address, b.variable);
            });
  std::sort(bundle.type_libraries.begin(), bundle.type_libraries.end(),
            [](const TypeLibraryRecord& a, const TypeLibraryRecord& b) { return a.id < b.id; });
  std::sort(
      bundle.type_applications.begin(), bundle.type_applications.end(),
      [](const TypeApplication& a, const TypeApplication& b) {
        return std::make_tuple(a.address, std::string_view(type_application_kind_name(a.kind))) <
               std::make_tuple(b.address, std::string_view(type_application_kind_name(b.kind)));
      });
}

/// Coinductive structural equality between types in two tables (matching `ShapeComparer` in
/// `src/project/types.cpp`). Bounded by `kMaxShapePairs` so pathological graphs return false
/// (keeping both types) instead of looping or exhausting memory.
class CrossTableTypeComparer {
 public:
  CrossTableTypeComparer(const TypeTable& left, const TypeTable& right)
      : left_(left), right_(right) {}

  bool same(TypeId a, TypeId b) {
    seen_.clear();
    budget_ = kMaxShapePairs;
    std::vector<std::pair<TypeId, TypeId>> stack;
    stack.emplace_back(a, b);
    while (!stack.empty()) {
      const auto [cur_a, cur_b] = stack.back();
      stack.pop_back();
      if (!cur_a.valid() || !cur_b.valid()) {
        if (cur_a.valid() != cur_b.valid()) {
          return false;
        }
        continue;
      }
      if (!seen_.insert({cur_a.value(), cur_b.value()}).second) {
        continue;
      }
      if (budget_ == 0) {
        return false;
      }
      --budget_;
      const TypeDefinition* x = left_.find(cur_a);
      const TypeDefinition* y = right_.find(cur_b);
      if (x == nullptr || y == nullptr) {
        if (x != y) {
          return false;
        }
        continue;
      }
      if (x->kind != y->kind || x->name != y->name || x->size != y->size ||
          x->is_signed != y->is_signed || x->count != y->count ||
          x->count_known != y->count_known || x->variadic != y->variadic ||
          x->alignment != y->alignment || x->complete != y->complete || x->local != y->local ||
          x->typedef_named != y->typedef_named) {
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
            f.bit_size != g.bit_size || f.padding != g.padding) {
          return false;
        }
        stack.emplace_back(f.type, g.type);
      }
      stack.emplace_back(x->target, y->target);
    }
    return true;
  }

 private:
  const TypeTable& left_;
  const TypeTable& right_;
  std::set<std::pair<std::uint64_t, std::uint64_t>> seen_;
  std::size_t budget_ = kMaxShapePairs;
};

using TypeLibraryIdentity = std::tuple<std::string, std::string, std::string, std::string>;

TypeLibraryIdentity type_library_identity(const TypeLibraryRecord& record) {
  return std::make_tuple(record.library, record.library_version, record.architecture,
                         record.body_sha256);
}

std::string format_type_application_summary(TypeId type_id, TypeProvenance source) {
  return "type_id=" + format_u64(type_id.value()) + ",source=" + type_provenance_name(source);
}

std::string format_type_summary(const TypeDefinition& type) {
  std::string out = type_kind_name(type.kind);
  if (!type.name.empty()) {
    out += " ";
    out += type.name;
  }
  return out;
}

void append_import_items_json(std::string& out, const std::vector<AnnotationImportItem>& items) {
  out += "[";
  for (std::size_t i = 0; i < items.size(); ++i) {
    const AnnotationImportItem& item = items[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {";
    out += "\"address\": " + (item.address.has_value() ? json_quote_utf8(format_hex(*item.address))
                                                       : std::string("null"));
    out +=
        ", \"existing_value\": " +
        (item.existing_value.empty() ? std::string("null") : json_quote_utf8(item.existing_value));
    out += ", \"key\": " + (item.key.empty() ? std::string("null") : json_quote_utf8(item.key));
    out += ", \"kind\": " + json_quote_utf8(item.kind);
    out += ", \"reason\": " +
           (item.reason.empty() ? std::string("null") : json_quote_utf8(item.reason));
    out += ", \"source_id\": " +
           (item.source_id.has_value() ? format_u64(*item.source_id) : std::string("null"));
    out += ", \"target_id\": " +
           (item.target_id.has_value() ? format_u64(*item.target_id) : std::string("null"));
    out +=
        ", \"value\": " + (item.value.empty() ? std::string("null") : json_quote_utf8(item.value));
    out += "}";
  }
  out += items.empty() ? "]" : "\n  ]";
}

Result<AnnotationImportReport> plan_and_apply_import(Project& project, std::int64_t image_id,
                                                     const AnnotationBundle& bundle, bool apply) {
  auto images = project.images();
  if (!images) {
    return Result<AnnotationImportReport>(images.diagnostic());
  }
  const ProjectImage* target_image = nullptr;
  for (const ProjectImage& image : images.value()) {
    if (image.id == image_id) {
      target_image = &image;
      break;
    }
  }
  if (target_image == nullptr) {
    return invalid<AnnotationImportReport>("project.image_not_found",
                                           "no image with id " + format_i64(image_id));
  }
  if (target_image->sha256 != bundle.image.sha256) {
    return invalid<AnnotationImportReport>("interchange.sha256_mismatch",
                                           "bundle image sha256 '" + bundle.image.sha256 +
                                               "' does not match project image sha256 '" +
                                               target_image->sha256 + "'");
  }

  auto existing_annotations = project.annotations(image_id);
  if (!existing_annotations) {
    return Result<AnnotationImportReport>(existing_annotations.diagnostic());
  }
  auto existing_local_names = project.local_names(image_id);
  if (!existing_local_names) {
    return Result<AnnotationImportReport>(existing_local_names.diagnostic());
  }
  auto existing_local_types = project.local_types(image_id);
  if (!existing_local_types) {
    return Result<AnnotationImportReport>(existing_local_types.diagnostic());
  }
  auto existing_type_libraries = project.type_libraries();
  if (!existing_type_libraries) {
    return Result<AnnotationImportReport>(existing_type_libraries.diagnostic());
  }
  auto existing_types = project.types();
  if (!existing_types) {
    return Result<AnnotationImportReport>(existing_types.diagnostic());
  }
  auto existing_type_apps = project.type_applications(image_id);
  if (!existing_type_apps) {
    return Result<AnnotationImportReport>(existing_type_apps.diagnostic());
  }

  AnnotationImportReport report;
  report.image_id = image_id;
  report.image_sha256 = target_image->sha256;
  report.bundle_sha256 = bundle.image.sha256;

  // Type library records: never fabricate `.dtl` records without the library archive.
  std::map<TypeLibraryIdentity, std::int64_t> dest_lib_by_identity;
  for (const TypeLibraryRecord& record : existing_type_libraries.value()) {
    dest_lib_by_identity.emplace(type_library_identity(record), record.id);
  }
  std::map<std::int64_t, std::int64_t> bundle_lib_to_dest_lib;
  for (const TypeLibraryRecord& record : bundle.type_libraries) {
    AnnotationImportItem item;
    item.kind = "type_library";
    item.source_id = static_cast<std::uint64_t>(record.id);
    item.key = record.library;
    item.value = record.library_version + " (" + record.architecture + ")";
    const auto found = dest_lib_by_identity.find(type_library_identity(record));
    if (found != dest_lib_by_identity.end()) {
      item.outcome = AnnotationImportOutcome::SkippedIdentical;
      item.target_id = static_cast<std::uint64_t>(found->second);
      item.reason = "already_present";
      bundle_lib_to_dest_lib.emplace(record.id, found->second);
      report.skipped_identical.push_back(std::move(item));
    } else {
      item.outcome = AnnotationImportOutcome::Rejected;
      item.reason = "type_library_not_loaded";
      report.rejected.push_back(std::move(item));
    }
  }

  // Merge types without clobbering existing types.
  const TypeTable& dest_types = existing_types.value();
  TypeTable merged_types = dest_types;
  std::map<std::tuple<std::string, std::uint64_t, TypeKind>, std::vector<TypeId>> existing_buckets;
  std::uint64_t max_existing_id = 0;
  for (const TypeDefinition& def : dest_types.list()) {
    existing_buckets[std::make_tuple(def.name, def.size, def.kind)].push_back(def.id);
    max_existing_id = std::max(max_existing_id, def.id.value());
  }

  const std::vector<TypeDefinition> imported_types = bundle.types.list();
  std::uint64_t max_imported_id = 0;
  for (const TypeDefinition& def : imported_types) {
    max_imported_id = std::max(max_imported_id, def.id.value());
  }
  const std::uint64_t max_used_id = std::max(max_existing_id, max_imported_id);
  std::uint64_t next_fresh_id = max_used_id;

  CrossTableTypeComparer comparer(bundle.types, dest_types);
  std::map<TypeId, TypeId> type_id_map;
  std::vector<std::pair<const TypeDefinition*, TypeId>> types_to_add;

  for (const TypeDefinition& def : imported_types) {
    std::optional<TypeId> matched_id;
    if (dest_types.find(def.id) != nullptr && comparer.same(def.id, def.id)) {
      matched_id = def.id;
    } else {
      const auto bucket = existing_buckets.find(std::make_tuple(def.name, def.size, def.kind));
      if (bucket != existing_buckets.end()) {
        for (const TypeId candidate : bucket->second) {
          if (comparer.same(def.id, candidate)) {
            matched_id = candidate;
            break;
          }
        }
      }
    }

    if (matched_id.has_value()) {
      type_id_map.emplace(def.id, *matched_id);
      AnnotationImportItem item;
      item.outcome = AnnotationImportOutcome::SkippedIdentical;
      item.kind = "type";
      item.source_id = def.id.value();
      item.target_id = matched_id->value();
      item.key = def.name;
      item.value = format_type_summary(def);
      item.reason = "already_present";
      report.skipped_identical.push_back(std::move(item));
      continue;
    }

    TypeId target_id = def.id;
    if (dest_types.find(def.id) != nullptr) {
      if (next_fresh_id >= kMaxStoredInt) {
        return invalid<AnnotationImportReport>(
            "interchange.type_id_overflow",
            "cannot allocate a fresh type id within the storage integer range");
      }
      ++next_fresh_id;
      target_id = TypeId(next_fresh_id);
    }

    type_id_map.emplace(def.id, target_id);
    types_to_add.emplace_back(&def, target_id);

    AnnotationImportItem item;
    item.outcome = AnnotationImportOutcome::Added;
    item.kind = "type";
    item.source_id = def.id.value();
    item.target_id = target_id.value();
    item.key = def.name;
    item.value = format_type_summary(def);
    if (target_id != def.id) {
      item.reason = "remapped_type_id";
    }
    report.added.push_back(std::move(item));
  }

  for (const auto& [source_def, target_id] : types_to_add) {
    TypeDefinition copy = *source_def;
    copy.id = target_id;
    if (copy.target.valid()) {
      const auto mapped = type_id_map.find(copy.target);
      if (mapped == type_id_map.end()) {
        return invalid<AnnotationImportReport>("interchange.dangling_type_ref",
                                               "imported type target could not be remapped");
      }
      copy.target = mapped->second;
    }
    for (TypeField& field : copy.fields) {
      if (field.type.valid()) {
        const auto mapped = type_id_map.find(field.type);
        if (mapped == type_id_map.end()) {
          return invalid<AnnotationImportReport>("interchange.dangling_type_ref",
                                                 "imported type field could not be remapped");
        }
        field.type = mapped->second;
      }
    }
    if (copy.library != 0) {
      const auto mapped_lib = bundle_lib_to_dest_lib.find(copy.library);
      copy.library = mapped_lib != bundle_lib_to_dest_lib.end() ? mapped_lib->second : 0;
    }
    merged_types.put(std::move(copy));
  }

  if (!types_to_add.empty()) {
    if (auto valid = merged_types.validate(); !valid) {
      return Result<AnnotationImportReport>(valid.diagnostic());
    }
  }

  // Annotations.
  std::map<std::pair<AnnotationKind, std::uint64_t>, std::string> existing_ann_map;
  for (const Annotation& ann : existing_annotations.value()) {
    existing_ann_map.emplace(std::make_pair(ann.kind, ann.address), ann.text);
  }
  std::set<std::pair<AnnotationKind, std::uint64_t>> seen_bundle_annotations;
  std::vector<Annotation> annotations_to_add;
  for (const Annotation& ann : bundle.annotations) {
    if (ann.text.empty()) {
      return invalid<AnnotationImportReport>("interchange.invalid_annotation",
                                             "annotation text must not be empty");
    }
    if (ann.kind == AnnotationKind::FunctionStart && ann.text != "define" && ann.text != "remove") {
      return invalid<AnnotationImportReport>(
          "interchange.invalid_annotation",
          "function annotation text must be 'define' or 'remove'");
    }
    if (ann.kind == AnnotationKind::CodeStart && ann.text != "code") {
      return invalid<AnnotationImportReport>("interchange.invalid_annotation",
                                             "code annotation text must be 'code'");
    }
    if (ann.kind == AnnotationKind::DataRange) {
      std::uint64_t element_size = 0;
      std::uint64_t count = 0;
      StringEncoding encoding = StringEncoding::None;
      if (!parse_data_extent(ann.text, element_size, count, encoding)) {
        return invalid<AnnotationImportReport>(
            "interchange.invalid_annotation", "data annotation text '" + ann.text + "' is invalid");
      }
    }
    if (!seen_bundle_annotations.emplace(ann.kind, ann.address).second) {
      return invalid<AnnotationImportReport>("interchange.duplicate_annotation",
                                             "duplicate annotation for kind '" +
                                                 std::string(annotation_kind_name(ann.kind)) +
                                                 "' at " + format_hex(ann.address));
    }
    AnnotationImportItem item;
    item.kind = annotation_kind_name(ann.kind);
    item.address = ann.address;
    item.value = ann.text;
    const auto found = existing_ann_map.find(std::make_pair(ann.kind, ann.address));
    if (found == existing_ann_map.end()) {
      item.outcome = AnnotationImportOutcome::Added;
      annotations_to_add.push_back(ann);
      report.added.push_back(std::move(item));
    } else if (found->second == ann.text) {
      item.outcome = AnnotationImportOutcome::SkippedIdentical;
      item.reason = "already_present";
      report.skipped_identical.push_back(std::move(item));
    } else {
      item.outcome = AnnotationImportOutcome::Conflict;
      item.existing_value = found->second;
      item.reason = "existing_different_value";
      report.conflicts.push_back(std::move(item));
    }
  }

  // Local names.
  std::map<std::pair<std::uint64_t, std::string>, std::string> existing_local_name_map;
  for (const LocalName& ln : existing_local_names.value()) {
    existing_local_name_map.emplace(std::make_pair(ln.function_address, ln.variable), ln.name);
  }
  std::vector<LocalName> local_names_to_add;
  for (const LocalName& ln : bundle.local_names) {
    AnnotationImportItem item;
    item.kind = "local_name";
    item.address = ln.function_address;
    item.key = ln.variable;
    item.value = ln.name;
    const auto found =
        existing_local_name_map.find(std::make_pair(ln.function_address, ln.variable));
    if (found == existing_local_name_map.end()) {
      item.outcome = AnnotationImportOutcome::Added;
      local_names_to_add.push_back(ln);
      report.added.push_back(std::move(item));
    } else if (found->second == ln.name) {
      item.outcome = AnnotationImportOutcome::SkippedIdentical;
      item.reason = "already_present";
      report.skipped_identical.push_back(std::move(item));
    } else {
      item.outcome = AnnotationImportOutcome::Conflict;
      item.existing_value = found->second;
      item.reason = "existing_different_value";
      report.conflicts.push_back(std::move(item));
    }
  }

  // Local types.
  std::map<std::pair<std::uint64_t, std::string>, std::string> existing_local_type_map;
  for (const LocalType& lt : existing_local_types.value()) {
    existing_local_type_map.emplace(std::make_pair(lt.function_address, lt.variable), lt.type);
  }
  std::vector<LocalType> local_types_to_add;
  for (const LocalType& lt : bundle.local_types) {
    AnnotationImportItem item;
    item.kind = "local_type";
    item.address = lt.function_address;
    item.key = lt.variable;
    item.value = lt.type;
    const auto found =
        existing_local_type_map.find(std::make_pair(lt.function_address, lt.variable));
    if (found == existing_local_type_map.end()) {
      item.outcome = AnnotationImportOutcome::Added;
      local_types_to_add.push_back(lt);
      report.added.push_back(std::move(item));
    } else if (found->second == lt.type) {
      item.outcome = AnnotationImportOutcome::SkippedIdentical;
      item.reason = "already_present";
      report.skipped_identical.push_back(std::move(item));
    } else {
      item.outcome = AnnotationImportOutcome::Conflict;
      item.existing_value = found->second;
      item.reason = "existing_different_value";
      report.conflicts.push_back(std::move(item));
    }
  }

  // Type applications.
  std::map<std::pair<TypeApplicationKind, std::uint64_t>, TypeApplication> existing_app_map;
  for (const TypeApplication& app : existing_type_apps.value()) {
    existing_app_map.emplace(std::make_pair(app.kind, app.address), app);
  }
  std::vector<TypeApplication> apps_to_add;
  for (const TypeApplication& app : bundle.type_applications) {
    const auto mapped = type_id_map.find(app.type_id);
    if (mapped == type_id_map.end()) {
      return invalid<AnnotationImportReport>("interchange.dangling_type_ref",
                                             "type application refers to an unknown type id");
    }
    const TypeId target_type_id = mapped->second;
    AnnotationImportItem item;
    item.kind = "type_application";
    item.address = app.address;
    item.source_id = app.type_id.value();
    item.target_id = target_type_id.value();
    item.key = type_application_kind_name(app.kind);
    item.value = format_type_application_summary(target_type_id, app.source);

    const auto found = existing_app_map.find(std::make_pair(app.kind, app.address));
    if (found == existing_app_map.end()) {
      item.outcome = AnnotationImportOutcome::Added;
      TypeApplication remapped = app;
      remapped.type_id = target_type_id;
      apps_to_add.push_back(remapped);
      report.added.push_back(std::move(item));
    } else if (found->second.type_id == target_type_id && found->second.source == app.source) {
      item.outcome = AnnotationImportOutcome::SkippedIdentical;
      item.reason = "already_present";
      report.skipped_identical.push_back(std::move(item));
    } else {
      item.outcome = AnnotationImportOutcome::Conflict;
      item.existing_value =
          format_type_application_summary(found->second.type_id, found->second.source);
      item.reason = "existing_different_value";
      report.conflicts.push_back(std::move(item));
    }
  }

  if (!apply) {
    report.applied = false;
    return report;
  }

  if (!types_to_add.empty()) {
    if (auto written = project.replace_types(merged_types); !written) {
      return Result<AnnotationImportReport>(written.diagnostic());
    }
  }
  for (const Annotation& ann : annotations_to_add) {
    if (auto written = project.set_annotation(image_id, ann.kind, ann.address, ann.text);
        !written) {
      return Result<AnnotationImportReport>(written.diagnostic());
    }
  }
  for (const LocalName& ln : local_names_to_add) {
    if (auto written = project.set_local_name(image_id, ln.function_address, ln.variable, ln.name);
        !written) {
      return Result<AnnotationImportReport>(written.diagnostic());
    }
  }
  for (const LocalType& lt : local_types_to_add) {
    if (auto written = project.set_local_type(image_id, lt.function_address, lt.variable, lt.type);
        !written) {
      return Result<AnnotationImportReport>(written.diagnostic());
    }
  }
  for (const TypeApplication& app : apps_to_add) {
    std::optional<TypeProvenance> kept;
    if (auto written = project.set_type_application(image_id, app.kind, app.address, app.type_id,
                                                    app.source, &kept);
        !written) {
      return Result<AnnotationImportReport>(written.diagnostic());
    }
    if (kept.has_value()) {
      return invalid<AnnotationImportReport>(
          "interchange.concurrent_modification",
          "type application at " + format_hex(app.address) + " changed during import");
    }
  }

  report.applied = true;
  return report;
}

}  // namespace

const char* annotation_import_outcome_name(AnnotationImportOutcome outcome) noexcept {
  switch (outcome) {
    case AnnotationImportOutcome::Added:
      return "added";
    case AnnotationImportOutcome::SkippedIdentical:
      return "skipped_identical";
    case AnnotationImportOutcome::Conflict:
      return "conflict";
    case AnnotationImportOutcome::Rejected:
      return "rejected";
  }
  return "unknown";
}

Result<AnnotationBundle> export_annotations_bundle(const Project& project, std::int64_t image_id) {
  AnnotationBundle bundle;
  Result<void> tx = project.read_transaction([&]() -> Result<void> {
    auto images = project.images();
    if (!images) {
      return Result<void>(images.diagnostic());
    }
    const ProjectImage* target = nullptr;
    for (const ProjectImage& image : images.value()) {
      if (image.id == image_id) {
        target = &image;
        break;
      }
    }
    if (target == nullptr) {
      return invalid<void>("project.image_not_found", "no image with id " + format_i64(image_id));
    }
    if (!is_lower_hex_sha256(target->sha256)) {
      return invalid<void>("interchange.invalid_image",
                           "project image sha256 is not a 64-character lowercase hex digest");
    }

    auto annotations = project.annotations(image_id);
    if (!annotations) {
      return Result<void>(annotations.diagnostic());
    }
    auto local_names = project.local_names(image_id);
    if (!local_names) {
      return Result<void>(local_names.diagnostic());
    }
    auto local_types = project.local_types(image_id);
    if (!local_types) {
      return Result<void>(local_types.diagnostic());
    }
    auto type_libraries = project.type_libraries();
    if (!type_libraries) {
      return Result<void>(type_libraries.diagnostic());
    }
    auto types = project.types();
    if (!types) {
      return Result<void>(types.diagnostic());
    }
    auto type_applications = project.type_applications(image_id);
    if (!type_applications) {
      return Result<void>(type_applications.diagnostic());
    }

    bundle.schema = std::string(kAnnotationInterchangeSchema);
    bundle.tool = std::string(kInterchangeToolName);
    bundle.tool_version = std::string(version());
    bundle.project_schema_version = project.schema_version();
    bundle.image.path = target->path;
    bundle.image.sha256 = target->sha256;
    bundle.image.format = target->format;
    bundle.image.architecture = target->architecture;
    bundle.image.bits = target->bits;
    bundle.image.image_base = target->image_base;
    bundle.image.entry_point = target->entry_point;
    bundle.image.file_size = target->file_size;
    bundle.annotations = std::move(annotations.value());
    bundle.local_names = std::move(local_names.value());
    bundle.local_types = std::move(local_types.value());
    bundle.type_libraries = std::move(type_libraries.value());
    bundle.types = std::move(types.value());
    bundle.type_applications = std::move(type_applications.value());
    return Result<void>();
  });
  if (!tx) {
    return Result<AnnotationBundle>(tx.diagnostic());
  }

  sort_bundle(bundle);
  return bundle;
}

std::string format_annotations_json(const AnnotationBundle& input) {
  AnnotationBundle bundle = input;
  sort_bundle(bundle);

  std::string out;
  out.reserve(1024);
  out += "{\n";

  // Top-level keys in strict alphabetical order for stable Git diffs.
  out += "  \"annotations\": [";
  for (std::size_t i = 0; i < bundle.annotations.size(); ++i) {
    const Annotation& ann = bundle.annotations[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\n";
    out += "      \"address\": " + json_quote_utf8(format_hex(ann.address)) + ",\n";
    out += "      \"kind\": " + json_quote_utf8(annotation_kind_name(ann.kind)) + ",\n";
    out += "      \"text\": " + json_quote_utf8(ann.text) + "\n";
    out += "    }";
  }
  out += bundle.annotations.empty() ? "],\n" : "\n  ],\n";

  out += "  \"image\": {\n";
  out += "    \"architecture\": " + json_quote_utf8(bundle.image.architecture) + ",\n";
  out += "    \"bits\": " + format_u64(bundle.image.bits) + ",\n";
  out += "    \"entry_point\": " + json_quote_utf8(format_hex(bundle.image.entry_point)) + ",\n";
  out += "    \"file_size\": " + format_u64(bundle.image.file_size) + ",\n";
  out += "    \"format\": " + json_quote_utf8(bundle.image.format) + ",\n";
  out += "    \"image_base\": " + json_quote_utf8(format_hex(bundle.image.image_base)) + ",\n";
  out += "    \"path\": " + json_quote_utf8(bundle.image.path) + ",\n";
  out += "    \"sha256\": " + json_quote_utf8(bundle.image.sha256) + "\n";
  out += "  },\n";

  out += "  \"local_names\": [";
  for (std::size_t i = 0; i < bundle.local_names.size(); ++i) {
    const LocalName& ln = bundle.local_names[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\n";
    out +=
        "      \"function_address\": " + json_quote_utf8(format_hex(ln.function_address)) + ",\n";
    out += "      \"name\": " + json_quote_utf8(ln.name) + ",\n";
    out += "      \"variable\": " + json_quote_utf8(ln.variable) + "\n";
    out += "    }";
  }
  out += bundle.local_names.empty() ? "],\n" : "\n  ],\n";

  out += "  \"local_types\": [";
  for (std::size_t i = 0; i < bundle.local_types.size(); ++i) {
    const LocalType& lt = bundle.local_types[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\n";
    out +=
        "      \"function_address\": " + json_quote_utf8(format_hex(lt.function_address)) + ",\n";
    out += "      \"type\": " + json_quote_utf8(lt.type) + ",\n";
    out += "      \"variable\": " + json_quote_utf8(lt.variable) + "\n";
    out += "    }";
  }
  out += bundle.local_types.empty() ? "],\n" : "\n  ],\n";

  out += "  \"project_schema_version\": " + format_i64(bundle.project_schema_version) + ",\n";
  out += "  \"schema\": " +
         json_quote_utf8(bundle.schema.empty() ? std::string(kAnnotationInterchangeSchema)
                                               : bundle.schema) +
         ",\n";
  out += "  \"tool\": " +
         json_quote_utf8(bundle.tool.empty() ? std::string(kInterchangeToolName) : bundle.tool) +
         ",\n";
  out +=
      "  \"tool_version\": " +
      json_quote_utf8(bundle.tool_version.empty() ? std::string(version()) : bundle.tool_version) +
      ",\n";

  out += "  \"type_applications\": [";
  for (std::size_t i = 0; i < bundle.type_applications.size(); ++i) {
    const TypeApplication& app = bundle.type_applications[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\n";
    out += "      \"address\": " + json_quote_utf8(format_hex(app.address)) + ",\n";
    out += "      \"kind\": " + json_quote_utf8(type_application_kind_name(app.kind)) + ",\n";
    out += "      \"source\": " + json_quote_utf8(type_provenance_name(app.source)) + ",\n";
    out += "      \"type_id\": " + format_u64(app.type_id.value()) + "\n";
    out += "    }";
  }
  out += bundle.type_applications.empty() ? "],\n" : "\n  ],\n";

  out += "  \"type_libraries\": [";
  for (std::size_t i = 0; i < bundle.type_libraries.size(); ++i) {
    const TypeLibraryRecord& rec = bundle.type_libraries[i];
    std::vector<std::string> provides = rec.provides;
    std::sort(provides.begin(), provides.end());
    out += i == 0 ? "\n" : ",\n";
    out += "    {\n";
    out += "      \"abi\": " + json_quote_utf8(rec.abi) + ",\n";
    out += "      \"added_types\": " + format_u64(rec.added_types) + ",\n";
    out += "      \"architecture\": " + json_quote_utf8(rec.architecture) + ",\n";
    out += "      \"body_sha256\": " + json_quote_utf8(rec.body_sha256) + ",\n";
    out += "      \"collisions\": " + format_u64(rec.collisions) + ",\n";
    out += "      \"data_model\": " + json_quote_utf8(rec.data_model) + ",\n";
    out += "      \"id\": " + format_i64(rec.id) + ",\n";
    out += "      \"library\": " + json_quote_utf8(rec.library) + ",\n";
    out += "      \"library_version\": " + json_quote_utf8(rec.library_version) + ",\n";
    out += "      \"platform\": " + json_quote_utf8(rec.platform) + ",\n";
    out += "      \"provides\": [";
    for (std::size_t p = 0; p < provides.size(); ++p) {
      out += p == 0 ? "" : ", ";
      out += json_quote_utf8(provides[p]);
    }
    out += "]\n";
    out += "    }";
  }
  out += bundle.type_libraries.empty() ? "],\n" : "\n  ],\n";

  const std::vector<TypeDefinition> types = bundle.types.list();
  out += "  \"types\": [";
  for (std::size_t i = 0; i < types.size(); ++i) {
    const TypeDefinition& def = types[i];
    out += i == 0 ? "\n" : ",\n";
    out += "    {\n";
    out += "      \"alignment\": " + format_u64(def.alignment) + ",\n";
    out += "      \"complete\": " + std::string(def.complete ? "true" : "false") + ",\n";
    out += "      \"count\": " + format_u64(def.count) + ",\n";
    out += "      \"count_known\": " + std::string(def.count_known ? "true" : "false") + ",\n";
    out += "      \"enumerators\": [";
    for (std::size_t e = 0; e < def.enumerators.size(); ++e) {
      const TypeEnumerator& en = def.enumerators[e];
      out += e == 0 ? "\n" : ",\n";
      out += "        {\"name\": " + json_quote_utf8(en.name) +
             ", \"value\": " + format_i64(en.value) + "}";
    }
    out += def.enumerators.empty() ? "],\n" : "\n      ],\n";
    out += "      \"fields\": [";
    for (std::size_t f = 0; f < def.fields.size(); ++f) {
      const TypeField& field = def.fields[f];
      out += f == 0 ? "\n" : ",\n";
      out += "        {\"bit_offset\": " + format_u64(field.bit_offset) +
             ", \"bit_size\": " + format_u64(field.bit_size) +
             ", \"name\": " + json_quote_utf8(field.name) +
             ", \"offset\": " + format_u64(field.offset) +
             ", \"padding\": " + std::string(field.padding ? "true" : "false") +
             ", \"type\": " + format_u64(field.type.value()) + "}";
    }
    out += def.fields.empty() ? "],\n" : "\n      ],\n";
    out += "      \"id\": " + format_u64(def.id.value()) + ",\n";
    out += "      \"is_signed\": " + std::string(def.is_signed ? "true" : "false") + ",\n";
    out += "      \"kind\": " + json_quote_utf8(type_kind_name(def.kind)) + ",\n";
    out += "      \"library\": " + format_i64(def.library) + ",\n";
    out += "      \"local\": " + std::string(def.local ? "true" : "false") + ",\n";
    out += "      \"name\": " + json_quote_utf8(def.name) + ",\n";
    out += "      \"provenance\": " + json_quote_utf8(type_provenance_name(def.provenance)) + ",\n";
    out += "      \"size\": " + format_u64(def.size) + ",\n";
    out += "      \"target\": " + format_u64(def.target.value()) + ",\n";
    out += "      \"typedef_named\": " + std::string(def.typedef_named ? "true" : "false") + ",\n";
    out += "      \"variadic\": " + std::string(def.variadic ? "true" : "false") + "\n";
    out += "    }";
  }
  out += types.empty() ? "]\n" : "\n  ]\n";
  out += "}\n";
  return out;
}

Result<std::string> export_annotations_json(const Project& project, std::int64_t image_id) {
  auto bundle = export_annotations_bundle(project, image_id);
  if (!bundle) {
    return Result<std::string>(bundle.diagnostic());
  }
  return format_annotations_json(bundle.value());
}

static bool is_valid_utf8_bytes(std::string_view text) noexcept {
  std::size_t i = 0;
  while (i < text.size()) {
    const auto b0 = static_cast<unsigned char>(text[i]);
    if (b0 <= 0x7FU) {
      ++i;
      continue;
    }
    if (b0 >= 0xC2U && b0 <= 0xDFU) {
      if (i + 1 >= text.size()) {
        return false;
      }
      const auto b1 = static_cast<unsigned char>(text[i + 1]);
      if ((b1 & 0xC0U) != 0x80U) {
        return false;
      }
      i += 2;
      continue;
    }
    if (b0 >= 0xE0U && b0 <= 0xEFU) {
      if (i + 2 >= text.size()) {
        return false;
      }
      const auto b1 = static_cast<unsigned char>(text[i + 1]);
      const auto b2 = static_cast<unsigned char>(text[i + 2]);
      if ((b1 & 0xC0U) != 0x80U || (b2 & 0xC0U) != 0x80U) {
        return false;
      }
      if (b0 == 0xE0U && b1 < 0xA0U) {
        return false;  // overlong
      }
      if (b0 == 0xEDU && b1 >= 0xA0U) {
        return false;  // UTF-16 surrogate
      }
      i += 3;
      continue;
    }
    if (b0 >= 0xF0U && b0 <= 0xF4U) {
      if (i + 3 >= text.size()) {
        return false;
      }
      const auto b1 = static_cast<unsigned char>(text[i + 1]);
      const auto b2 = static_cast<unsigned char>(text[i + 2]);
      const auto b3 = static_cast<unsigned char>(text[i + 3]);
      if ((b1 & 0xC0U) != 0x80U || (b2 & 0xC0U) != 0x80U || (b3 & 0xC0U) != 0x80U) {
        return false;
      }
      if (b0 == 0xF0U && b1 < 0x90U) {
        return false;  // overlong
      }
      if (b0 == 0xF4U && b1 >= 0x90U) {
        return false;  // > U+10FFFF
      }
      i += 4;
      continue;
    }
    return false;
  }
  return true;
}

Result<AnnotationBundle> parse_annotations_json(std::string_view json,
                                                const AnnotationImportLimits& limits) {
  if (json.size() > limits.max_bytes) {
    return limit_error<AnnotationBundle>("interchange.too_large",
                                         "annotations JSON exceeds maximum byte size");
  }
  if (!is_valid_utf8_bytes(json)) {
    return invalid<AnnotationBundle>("interchange.invalid_utf8",
                                     "annotations JSON is not valid UTF-8");
  }
  JsonLimits json_limits;
  json_limits.max_bytes = limits.max_bytes;
  json_limits.max_depth = limits.max_depth;
  json_limits.max_nodes = limits.max_nodes;
  auto parsed = parse_json(json, json_limits);
  if (!parsed) {
    return Result<AnnotationBundle>(parsed.diagnostic());
  }
  const JsonValue& root = parsed.value();
  std::string err;
  if (!check_exact_keys(
          root,
          {"annotations", "image", "local_names", "local_types", "project_schema_version", "schema",
           "tool", "tool_version", "type_applications", "type_libraries", "types"},
          err)) {
    return invalid<AnnotationBundle>("interchange.invalid_document", err);
  }

  AnnotationBundle bundle;
  if (!read_string(root, "schema", 128, bundle.schema, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_document", err);
  }
  if (bundle.schema != kAnnotationInterchangeSchema) {
    return invalid<AnnotationBundle>("interchange.unsupported_schema",
                                     "unsupported annotation schema '" + bundle.schema +
                                         "' (expected '" +
                                         std::string(kAnnotationInterchangeSchema) + "')");
  }
  if (!read_string(root, "tool", 128, bundle.tool, err) ||
      !read_string(root, "tool_version", 128, bundle.tool_version, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_document", err);
  }
  std::int64_t schema_version = 0;
  if (!read_i64(root, "project_schema_version", schema_version, err) || schema_version <= 0 ||
      schema_version > kProjectSchemaVersion) {
    return invalid<AnnotationBundle>(
        "interchange.unsupported_project_schema",
        "project_schema_version must be between 1 and " + format_i64(kProjectSchemaVersion));
  }
  bundle.project_schema_version = static_cast<int>(schema_version);

  // Image identity.
  const JsonValue* image_obj = root.find("image");
  if (image_obj == nullptr || !check_exact_keys(*image_obj,
                                                {"architecture", "bits", "entry_point", "file_size",
                                                 "format", "image_base", "path", "sha256"},
                                                err)) {
    return invalid<AnnotationBundle>("interchange.invalid_image", err);
  }
  std::uint64_t bits = 0;
  if (!read_string(*image_obj, "architecture", kMaxMetadataBytes, bundle.image.architecture, err) ||
      !read_u64(*image_obj, "bits", bits, err) || bits == 0 || bits > 128 ||
      !read_hex_address(*image_obj, "entry_point", bundle.image.entry_point, err) ||
      !read_u64(*image_obj, "file_size", bundle.image.file_size, err) ||
      !read_string(*image_obj, "format", kMaxMetadataBytes, bundle.image.format, err) ||
      !read_hex_address(*image_obj, "image_base", bundle.image.image_base, err) ||
      !read_string(*image_obj, "path", kMaxMetadataBytes, bundle.image.path, err) ||
      !read_string(*image_obj, "sha256", 128, bundle.image.sha256, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_image", err);
  }
  if (!is_lower_hex_sha256(bundle.image.sha256)) {
    return invalid<AnnotationBundle>("interchange.invalid_image",
                                     "image.sha256 must be a 64-character lowercase hex digest");
  }
  bundle.image.bits = static_cast<unsigned>(bits);

  // Annotations.
  const JsonValue* annotations_arr = nullptr;
  if (!read_array(root, "annotations", annotations_arr, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_annotation", err);
  }
  if (annotations_arr->items.size() > limits.max_annotations) {
    return limit_error<AnnotationBundle>("interchange.too_many_annotations",
                                         "annotations array exceeds configured limit");
  }
  std::set<std::pair<AnnotationKind, std::uint64_t>> seen_annotations;
  bundle.annotations.reserve(annotations_arr->items.size());
  for (const JsonValue& entry : annotations_arr->items) {
    if (!check_exact_keys(entry, {"address", "kind", "text"}, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_annotation", err);
    }
    Annotation ann;
    std::string kind_text;
    if (!read_hex_address(entry, "address", ann.address, err) ||
        !read_string(entry, "kind", 32, kind_text, err) ||
        !read_string(entry, "text", kMaxAnnotationLength, ann.text, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_annotation", err);
    }
    const auto parsed_kind = parse_annotation_kind(kind_text);
    if (!parsed_kind.has_value()) {
      return invalid<AnnotationBundle>("interchange.invalid_annotation",
                                       "unknown annotation kind '" + kind_text + "'");
    }
    ann.kind = *parsed_kind;
    if (ann.text.empty()) {
      return invalid<AnnotationBundle>("interchange.invalid_annotation",
                                       "annotation text must not be empty");
    }
    if (ann.kind == AnnotationKind::FunctionStart && ann.text != "define" && ann.text != "remove") {
      return invalid<AnnotationBundle>("interchange.invalid_annotation",
                                       "function annotation text must be 'define' or 'remove'");
    }
    if (ann.kind == AnnotationKind::CodeStart && ann.text != "code") {
      return invalid<AnnotationBundle>("interchange.invalid_annotation",
                                       "code annotation text must be 'code'");
    }
    if (ann.kind == AnnotationKind::DataRange) {
      std::uint64_t element_size = 0;
      std::uint64_t count = 0;
      StringEncoding encoding = StringEncoding::None;
      if (!parse_data_extent(ann.text, element_size, count, encoding)) {
        return invalid<AnnotationBundle>("interchange.invalid_annotation",
                                         "data annotation text '" + ann.text + "' is invalid");
      }
    }
    if (!seen_annotations.emplace(ann.kind, ann.address).second) {
      return invalid<AnnotationBundle>(
          "interchange.duplicate_annotation",
          "duplicate annotation for kind '" + kind_text + "' at " + format_hex(ann.address));
    }
    bundle.annotations.push_back(std::move(ann));
  }

  // Local names.
  const JsonValue* local_names_arr = nullptr;
  if (!read_array(root, "local_names", local_names_arr, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_local_name", err);
  }
  if (local_names_arr->items.size() > limits.max_local_names) {
    return limit_error<AnnotationBundle>("interchange.too_many_local_names",
                                         "local_names array exceeds configured limit");
  }
  std::set<std::pair<std::uint64_t, std::string>> seen_local_names;
  bundle.local_names.reserve(local_names_arr->items.size());
  for (const JsonValue& entry : local_names_arr->items) {
    if (!check_exact_keys(entry, {"function_address", "name", "variable"}, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_name", err);
    }
    LocalName ln;
    if (!read_hex_address(entry, "function_address", ln.function_address, err) ||
        !read_string(entry, "variable", 64, ln.variable, err) ||
        !read_string(entry, "name", kMaxLocalNameBytes, ln.name, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_name", err);
    }
    if (!local_variable_key_valid(ln.variable)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_name",
                                       "invalid local variable key '" + ln.variable + "'");
    }
    if (!local_name_valid(ln.name)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_name",
                                       "local name must be a C identifier of at most 128 bytes");
    }
    if (!seen_local_names.emplace(ln.function_address, ln.variable).second) {
      return invalid<AnnotationBundle>(
          "interchange.duplicate_local_name",
          "duplicate local name for '" + ln.variable + "' at " + format_hex(ln.function_address));
    }
    bundle.local_names.push_back(std::move(ln));
  }

  // Local types.
  const JsonValue* local_types_arr = nullptr;
  if (!read_array(root, "local_types", local_types_arr, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_local_type", err);
  }
  if (local_types_arr->items.size() > limits.max_local_types) {
    return limit_error<AnnotationBundle>("interchange.too_many_local_types",
                                         "local_types array exceeds configured limit");
  }
  std::set<std::pair<std::uint64_t, std::string>> seen_local_types;
  bundle.local_types.reserve(local_types_arr->items.size());
  for (const JsonValue& entry : local_types_arr->items) {
    if (!check_exact_keys(entry, {"function_address", "type", "variable"}, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_type", err);
    }
    LocalType lt;
    if (!read_hex_address(entry, "function_address", lt.function_address, err) ||
        !read_string(entry, "variable", 64, lt.variable, err) ||
        !read_string(entry, "type", kMaxLocalTypeBytes, lt.type, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_type", err);
    }
    if (!local_variable_key_valid(lt.variable)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_type",
                                       "invalid local variable key '" + lt.variable + "'");
    }
    if (lt.variable.rfind("reg:", 0) == 0) {
      return invalid<AnnotationBundle>("interchange.invalid_local_type",
                                       "register locals cannot carry a local type");
    }
    if (!local_type_valid(lt.type)) {
      return invalid<AnnotationBundle>("interchange.invalid_local_type",
                                       "local type template is invalid");
    }
    if (!seen_local_types.emplace(lt.function_address, lt.variable).second) {
      return invalid<AnnotationBundle>(
          "interchange.duplicate_local_type",
          "duplicate local type for '" + lt.variable + "' at " + format_hex(lt.function_address));
    }
    bundle.local_types.push_back(std::move(lt));
  }

  // Type libraries.
  const JsonValue* libs_arr = nullptr;
  if (!read_array(root, "type_libraries", libs_arr, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_type_library", err);
  }
  if (libs_arr->items.size() > limits.max_type_libraries) {
    return limit_error<AnnotationBundle>("interchange.too_many_type_libraries",
                                         "type_libraries array exceeds configured limit");
  }
  std::set<std::int64_t> seen_lib_ids;
  bundle.type_libraries.reserve(libs_arr->items.size());
  for (const JsonValue& entry : libs_arr->items) {
    if (!check_exact_keys(
            entry,
            {"abi", "added_types", "architecture", "body_sha256", "collisions", "data_model", "id",
             "library", "library_version", "platform", "provides"},
            err)) {
      return invalid<AnnotationBundle>("interchange.invalid_type_library", err);
    }
    TypeLibraryRecord rec;
    const JsonValue* provides_arr = nullptr;
    if (!read_string(entry, "abi", kMaxMetadataBytes, rec.abi, err) ||
        !read_u64(entry, "added_types", rec.added_types, err) ||
        !read_string(entry, "architecture", kMaxMetadataBytes, rec.architecture, err) ||
        !read_string(entry, "body_sha256", 128, rec.body_sha256, err) ||
        !read_u64(entry, "collisions", rec.collisions, err) ||
        !read_string(entry, "data_model", kMaxMetadataBytes, rec.data_model, err) ||
        !read_i64(entry, "id", rec.id, err) ||
        !read_string(entry, "library", kMaxMetadataBytes, rec.library, err) ||
        !read_string(entry, "library_version", kMaxMetadataBytes, rec.library_version, err) ||
        !read_string(entry, "platform", kMaxMetadataBytes, rec.platform, err) ||
        !read_array(entry, "provides", provides_arr, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_type_library", err);
    }
    if (rec.id <= 0 || rec.added_types > kMaxStoredInt || rec.collisions > kMaxStoredInt) {
      return invalid<AnnotationBundle>("interchange.invalid_type_library",
                                       "type library id or counts are out of range");
    }
    if (!rec.body_sha256.empty() && !is_lower_hex_sha256(rec.body_sha256)) {
      return invalid<AnnotationBundle>(
          "interchange.invalid_type_library",
          "type library body_sha256 must be empty or 64 lowercase hex digits");
    }
    if (provides_arr->items.size() > limits.max_library_provides) {
      return limit_error<AnnotationBundle>("interchange.too_many_type_library_entries",
                                           "type library provides array exceeds configured limit");
    }
    for (const JsonValue& prov : provides_arr->items) {
      if (!prov.is_string() || prov.text.empty() || prov.text.size() > kMaxMetadataBytes ||
          contains_nul(prov.text) || prov.text.find('\n') != std::string::npos) {
        return invalid<AnnotationBundle>("interchange.invalid_type_library",
                                         "type library provides entry is invalid");
      }
      rec.provides.push_back(prov.text);
    }
    if (!seen_lib_ids.insert(rec.id).second) {
      return invalid<AnnotationBundle>("interchange.duplicate_type_library",
                                       "duplicate type library id " + format_i64(rec.id));
    }
    bundle.type_libraries.push_back(std::move(rec));
  }

  // Types.
  const JsonValue* types_arr = nullptr;
  if (!read_array(root, "types", types_arr, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_type", err);
  }
  if (types_arr->items.size() > limits.max_types) {
    return limit_error<AnnotationBundle>("interchange.too_many_types",
                                         "types array exceeds configured limit");
  }
  std::set<std::uint64_t> seen_type_ids;
  std::uint64_t total_members = 0;
  for (const JsonValue& entry : types_arr->items) {
    if (!check_exact_keys(entry,
                          {"alignment", "complete", "count", "count_known", "enumerators", "fields",
                           "id", "is_signed", "kind", "library", "local", "name", "provenance",
                           "size", "target", "typedef_named", "variadic"},
                          err)) {
      return invalid<AnnotationBundle>("interchange.invalid_type", err);
    }
    TypeDefinition def;
    std::uint64_t id_val = 0;
    std::uint64_t target_val = 0;
    std::string kind_text;
    std::string prov_text;
    const JsonValue* fields_arr = nullptr;
    const JsonValue* enums_arr = nullptr;
    if (!read_u64(entry, "alignment", def.alignment, err) ||
        !read_bool(entry, "complete", def.complete, err) ||
        !read_u64(entry, "count", def.count, err) ||
        !read_bool(entry, "count_known", def.count_known, err) ||
        !read_array(entry, "enumerators", enums_arr, err) ||
        !read_array(entry, "fields", fields_arr, err) || !read_u64(entry, "id", id_val, err) ||
        !read_bool(entry, "is_signed", def.is_signed, err) ||
        !read_string(entry, "kind", 32, kind_text, err) ||
        !read_i64(entry, "library", def.library, err) ||
        !read_bool(entry, "local", def.local, err) ||
        !read_string(entry, "name", kMaxTypeNameBytes, def.name, err) ||
        !read_string(entry, "provenance", 32, prov_text, err) ||
        !read_u64(entry, "size", def.size, err) || !read_u64(entry, "target", target_val, err) ||
        !read_bool(entry, "typedef_named", def.typedef_named, err) ||
        !read_bool(entry, "variadic", def.variadic, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_type", err);
    }
    if (id_val == 0 || id_val > kMaxStoredInt || target_val > kMaxStoredInt ||
        def.size > kMaxStoredInt || def.count > kMaxStoredInt || def.alignment > kMaxStoredInt ||
        def.library < 0) {
      return invalid<AnnotationBundle>("interchange.invalid_type",
                                       "type id, size, count, alignment or library out of range");
    }
    const auto kind = parse_type_kind(kind_text);
    const auto prov = parse_type_provenance(prov_text);
    if (!kind.has_value() || !prov.has_value()) {
      return invalid<AnnotationBundle>("interchange.invalid_type",
                                       "unknown type kind or provenance");
    }
    if (def.library != 0 && seen_lib_ids.find(def.library) == seen_lib_ids.end()) {
      return invalid<AnnotationBundle>(
          "interchange.dangling_type_library_ref",
          "type refers to missing type library id " + format_i64(def.library));
    }
    if (!seen_type_ids.insert(id_val).second) {
      return invalid<AnnotationBundle>("interchange.duplicate_type",
                                       "duplicate type id " + format_u64(id_val));
    }
    def.id = TypeId(id_val);
    def.kind = *kind;
    def.provenance = *prov;
    def.target = TypeId(target_val);

    std::uint64_t next_total = 0;
    if (checked::add_overflow(total_members, static_cast<std::uint64_t>(fields_arr->items.size()),
                              next_total) ||
        checked::add_overflow(next_total, static_cast<std::uint64_t>(enums_arr->items.size()),
                              total_members) ||
        total_members > limits.max_type_members) {
      return limit_error<AnnotationBundle>("interchange.too_many_type_members",
                                           "total type fields and enumerators exceed limit");
    }

    def.fields.reserve(fields_arr->items.size());
    for (const JsonValue& f_obj : fields_arr->items) {
      if (!check_exact_keys(f_obj, {"bit_offset", "bit_size", "name", "offset", "padding", "type"},
                            err)) {
        return invalid<AnnotationBundle>("interchange.invalid_type", err);
      }
      TypeField field;
      std::uint64_t bit_offset = 0;
      std::uint64_t bit_size = 0;
      std::uint64_t field_type = 0;
      if (!read_u64(f_obj, "bit_offset", bit_offset, err) ||
          !read_u64(f_obj, "bit_size", bit_size, err) ||
          !read_string(f_obj, "name", kMaxTypeNameBytes, field.name, err) ||
          !read_u64(f_obj, "offset", field.offset, err) ||
          !read_bool(f_obj, "padding", field.padding, err) ||
          !read_u64(f_obj, "type", field_type, err)) {
        return invalid<AnnotationBundle>("interchange.invalid_type", err);
      }
      if (bit_offset > std::numeric_limits<std::uint8_t>::max() ||
          bit_size > std::numeric_limits<std::uint8_t>::max() || field.offset > kMaxStoredInt ||
          field_type > kMaxStoredInt) {
        return invalid<AnnotationBundle>("interchange.invalid_type",
                                         "type field value out of range");
      }
      field.bit_offset = static_cast<std::uint8_t>(bit_offset);
      field.bit_size = static_cast<std::uint8_t>(bit_size);
      field.type = TypeId(field_type);
      def.fields.push_back(std::move(field));
    }

    def.enumerators.reserve(enums_arr->items.size());
    for (const JsonValue& e_obj : enums_arr->items) {
      if (!check_exact_keys(e_obj, {"name", "value"}, err)) {
        return invalid<AnnotationBundle>("interchange.invalid_type", err);
      }
      TypeEnumerator en;
      if (!read_string(e_obj, "name", kMaxTypeNameBytes, en.name, err) ||
          !read_i64(e_obj, "value", en.value, err)) {
        return invalid<AnnotationBundle>("interchange.invalid_type", err);
      }
      def.enumerators.push_back(std::move(en));
    }

    bundle.types.put(std::move(def));
  }

  if (auto valid = bundle.types.validate(); !valid) {
    return Result<AnnotationBundle>(valid.diagnostic());
  }

  // Type applications.
  const JsonValue* apps_arr = nullptr;
  if (!read_array(root, "type_applications", apps_arr, err)) {
    return invalid<AnnotationBundle>("interchange.invalid_type_application", err);
  }
  if (apps_arr->items.size() > limits.max_type_applications) {
    return limit_error<AnnotationBundle>("interchange.too_many_type_applications",
                                         "type_applications array exceeds configured limit");
  }
  std::set<std::pair<TypeApplicationKind, std::uint64_t>> seen_apps;
  bundle.type_applications.reserve(apps_arr->items.size());
  for (const JsonValue& entry : apps_arr->items) {
    if (!check_exact_keys(entry, {"address", "kind", "source", "type_id"}, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_type_application", err);
    }
    TypeApplication app;
    std::string kind_text;
    std::string source_text;
    std::uint64_t type_id_val = 0;
    if (!read_hex_address(entry, "address", app.address, err) ||
        !read_string(entry, "kind", 32, kind_text, err) ||
        !read_string(entry, "source", 32, source_text, err) ||
        !read_u64(entry, "type_id", type_id_val, err)) {
      return invalid<AnnotationBundle>("interchange.invalid_type_application", err);
    }
    const auto kind = parse_type_application_kind(kind_text);
    const auto source = parse_type_provenance(source_text);
    if (!kind.has_value() || !source.has_value()) {
      return invalid<AnnotationBundle>("interchange.invalid_type_application",
                                       "unknown type application kind or source");
    }
    if (type_id_val == 0 || type_id_val > kMaxStoredInt ||
        bundle.types.find(TypeId(type_id_val)) == nullptr) {
      return invalid<AnnotationBundle>(
          "interchange.dangling_type_ref",
          "type application refers to missing type id " + format_u64(type_id_val));
    }
    if (*kind == TypeApplicationKind::FunctionPrototype &&
        !bundle.types.names_function(TypeId(type_id_val))) {
      return invalid<AnnotationBundle>(
          "interchange.type_not_function",
          "prototype application refers to non-function type id " + format_u64(type_id_val));
    }
    app.kind = *kind;
    app.source = *source;
    app.type_id = TypeId(type_id_val);
    if (!seen_apps.emplace(app.kind, app.address).second) {
      return invalid<AnnotationBundle>(
          "interchange.duplicate_type_application",
          "duplicate type application for kind '" + kind_text + "' at " + format_hex(app.address));
    }
    bundle.type_applications.push_back(app);
  }

  sort_bundle(bundle);
  return bundle;
}

Result<void> validate_bundle_entries(const AnnotationBundle& bundle) {
  if (bundle.schema != kAnnotationInterchangeSchema) {
    return invalid<void>("interchange.unsupported_schema",
                         "unsupported annotation schema '" + bundle.schema + "' (expected '" +
                             std::string(kAnnotationInterchangeSchema) + "')");
  }
  if (bundle.project_schema_version < 1 || bundle.project_schema_version > kProjectSchemaVersion) {
    return invalid<void>(
        "interchange.unsupported_schema",
        "project_schema_version must be between 1 and " + format_i64(kProjectSchemaVersion));
  }
  if (!is_lower_hex_sha256(bundle.image.sha256)) {
    return invalid<void>("interchange.invalid_image",
                         "bundle image sha256 is not a 64-character lowercase hex digest");
  }
  if (bundle.image.image_base > kMaxStoredInt || bundle.image.entry_point > kMaxStoredInt) {
    return invalid<void>("interchange.invalid_image",
                         "bundle image base and entry point must fit in non-negative int64");
  }
  if (auto valid = bundle.types.validate(); !valid) {
    return Result<void>(valid.diagnostic());
  }

  std::set<std::int64_t> seen_lib_ids;
  for (const TypeLibraryRecord& rec : bundle.type_libraries) {
    if (rec.id <= 0 || rec.added_types > kMaxStoredInt || rec.collisions > kMaxStoredInt) {
      return invalid<void>("interchange.invalid_type_library",
                           "type library id/counts are out of range");
    }
    if (!rec.body_sha256.empty() && !is_lower_hex_sha256(rec.body_sha256)) {
      return invalid<void>("interchange.invalid_type_library",
                           "type library body_sha256 must be empty or 64 lowercase hex digits");
    }
    for (const std::string& prov : rec.provides) {
      if (prov.empty() || prov.size() > kMaxMetadataBytes || contains_nul(prov) ||
          prov.find('\n') != std::string::npos) {
        return invalid<void>("interchange.invalid_type_library",
                             "type library provides entry is invalid");
      }
    }
    if (!seen_lib_ids.insert(rec.id).second) {
      return invalid<void>("interchange.duplicate_type_library",
                           "duplicate type library id " + format_i64(rec.id));
    }
  }
  for (const TypeDefinition& def : bundle.types.list()) {
    if (def.id.value() > kMaxStoredInt || def.size > kMaxStoredInt || def.count > kMaxStoredInt ||
        def.alignment > kMaxStoredInt) {
      return invalid<void>("interchange.invalid_type",
                           "type numeric fields must fit in non-negative int64");
    }
    if (def.name.size() > kMaxTypeNameBytes || contains_nul(def.name)) {
      return invalid<void>("interchange.invalid_type", "type name is invalid");
    }
    for (const TypeField& field : def.fields) {
      if (field.offset > kMaxStoredInt || field.name.size() > kMaxTypeNameBytes ||
          contains_nul(field.name)) {
        return invalid<void>("interchange.invalid_type", "type field is invalid");
      }
    }
    for (const TypeEnumerator& en : def.enumerators) {
      if (en.name.size() > kMaxTypeNameBytes || contains_nul(en.name)) {
        return invalid<void>("interchange.invalid_type", "type enumerator name is invalid");
      }
    }
    if (def.library != 0 && seen_lib_ids.find(def.library) == seen_lib_ids.end()) {
      return invalid<void>("interchange.dangling_type_library_ref",
                           "type refers to missing type library id " + format_i64(def.library));
    }
  }

  std::set<std::pair<AnnotationKind, std::uint64_t>> seen_annotations;
  for (const Annotation& ann : bundle.annotations) {
    if (ann.address > kMaxStoredInt) {
      return invalid<void>("interchange.invalid_annotation",
                           "annotation address must fit in non-negative int64");
    }
    if (ann.text.empty() || ann.text.size() > kMaxAnnotationLength || contains_nul(ann.text)) {
      return invalid<void>("interchange.invalid_annotation",
                           "annotation text must be non-empty, within limit, and contain no NUL");
    }
    if (ann.kind == AnnotationKind::FunctionStart && ann.text != "define" && ann.text != "remove") {
      return invalid<void>("interchange.invalid_annotation",
                           "function annotation text must be 'define' or 'remove'");
    }
    if (ann.kind == AnnotationKind::CodeStart && ann.text != "code") {
      return invalid<void>("interchange.invalid_annotation", "code annotation text must be 'code'");
    }
    if (ann.kind == AnnotationKind::DataRange) {
      std::uint64_t element_size = 0;
      std::uint64_t count = 0;
      StringEncoding encoding = StringEncoding::None;
      if (!parse_data_extent(ann.text, element_size, count, encoding)) {
        return invalid<void>("interchange.invalid_annotation",
                             "data annotation text '" + ann.text + "' is invalid");
      }
    }
    if (!seen_annotations.emplace(ann.kind, ann.address).second) {
      return invalid<void>("interchange.duplicate_annotation",
                           "duplicate annotation for kind '" +
                               std::string(annotation_kind_name(ann.kind)) + "' at " +
                               format_hex(ann.address));
    }
  }

  std::set<std::pair<std::uint64_t, std::string>> seen_local_names;
  for (const LocalName& ln : bundle.local_names) {
    if (ln.function_address > kMaxStoredInt) {
      return invalid<void>("interchange.invalid_local_name",
                           "local name function_address must fit in non-negative int64");
    }
    if (!local_variable_key_valid(ln.variable)) {
      return invalid<void>("interchange.invalid_local_name",
                           "invalid local variable key '" + ln.variable + "'");
    }
    if (!local_name_valid(ln.name)) {
      return invalid<void>("interchange.invalid_local_name",
                           "local name must be a C identifier of at most 128 bytes");
    }
    if (!seen_local_names.emplace(ln.function_address, ln.variable).second) {
      return invalid<void>(
          "interchange.duplicate_local_name",
          "duplicate local name for '" + ln.variable + "' at " + format_hex(ln.function_address));
    }
  }

  std::set<std::pair<std::uint64_t, std::string>> seen_local_types;
  for (const LocalType& lt : bundle.local_types) {
    if (lt.function_address > kMaxStoredInt) {
      return invalid<void>("interchange.invalid_local_type",
                           "local type function_address must fit in non-negative int64");
    }
    if (!local_variable_key_valid(lt.variable)) {
      return invalid<void>("interchange.invalid_local_type",
                           "invalid local variable key '" + lt.variable + "'");
    }
    if (lt.variable.rfind("reg:", 0) == 0) {
      return invalid<void>("interchange.invalid_local_type",
                           "register locals cannot carry a local type");
    }
    if (!local_type_valid(lt.type)) {
      return invalid<void>("interchange.invalid_local_type", "local type template is invalid");
    }
    if (!seen_local_types.emplace(lt.function_address, lt.variable).second) {
      return invalid<void>(
          "interchange.duplicate_local_type",
          "duplicate local type for '" + lt.variable + "' at " + format_hex(lt.function_address));
    }
  }

  std::set<std::pair<TypeApplicationKind, std::uint64_t>> seen_apps;
  for (const TypeApplication& app : bundle.type_applications) {
    if (app.address > kMaxStoredInt) {
      return invalid<void>("interchange.invalid_type_application",
                           "type application address must fit in non-negative int64");
    }
    if (!app.type_id.valid() || bundle.types.find(app.type_id) == nullptr) {
      return invalid<void>(
          "interchange.dangling_type_ref",
          "type application refers to missing type id " + format_u64(app.type_id.value()));
    }
    if (app.kind == TypeApplicationKind::FunctionPrototype &&
        !bundle.types.names_function(app.type_id)) {
      return invalid<void>("interchange.type_not_function",
                           "prototype application refers to non-function type id " +
                               format_u64(app.type_id.value()));
    }
    if (!seen_apps.emplace(app.kind, app.address).second) {
      return invalid<void>("interchange.duplicate_type_application",
                           "duplicate type application for kind '" +
                               std::string(type_application_kind_name(app.kind)) + "' at " +
                               format_hex(app.address));
    }
  }
  return Result<void>();
}

template <typename Key, typename Value, typename FormatVal, typename EqualVal, typename OnKeep,
          typename MakeConflict>
void merge_three_way_map(const std::map<Key, Value>& base_map, const std::map<Key, Value>& ours_map,
                         const std::map<Key, Value>& theirs_map, FormatVal&& format_val,
                         EqualVal&& equal_val, OnKeep&& on_keep, MakeConflict&& make_conflict,
                         std::vector<AnnotationMergeConflict>& conflicts) {
  std::set<Key> all_keys;
  for (const auto& [k, v] : base_map) {
    (void)v;
    all_keys.insert(k);
  }
  for (const auto& [k, v] : ours_map) {
    (void)v;
    all_keys.insert(k);
  }
  for (const auto& [k, v] : theirs_map) {
    (void)v;
    all_keys.insert(k);
  }
  for (const Key& key : all_keys) {
    const auto b = base_map.find(key);
    const auto o = ours_map.find(key);
    const auto t = theirs_map.find(key);
    const bool has_b = b != base_map.end();
    const bool has_o = o != ours_map.end();
    const bool has_t = t != theirs_map.end();
    if (!has_b) {
      if (has_o && !has_t) {
        on_keep(key, o->second, false);
      } else if (!has_o && has_t) {
        on_keep(key, t->second, true);
      } else if (has_o && has_t) {
        if (equal_val(o->second, t->second, 1)) {
          on_keep(key, o->second, false);
        } else {
          on_keep(key, o->second, false);
          conflicts.push_back(make_conflict(key, std::nullopt, format_val(o->second, false),
                                            format_val(t->second, true), "modify_modify"));
        }
      }
      continue;
    }
    if (!has_o && !has_t) {
      continue;
    }
    if (has_o && !has_t) {
      if (!equal_val(o->second, b->second, 0)) {
        on_keep(key, o->second, false);
        conflicts.push_back(make_conflict(key, format_val(b->second, false),
                                          format_val(o->second, false), std::nullopt,
                                          "modify_delete"));
      }
      continue;
    }
    if (!has_o && has_t) {
      if (!equal_val(t->second, b->second, 2)) {
        conflicts.push_back(make_conflict(key, format_val(b->second, false), std::nullopt,
                                          format_val(t->second, true), "modify_delete"));
      }
      continue;
    }
    // Present in all three.
    if (equal_val(o->second, b->second, 0)) {
      on_keep(key, t->second, true);
    } else if (equal_val(t->second, b->second, 2) || equal_val(o->second, t->second, 1)) {
      on_keep(key, o->second, false);
    } else {
      on_keep(key, o->second, false);
      conflicts.push_back(make_conflict(key, format_val(b->second, false),
                                        format_val(o->second, false), format_val(t->second, true),
                                        "modify_modify"));
    }
  }
}

Result<AnnotationImportReport> import_annotations(Project& project, std::int64_t image_id,
                                                  const AnnotationBundle& bundle,
                                                  const AnnotationImportOptions& options) {
  if (!project.is_open()) {
    return invalid<AnnotationImportReport>("project.not_open", "no project database is open");
  }
  if (auto valid = validate_bundle_entries(bundle); !valid) {
    return Result<AnnotationImportReport>(valid.diagnostic());
  }
  if (!options.apply) {
    return plan_and_apply_import(project, image_id, bundle, false);
  }
  AnnotationImportReport report;
  Result<void> tx = project.write_transaction([&]() -> Result<void> {
    auto applied = plan_and_apply_import(project, image_id, bundle, true);
    if (!applied) {
      return Result<void>(applied.diagnostic());
    }
    report = std::move(applied.value());
    return Result<void>();
  });
  if (!tx) {
    return Result<AnnotationImportReport>(tx.diagnostic());
  }
  return report;
}

Result<AnnotationMergeResult> merge_annotation_bundles(const AnnotationBundle& base,
                                                       const AnnotationBundle& ours,
                                                       const AnnotationBundle& theirs) {
  for (const AnnotationBundle* b : {&base, &ours, &theirs}) {
    if (auto valid = validate_bundle_entries(*b); !valid) {
      return Result<AnnotationMergeResult>(valid.diagnostic());
    }
  }
  if (base.image.sha256 != ours.image.sha256 || ours.image.sha256 != theirs.image.sha256) {
    return invalid<AnnotationMergeResult>("interchange.sha256_mismatch",
                                          "cannot merge annotation bundles for different images");
  }

  AnnotationMergeResult result;
  result.merged.schema = std::string(kAnnotationInterchangeSchema);
  result.merged.tool = std::string(kInterchangeToolName);
  result.merged.tool_version = std::string(version());
  result.merged.project_schema_version = std::max(
      {base.project_schema_version, ours.project_schema_version, theirs.project_schema_version});
  result.merged.image = ours.image;

  // Merge type library records by identity, preserving `ours` ids and allocating fresh ids for
  // additions from `theirs`.
  std::map<TypeLibraryIdentity, std::int64_t> lib_id_by_identity;
  std::int64_t max_lib_id = 0;
  for (const TypeLibraryRecord& rec : ours.type_libraries) {
    lib_id_by_identity.emplace(type_library_identity(rec), rec.id);
    max_lib_id = std::max(max_lib_id, rec.id);
    result.merged.type_libraries.push_back(rec);
  }
  std::map<std::int64_t, std::int64_t> theirs_lib_map;
  for (const TypeLibraryRecord& rec : theirs.type_libraries) {
    const auto found = lib_id_by_identity.find(type_library_identity(rec));
    if (found != lib_id_by_identity.end()) {
      theirs_lib_map.emplace(rec.id, found->second);
      continue;
    }
    if (static_cast<std::uint64_t>(max_lib_id) >= kMaxStoredInt) {
      return invalid<AnnotationMergeResult>(
          "interchange.type_library_id_overflow",
          "cannot allocate a fresh type library id within storage integer range");
    }
    TypeLibraryRecord copy = rec;
    copy.id = ++max_lib_id;
    lib_id_by_identity.emplace(type_library_identity(copy), copy.id);
    theirs_lib_map.emplace(rec.id, copy.id);
    result.merged.type_libraries.push_back(std::move(copy));
  }

  // Merge types: start from `ours.types` and structurally deduplicate / remap `theirs.types`.
  // Discriminate buckets by up to 4 target hops so unnamed pointer types do not share one bucket.
  using TypeHopKey = std::tuple<std::uint8_t, TypeKind, std::uint64_t, std::string, bool,
                                std::uint64_t, std::size_t, std::size_t>;
  auto make_type_bucket_key = [](const TypeTable& table, const TypeDefinition& def) {
    std::vector<TypeHopKey> hops;
    TypeId cur = def.id;
    for (int depth = 0; depth < 4; ++depth) {
      if (!cur.valid()) {
        hops.emplace_back(0, TypeKind::Void, 0, std::string{}, false, 0, 0, 0);
        break;
      }
      const TypeDefinition* node = table.find(cur);
      if (node == nullptr) {
        hops.emplace_back(1, TypeKind::Void, 0, std::string{}, false, 0, 0, 0);
        break;
      }
      hops.emplace_back(2, node->kind, node->size, node->name, node->is_signed, node->count,
                        node->fields.size(), node->enumerators.size());
      if (!node->target.valid()) {
        break;
      }
      cur = node->target;
    }
    return hops;
  };
  TypeTable merged_types = ours.types;
  std::map<std::vector<TypeHopKey>, std::vector<TypeId>> ours_buckets;
  std::uint64_t max_id = 0;
  for (const TypeDefinition& def : ours.types.list()) {
    ours_buckets[make_type_bucket_key(ours.types, def)].push_back(def.id);
    max_id = std::max(max_id, def.id.value());
  }
  const std::vector<TypeDefinition> theirs_types = theirs.types.list();
  for (const TypeDefinition& def : theirs_types) {
    max_id = std::max(max_id, def.id.value());
  }
  std::uint64_t next_fresh_id = max_id;

  CrossTableTypeComparer theirs_vs_ours(theirs.types, ours.types);
  std::map<TypeId, TypeId> theirs_type_map;
  std::vector<std::pair<const TypeDefinition*, TypeId>> types_to_add;
  for (const TypeDefinition& def : theirs_types) {
    std::optional<TypeId> matched;
    if (ours.types.find(def.id) != nullptr && theirs_vs_ours.same(def.id, def.id)) {
      matched = def.id;
    } else {
      const auto bucket = ours_buckets.find(make_type_bucket_key(theirs.types, def));
      if (bucket != ours_buckets.end()) {
        for (const TypeId candidate : bucket->second) {
          if (theirs_vs_ours.same(def.id, candidate)) {
            matched = candidate;
            break;
          }
        }
      }
    }
    if (matched.has_value()) {
      theirs_type_map.emplace(def.id, *matched);
      continue;
    }
    TypeId target_id = def.id;
    if (ours.types.find(def.id) != nullptr) {
      if (next_fresh_id >= kMaxStoredInt) {
        return invalid<AnnotationMergeResult>(
            "interchange.type_id_overflow",
            "cannot allocate a fresh type id within the storage integer range");
      }
      target_id = TypeId(++next_fresh_id);
    }
    theirs_type_map.emplace(def.id, target_id);
    types_to_add.emplace_back(&def, target_id);
  }
  for (const auto& [source_def, target_id] : types_to_add) {
    TypeDefinition copy = *source_def;
    copy.id = target_id;
    if (copy.target.valid()) {
      const auto mapped = theirs_type_map.find(copy.target);
      if (mapped == theirs_type_map.end()) {
        return invalid<AnnotationMergeResult>("interchange.dangling_type_ref",
                                              "merged type target could not be remapped");
      }
      copy.target = mapped->second;
    }
    for (TypeField& field : copy.fields) {
      if (field.type.valid()) {
        const auto mapped = theirs_type_map.find(field.type);
        if (mapped == theirs_type_map.end()) {
          return invalid<AnnotationMergeResult>("interchange.dangling_type_ref",
                                                "merged type field could not be remapped");
        }
        field.type = mapped->second;
      }
    }
    if (copy.library != 0) {
      const auto mapped_lib = theirs_lib_map.find(copy.library);
      copy.library = mapped_lib != theirs_lib_map.end() ? mapped_lib->second : 0;
    }
    merged_types.put(std::move(copy));
  }
  if (!types_to_add.empty()) {
    if (auto valid = merged_types.validate(); !valid) {
      return Result<AnnotationMergeResult>(valid.diagnostic());
    }
  }
  result.merged.types = std::move(merged_types);

  // Annotations.
  {
    using Key = std::pair<AnnotationKind, std::uint64_t>;
    std::map<Key, std::string> bm, om, tm;
    for (const Annotation& a : base.annotations) {
      bm.emplace(Key{a.kind, a.address}, a.text);
    }
    for (const Annotation& a : ours.annotations) {
      om.emplace(Key{a.kind, a.address}, a.text);
    }
    for (const Annotation& a : theirs.annotations) {
      tm.emplace(Key{a.kind, a.address}, a.text);
    }
    merge_three_way_map(
        bm, om, tm, [](const std::string& v, bool) { return v; },
        [](const std::string& x, const std::string& y, int) { return x == y; },
        [&](const Key& k, const std::string& v, bool) {
          result.merged.annotations.push_back(Annotation{k.first, k.second, v});
        },
        [](const Key& k, std::optional<std::string> bv, std::optional<std::string> ov,
           std::optional<std::string> tv, std::string reason) {
          return AnnotationMergeConflict{
              "annotation",     k.second,      annotation_kind_name(k.first),
              std::move(bv),    std::move(ov), std::move(tv),
              std::move(reason)};
        },
        result.conflicts);
  }

  // Local names.
  {
    using Key = std::pair<std::uint64_t, std::string>;
    std::map<Key, std::string> bm, om, tm;
    for (const LocalName& ln : base.local_names) {
      bm.emplace(Key{ln.function_address, ln.variable}, ln.name);
    }
    for (const LocalName& ln : ours.local_names) {
      om.emplace(Key{ln.function_address, ln.variable}, ln.name);
    }
    for (const LocalName& ln : theirs.local_names) {
      tm.emplace(Key{ln.function_address, ln.variable}, ln.name);
    }
    merge_three_way_map(
        bm, om, tm, [](const std::string& v, bool) { return v; },
        [](const std::string& x, const std::string& y, int) { return x == y; },
        [&](const Key& k, const std::string& v, bool) {
          result.merged.local_names.push_back(LocalName{k.first, k.second, v});
        },
        [](const Key& k, std::optional<std::string> bv, std::optional<std::string> ov,
           std::optional<std::string> tv, std::string reason) {
          return AnnotationMergeConflict{"local_name",     k.first,       k.second,
                                         std::move(bv),    std::move(ov), std::move(tv),
                                         std::move(reason)};
        },
        result.conflicts);
  }

  // Local types.
  {
    using Key = std::pair<std::uint64_t, std::string>;
    std::map<Key, std::string> bm, om, tm;
    for (const LocalType& lt : base.local_types) {
      bm.emplace(Key{lt.function_address, lt.variable}, lt.type);
    }
    for (const LocalType& lt : ours.local_types) {
      om.emplace(Key{lt.function_address, lt.variable}, lt.type);
    }
    for (const LocalType& lt : theirs.local_types) {
      tm.emplace(Key{lt.function_address, lt.variable}, lt.type);
    }
    merge_three_way_map(
        bm, om, tm, [](const std::string& v, bool) { return v; },
        [](const std::string& x, const std::string& y, int) { return x == y; },
        [&](const Key& k, const std::string& v, bool) {
          result.merged.local_types.push_back(LocalType{k.first, k.second, v});
        },
        [](const Key& k, std::optional<std::string> bv, std::optional<std::string> ov,
           std::optional<std::string> tv, std::string reason) {
          return AnnotationMergeConflict{"local_type",     k.first,       k.second,
                                         std::move(bv),    std::move(ov), std::move(tv),
                                         std::move(reason)};
        },
        result.conflicts);
  }

  // Type applications (compared structurally so remapped equivalent types do not conflict).
  {
    using Key = std::pair<TypeApplicationKind, std::uint64_t>;
    std::map<Key, TypeApplication> bm, om, tm;
    for (const TypeApplication& app : base.type_applications) {
      bm.emplace(Key{app.kind, app.address}, app);
    }
    for (const TypeApplication& app : ours.type_applications) {
      om.emplace(Key{app.kind, app.address}, app);
    }
    for (const TypeApplication& app : theirs.type_applications) {
      tm.emplace(Key{app.kind, app.address}, app);
    }
    CrossTableTypeComparer ours_vs_base(ours.types, base.types);
    CrossTableTypeComparer theirs_vs_base(theirs.types, base.types);
    merge_three_way_map(
        bm, om, tm,
        [&](const TypeApplication& app, bool from_theirs) {
          TypeId id = app.type_id;
          if (from_theirs) {
            const auto mapped = theirs_type_map.find(id);
            if (mapped != theirs_type_map.end()) {
              id = mapped->second;
            }
          }
          return format_type_application_summary(id, app.source);
        },
        [&](const TypeApplication& x, const TypeApplication& y, int mode) {
          if (x.source != y.source) {
            return false;
          }
          if (mode == 0) {
            return ours_vs_base.same(x.type_id, y.type_id);
          }
          if (mode == 2) {
            return theirs_vs_base.same(x.type_id, y.type_id);
          }
          return theirs_vs_ours.same(y.type_id, x.type_id);
        },
        [&](const Key&, const TypeApplication& app, bool from_theirs) {
          TypeApplication kept = app;
          if (from_theirs) {
            kept.type_id = theirs_type_map.at(app.type_id);
          }
          result.merged.type_applications.push_back(kept);
        },
        [](const Key& k, std::optional<std::string> bv, std::optional<std::string> ov,
           std::optional<std::string> tv, std::string reason) {
          return AnnotationMergeConflict{
              "type_application", k.second,      type_application_kind_name(k.first),
              std::move(bv),      std::move(ov), std::move(tv),
              std::move(reason)};
        },
        result.conflicts);
  }

  sort_bundle(result.merged);
  return result;
}

Result<AnnotationImportReport> import_annotations_json(Project& project, std::int64_t image_id,
                                                       std::string_view json,
                                                       const AnnotationImportOptions& options,
                                                       const AnnotationImportLimits& limits) {
  auto bundle = parse_annotations_json(json, limits);
  if (!bundle) {
    return Result<AnnotationImportReport>(bundle.diagnostic());
  }
  return import_annotations(project, image_id, bundle.value(), options);
}

std::string format_annotation_import_report_json(const AnnotationImportReport& report,
                                                 std::string_view database,
                                                 std::string_view input_path) {
  std::string out;
  out.reserve(512);
  out += "{\n";
  out += "  \"added\": ";
  append_import_items_json(out, report.added);
  out += ",\n";
  out += "  \"applied\": " + std::string(report.applied ? "true" : "false") + ",\n";
  out += "  \"bundle_sha256\": " + json_quote_utf8(report.bundle_sha256) + ",\n";
  out += "  \"conflicts\": ";
  append_import_items_json(out, report.conflicts);
  out += ",\n";
  if (!database.empty()) {
    out += "  \"database\": " + json_quote_utf8(database) + ",\n";
  }
  out += "  \"image_id\": " + format_i64(report.image_id) + ",\n";
  out += "  \"image_sha256\": " + json_quote_utf8(report.image_sha256) + ",\n";
  if (!input_path.empty()) {
    out += "  \"input\": " + json_quote_utf8(input_path) + ",\n";
  }
  out += "  \"rejected\": ";
  append_import_items_json(out, report.rejected);
  out += ",\n";
  out += "  \"schema\": " + json_quote_utf8(kAnnotationInterchangeSchema) + ",\n";
  out += "  \"skipped_identical\": ";
  append_import_items_json(out, report.skipped_identical);
  out += ",\n";
  out += "  \"summary\": {\"added\": " + format_u64(report.added.size()) +
         ", \"conflicts\": " + format_u64(report.conflicts.size()) +
         ", \"rejected\": " + format_u64(report.rejected.size()) +
         ", \"skipped_identical\": " + format_u64(report.skipped_identical.size()) + "},\n";
  out += "  \"tool\": \"donkey-cli\",\n";
  out += "  \"tool_version\": " + json_quote_utf8(version()) + "\n";
  out += "}\n";
  return out;
}

}  // namespace donkey
