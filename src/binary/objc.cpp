#include "donkey/binary/objc.h"

#include <algorithm>
#include <limits>
#include <set>
#include <string_view>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

constexpr std::uint32_t kSmallMethodListFlag = 0x80000000U;
constexpr std::uint32_t kDirectSelectorFlag = 0x40000000U;
constexpr std::uint32_t kEntsizeMask = 0x0000FFFCU;  // size bits; the rest are flags/markers
constexpr std::uint32_t kMhObject = 1;

Diagnostic objc_error(Status status, std::string code, std::string message, std::uint64_t offset) {
  return Diagnostic::make(status, std::move(code), std::move(message), offset);
}

const Section* find_objc_section(const BinaryImage& image, std::string_view name) {
  const std::string suffix = "," + std::string(name);
  for (const Section& section : image.sections) {
    if (section.name == name ||
        (section.name.size() > suffix.size() &&
         section.name.compare(section.name.size() - suffix.size(), suffix.size(), suffix) == 0)) {
      return &section;
    }
  }
  return nullptr;
}

bool printable_name(std::string_view text) {
  if (text.empty() || text.size() > kObjcMaxNameLength) {
    return false;
  }
  for (const char ch : text) {
    const auto byte = static_cast<unsigned char>(ch);
    if (byte < 0x20U || byte > 0x7EU) {
      return false;
    }
  }
  return true;
}

bool signed_add(std::uint64_t base, std::int32_t offset, std::uint64_t& out) noexcept {
  if (offset >= 0) {
    return !checked::add_overflow(base, static_cast<std::uint64_t>(offset), out);
  }
  const std::uint64_t magnitude = static_cast<std::uint64_t>(-static_cast<std::int64_t>(offset));
  if (base < magnitude) {
    return false;
  }
  out = base - magnitude;
  return true;
}

struct RoInfo {
  std::string name;
  std::uint32_t instance_start = 0;
  std::uint32_t instance_size = 0;
  std::uint64_t base_methods = 0;
  std::uint64_t base_protocols = 0;
  std::uint64_t ivars = 0;
  std::uint64_t base_properties = 0;
};

class Walker {
 public:
  Walker(const BinaryImage& image, std::span<const std::byte> file, ObjcReadLimits limits)
      : image_(image), file_(file), reader_(file), limits_(limits) {}

  ObjcMetadata run(const Section* classlist, const Section* catlist, const Section* selrefs) {
    if (classlist != nullptr) {
      walk_classes(*classlist);
    }
    // After the class walk: a category's class is resolved against the classes just read.
    if (catlist != nullptr) {
      walk_categories(*catlist);
    }
    if (selrefs != nullptr) {
      walk_selrefs(*selrefs);
    }
    return std::move(out_);
  }

 private:
  std::uint64_t ptrsize() const { return image_.is_64_bit() ? 8 : 4; }
  std::uint64_t data_offset() const { return 4 * ptrsize(); }  // isa, superclass, cache, vtable
  std::uint64_t instance_start_offset() const { return 4; }
  std::uint64_t instance_size_offset() const { return 8; }
  std::uint64_t name_offset() const { return image_.is_64_bit() ? 24 : 16; }
  std::uint64_t methods_offset() const { return image_.is_64_bit() ? 32 : 20; }
  std::uint64_t protocols_offset() const { return image_.is_64_bit() ? 40 : 24; }
  std::uint64_t ivars_offset() const { return image_.is_64_bit() ? 48 : 28; }
  std::uint64_t properties_offset() const { return image_.is_64_bit() ? 64 : 36; }

  bool field_va(std::uint64_t base, std::uint64_t offset, std::uint64_t& out) const {
    return !checked::add_overflow(base, offset, out);
  }

  [[nodiscard]] bool read_pointer_at(std::uint64_t va, std::uint64_t& value) const {
    if (va % ptrsize() != 0) {
      return false;
    }
    auto offset = image_.va_to_file_offset(va);
    if (!offset || !checked::in_range(offset.value(), ptrsize(), file_.size())) {
      return false;
    }
    return read_pointer_in(reader_, offset.value(), value);
  }

  [[nodiscard]] bool read_pointer_in(const ByteReader& reader, std::uint64_t offset,
                                     std::uint64_t& value) const {
    if (image_.is_64_bit()) {
      auto read = reader.u64(offset, image_.endian);
      if (!read) {
        return false;
      }
      value = read.value();
    } else {
      auto read = reader.u32(offset, image_.endian);
      if (!read) {
        return false;
      }
      value = read.value();
    }
    return true;
  }

  [[nodiscard]] bool read_u32_at(std::uint64_t va, std::uint32_t& value) const {
    if (va % 4 != 0) {
      return false;
    }
    auto offset = image_.va_to_file_offset(va);
    if (!offset || !checked::in_range(offset.value(), 4, file_.size())) {
      return false;
    }
    auto read = reader_.u32(offset.value(), image_.endian);
    if (!read) {
      return false;
    }
    value = read.value();
    return true;
  }

  /// The bounded C string at `va`: present when it is mapped and NUL-terminated within the
  /// length cap. Printability is the caller's check (types may be empty).
  [[nodiscard]] bool string_at(std::uint64_t va, std::string& value) const {
    auto offset = image_.va_to_file_offset(va);
    if (!offset || offset.value() >= file_.size()) {
      return false;
    }
    const std::uint64_t remaining = file_.size() - offset.value();
    const std::uint64_t limit =
        std::min<std::uint64_t>(remaining, static_cast<std::uint64_t>(kObjcMaxNameLength) + 1);
    auto read = reader_.c_string(offset.value(), limit);
    if (!read) {
      return false;
    }
    value.assign(read.value());
    return true;
  }

  [[nodiscard]] bool name_at(std::uint64_t va, std::string& value) const {
    return string_at(va, value) && printable_name(value);
  }

  /// The class_ro_t a class_t names: its data word with the low fast-flag bits stripped
  /// (three on LP64, two on 32-bit, as in the runtime headers). Anything past that is read
  /// as-is: a pointer with authentication bits set does not map, and the class is malformed
  /// rather than repaired by clearing bits until something does.
  [[nodiscard]] bool read_ro(std::uint64_t class_va, RoInfo& ro) const {
    std::uint64_t data_va = 0;
    std::uint64_t bits = 0;
    if (!field_va(class_va, data_offset(), data_va) || !read_pointer_at(data_va, bits)) {
      return false;
    }
    const std::uint64_t ro_va = bits & (image_.is_64_bit() ? ~std::uint64_t{7} : ~std::uint64_t{3});
    std::uint64_t name_va = 0;
    std::uint64_t name_ptr = 0;
    if (!field_va(ro_va, name_offset(), name_va) || !read_pointer_at(name_va, name_ptr) ||
        !name_at(name_ptr, ro.name)) {
      return false;
    }
    std::uint64_t start_va = 0;
    std::uint64_t size_va = 0;
    if (!field_va(ro_va, instance_start_offset(), start_va) ||
        !read_u32_at(start_va, ro.instance_start) ||
        !field_va(ro_va, instance_size_offset(), size_va) ||
        !read_u32_at(size_va, ro.instance_size)) {
      return false;
    }
    std::uint64_t methods_va = 0;
    std::uint64_t protocols_va = 0;
    std::uint64_t ivars_va = 0;
    std::uint64_t properties_va = 0;
    if (!field_va(ro_va, methods_offset(), methods_va) ||
        !read_pointer_at(methods_va, ro.base_methods) ||
        !field_va(ro_va, protocols_offset(), protocols_va) ||
        !read_pointer_at(protocols_va, ro.base_protocols) ||
        !field_va(ro_va, ivars_offset(), ivars_va) || !read_pointer_at(ivars_va, ro.ivars) ||
        !field_va(ro_va, properties_offset(), properties_va) ||
        !read_pointer_at(properties_va, ro.base_properties)) {
      return false;
    }
    return true;
  }

  bool printable_ascii(std::string_view text) const {
    return text.size() <= kObjcMaxNameLength && std::all_of(text.begin(), text.end(), [](char ch) {
             const auto byte = static_cast<unsigned char>(ch);
             return byte >= 0x20U && byte <= 0x7EU;
           });
  }

  [[nodiscard]] bool section_remaining(std::uint64_t list_va, std::uint64_t& remaining) const {
    if (list_va % ptrsize() != 0) {
      return false;
    }
    const Section* section = image_.section_for_va(list_va);
    if (section == nullptr || !section->has_file_data || list_va < section->address) {
      return false;
    }
    const std::uint64_t in_section = list_va - section->address;
    if (in_section >= section->file_size) {
      return false;
    }
    remaining = section->file_size - in_section;
    return true;
  }

  // One protocol, ivar or property entry about to be read.
  bool take_entry() {
    if (metadata_entries_ >= limits_.max_total_metadata ||
        metadata_bytes_ >= limits_.max_total_metadata_bytes) {
      out_.truncated = true;
      return false;
    }
    ++metadata_entries_;
    return true;
  }

  // The strings that entry keeps.
  bool keep(std::size_t bytes) {
    if (bytes > limits_.max_total_metadata_bytes - metadata_bytes_) {
      metadata_bytes_ = limits_.max_total_metadata_bytes;
      out_.truncated = true;
      return false;
    }
    metadata_bytes_ += bytes;
    return true;
  }

  void read_protocol_list(std::uint64_t list_va, std::vector<std::string>& protocols) {
    if (list_va == 0) {
      return;
    }
    std::uint64_t remaining = 0;
    std::uint64_t count = 0;
    if (!section_remaining(list_va, remaining) || remaining < ptrsize() ||
        !read_pointer_at(list_va, count)) {
      ++out_.malformed;
      return;
    }
    if (count > limits_.max_protocols_per_owner) {
      ++out_.malformed;
      return;
    }
    std::uint64_t list_bytes = 0;
    if (checked::mul_overflow(count, ptrsize(), list_bytes) || list_bytes > remaining - ptrsize()) {
      ++out_.malformed;
      return;
    }
    for (std::uint64_t i = 0; i < count && take_entry(); ++i) {
      std::uint64_t slot_va = 0;
      std::uint64_t proto_va = 0;
      std::uint64_t name_field = 0;
      std::uint64_t name_ptr = 0;
      std::string name;
      if (!field_va(list_va, ptrsize() + i * ptrsize(), slot_va) ||
          !read_pointer_at(slot_va, proto_va) || proto_va == 0 || proto_va % ptrsize() != 0 ||
          !field_va(proto_va, ptrsize(), name_field) || !read_pointer_at(name_field, name_ptr) ||
          !name_at(name_ptr, name)) {
        ++out_.malformed;
        continue;
      }
      if (!keep(name.size())) {
        break;
      }
      protocols.push_back(std::move(name));
    }
  }

  void read_ivar_list(std::uint64_t list_va, std::vector<ObjcIvar>& ivars) {
    if (list_va == 0) {
      return;
    }
    std::uint64_t remaining = 0;
    std::uint32_t entsize = 0;
    std::uint32_t count = 0;
    std::uint64_t count_va = 0;
    if (!section_remaining(list_va, remaining) || remaining < 8 ||
        !field_va(list_va, 4, count_va) || !read_u32_at(list_va, entsize) ||
        !read_u32_at(count_va, count)) {
      ++out_.malformed;
      return;
    }
    const std::uint64_t entry_size = image_.is_64_bit() ? 32 : 20;
    if (entsize != entry_size || count > limits_.max_ivars_per_class) {
      ++out_.malformed;
      return;
    }
    std::uint64_t list_bytes = 0;
    if (checked::mul_overflow(count, entry_size, list_bytes) || list_bytes > remaining - 8) {
      ++out_.malformed;
      return;
    }
    for (std::uint64_t i = 0; i < count && take_entry(); ++i) {
      std::uint64_t entry_va = 0;
      std::uint64_t name_field = 0;
      std::uint64_t type_field = 0;
      std::uint64_t align_field = 0;
      std::uint64_t size_field = 0;
      std::uint64_t offset_ptr = 0;
      std::uint64_t name_ptr = 0;
      std::uint64_t type_ptr = 0;
      ObjcIvar ivar;
      if (!field_va(list_va, 8 + i * entry_size, entry_va) ||
          !field_va(entry_va, ptrsize(), name_field) ||
          !field_va(entry_va, 2 * ptrsize(), type_field) ||
          !field_va(entry_va, 3 * ptrsize(), align_field) ||
          !field_va(entry_va, 3 * ptrsize() + 4, size_field) ||
          !read_pointer_at(entry_va, offset_ptr) || !read_pointer_at(name_field, name_ptr) ||
          !read_pointer_at(type_field, type_ptr) ||
          !read_u32_at(align_field, ivar.alignment_log2) || !read_u32_at(size_field, ivar.size) ||
          !name_at(name_ptr, ivar.name)) {
        ++out_.malformed;
        continue;
      }
      if (type_ptr != 0) {
        std::string type;
        if (string_at(type_ptr, type) && printable_ascii(type)) {
          ivar.type = std::move(type);
        } else {
          ++out_.malformed;  // kept without type, matching method.types
        }
      }
      if (offset_ptr != 0) {
        ivar.offset_var_address = offset_ptr;
        std::uint32_t raw_offset = 0;
        if (read_u32_at(offset_ptr, raw_offset)) {
          ivar.offset = static_cast<std::int32_t>(raw_offset);
        }
      }
      if (!keep(ivar.name.size() + ivar.type.size())) {
        break;
      }
      ivars.push_back(std::move(ivar));
    }
  }

  void read_property_list(std::uint64_t list_va, std::vector<ObjcProperty>& properties) {
    if (list_va == 0) {
      return;
    }
    std::uint64_t remaining = 0;
    std::uint32_t entsize = 0;
    std::uint32_t count = 0;
    std::uint64_t count_va = 0;
    if (!section_remaining(list_va, remaining) || remaining < 8 ||
        !field_va(list_va, 4, count_va) || !read_u32_at(list_va, entsize) ||
        !read_u32_at(count_va, count)) {
      ++out_.malformed;
      return;
    }
    const std::uint64_t entry_size = 2 * ptrsize();
    if (entsize != entry_size || count > limits_.max_properties_per_class) {
      ++out_.malformed;
      return;
    }
    std::uint64_t list_bytes = 0;
    if (checked::mul_overflow(count, entry_size, list_bytes) || list_bytes > remaining - 8) {
      ++out_.malformed;
      return;
    }
    for (std::uint64_t i = 0; i < count && take_entry(); ++i) {
      std::uint64_t entry_va = 0;
      std::uint64_t attr_field = 0;
      std::uint64_t name_ptr = 0;
      std::uint64_t attr_ptr = 0;
      ObjcProperty prop;
      if (!field_va(list_va, 8 + i * entry_size, entry_va) ||
          !field_va(entry_va, ptrsize(), attr_field) || !read_pointer_at(entry_va, name_ptr) ||
          !read_pointer_at(attr_field, attr_ptr) || !name_at(name_ptr, prop.name)) {
        ++out_.malformed;
        continue;
      }
      if (attr_ptr != 0) {
        std::string attrs;
        if (string_at(attr_ptr, attrs) && printable_ascii(attrs)) {
          prop.attributes = std::move(attrs);
        } else {
          ++out_.malformed;
        }
      }
      if (!keep(prop.name.size() + prop.attributes.size())) {
        break;
      }
      properties.push_back(std::move(prop));
    }
  }

  void read_method_list(std::uint64_t list_va, bool is_class_method,
                        std::vector<ObjcMethod>& methods) {
    if (list_va == 0) {
      return;
    }
    if (list_va % ptrsize() != 0) {
      ++out_.malformed;
      return;
    }
    const Section* section = image_.section_for_va(list_va);
    if (section == nullptr || !section->has_file_data || list_va < section->address) {
      ++out_.malformed;
      return;
    }
    const std::uint64_t in_section = list_va - section->address;
    if (in_section >= section->file_size) {
      ++out_.malformed;
      return;
    }
    const std::uint64_t remaining = section->file_size - in_section;
    std::uint32_t header = 0;
    std::uint32_t count = 0;
    std::uint64_t count_va = 0;
    if (remaining < 8 || !field_va(list_va, 4, count_va) || !read_u32_at(list_va, header) ||
        !read_u32_at(count_va, count)) {
      ++out_.malformed;
      return;
    }
    const bool relative = (header & kSmallMethodListFlag) != 0;
    const bool direct_selector = (header & kDirectSelectorFlag) != 0;
    const std::uint64_t entry_size = relative ? 12 : 3 * ptrsize();
    if ((header & kEntsizeMask) != entry_size) {
      ++out_.malformed;
      return;
    }
    if (count > limits_.max_methods_per_class) {
      ++out_.malformed;
      return;
    }
    std::uint64_t list_bytes = 0;
    if (checked::mul_overflow(count, entry_size, list_bytes) ||
        !checked::in_range(8, list_bytes, remaining) || list_bytes > remaining - 8) {
      ++out_.malformed;
      return;
    }
    if (total_methods_ >= limits_.max_total_methods) {
      out_.truncated = true;
      return;
    }
    const std::uint64_t allowed =
        std::min<std::uint64_t>(count, limits_.max_total_methods - total_methods_);
    if (allowed < count) {
      out_.truncated = true;
    }
    for (std::uint64_t i = 0; i < allowed; ++i) {
      std::uint64_t entry_va = 0;
      if (!field_va(list_va, 8 + i * entry_size, entry_va)) {
        ++out_.malformed;
        break;
      }
      ObjcMethod method;
      method.is_class_method = is_class_method;
      std::uint64_t types_va = 0;
      bool ok = false;
      if (relative) {
        ok = read_relative_method(entry_va, direct_selector, method, types_va);
      } else {
        std::uint64_t selector_ptr = 0;
        std::uint64_t types_field = 0;
        std::uint64_t imp_field = 0;
        if (field_va(entry_va, ptrsize(), types_field) &&
            field_va(entry_va, 2 * ptrsize(), imp_field) &&
            read_pointer_at(entry_va, selector_ptr) && read_pointer_at(types_field, types_va) &&
            read_pointer_at(imp_field, method.imp)) {
          ok = name_at(selector_ptr, method.selector);
        }
      }
      if (!ok) {
        ++out_.malformed;
        continue;
      }
      if (types_va != 0) {
        std::string types;
        const bool printable = string_at(types_va, types) && types.size() <= kObjcMaxNameLength &&
                               std::all_of(types.begin(), types.end(), [](char ch) {
                                 const auto byte = static_cast<unsigned char>(ch);
                                 return byte >= 0x20U && byte <= 0x7EU;
                               });
        if (printable) {
          method.types = std::move(types);
        } else {
          ++out_.malformed;  // kept, with no types: the name and imp are proven
        }
      }
      methods.push_back(std::move(method));
      ++total_methods_;
    }
  }

  /// One relative entry: each offset is from its own field's address, and the selector
  /// offset reaches a selref slot whose pointer is the string (or the string itself when
  /// the direct flag is set).
  [[nodiscard]] bool read_relative_method(std::uint64_t entry_va, bool direct_selector,
                                          ObjcMethod& method, std::uint64_t& types_va) const {
    std::uint32_t raw_name = 0;
    std::uint32_t raw_types = 0;
    std::uint32_t raw_imp = 0;
    std::uint64_t types_field = 0;
    std::uint64_t imp_field = 0;
    if (!field_va(entry_va, 4, types_field) || !field_va(entry_va, 8, imp_field) ||
        !read_u32_at(entry_va, raw_name) || !read_u32_at(types_field, raw_types) ||
        !read_u32_at(imp_field, raw_imp)) {
      return false;
    }
    std::uint64_t name_target = 0;
    std::uint64_t imp_target = 0;
    if (!signed_add(entry_va, static_cast<std::int32_t>(raw_name), name_target) ||
        !signed_add(types_field, static_cast<std::int32_t>(raw_types), types_va) ||
        !signed_add(imp_field, static_cast<std::int32_t>(raw_imp), imp_target)) {
      return false;
    }
    method.imp = imp_target;
    if (direct_selector) {
      return name_at(name_target, method.selector);
    }
    std::uint64_t selector_ptr = 0;
    return read_pointer_at(name_target, selector_ptr) && name_at(selector_ptr, method.selector);
  }

  void walk_classes(const Section& section) {
    const ByteReader slots(file_.subspan(static_cast<std::size_t>(section.file_offset),
                                         static_cast<std::size_t>(section.file_size)));
    const std::uint64_t count = section.file_size / ptrsize();
    if (section.file_size % ptrsize() != 0) {
      ++out_.malformed;
    }
    for (std::uint64_t i = 0; i < count; ++i) {
      std::uint64_t class_va = 0;
      if (!read_pointer_in(slots, i * ptrsize(), class_va)) {
        ++out_.malformed;
        continue;
      }
      if (class_va == 0 || class_va % ptrsize() != 0 || visited_classes_.count(class_va) != 0) {
        ++out_.malformed;
        continue;
      }
      visited_classes_.insert(class_va);
      RoInfo ro;
      if (!read_ro(class_va, ro)) {
        ++out_.malformed;
        continue;
      }
      ObjcClass cls;
      cls.name = ro.name;
      cls.address = class_va;
      cls.instance_start = ro.instance_start;
      cls.instance_size = ro.instance_size;
      std::uint64_t superclass_field = 0;
      if (field_va(class_va, ptrsize(), superclass_field)) {
        (void)read_pointer_at(superclass_field, cls.superclass_address);
      }
      class_index_.emplace(class_va, out_.classes.size());
      read_method_list(ro.base_methods, false, cls.methods);
      read_protocol_list(ro.base_protocols, cls.protocols);
      read_ivar_list(ro.ivars, cls.ivars);
      read_property_list(ro.base_properties, cls.properties);
      // Class methods live on the metaclass, reached through isa (walked once: a crafted
      // isa cycle or a shared metaclass is bounded by the visited set, never chased).
      std::uint64_t isa = 0;
      if (read_pointer_at(class_va, isa) && isa != 0 && isa != class_va &&
          visited_meta_.count(isa) == 0) {
        visited_meta_.insert(isa);
        RoInfo meta;
        if (read_ro(isa, meta)) {
          read_method_list(meta.base_methods, true, cls.methods);
        } else {
          ++out_.malformed;
        }
      }
      out_.classes.push_back(std::move(cls));
    }
    // Resolve superclass names only against classes listed in this image (external roots like
    // NSObject stay empty rather than guessed or counted malformed).
    for (ObjcClass& cls : out_.classes) {
      if (cls.superclass_address == 0) {
        continue;
      }
      const auto found = class_index_.find(cls.superclass_address);
      if (found != class_index_.end()) {
        cls.superclass_name = out_.classes[found->second].name;
      }
    }
  }

  /// A `category_t` {name, cls, instanceMethods, classMethods, protocols} named by a
  /// `__objc_catlist` pointer. The class is resolved against the class list just walked: a
  /// category on a class the image does not list is skipped and counted (an orphan), never
  /// attached by guess. Both method lists are read in either form, exactly like a class's;
  /// the protocol pointer is not walked, as a class's is not.
  void walk_categories(const Section& section) {
    const ByteReader slots(file_.subspan(static_cast<std::size_t>(section.file_offset),
                                         static_cast<std::size_t>(section.file_size)));
    const std::uint64_t count = section.file_size / ptrsize();
    if (section.file_size % ptrsize() != 0) {
      ++out_.malformed;
    }
    std::set<std::uint64_t> visited;
    for (std::uint64_t i = 0; i < count; ++i) {
      std::uint64_t category_va = 0;
      if (!read_pointer_in(slots, i * ptrsize(), category_va) || category_va == 0 ||
          category_va % ptrsize() != 0 || !visited.insert(category_va).second) {
        ++out_.malformed;
        continue;
      }
      std::uint64_t name_field = 0;
      std::uint64_t name_ptr = 0;
      std::string name;
      if (!field_va(category_va, 0, name_field) || !read_pointer_at(name_field, name_ptr) ||
          !name_at(name_ptr, name)) {
        ++out_.malformed;
        continue;
      }
      std::uint64_t cls_field = 0;
      std::uint64_t cls_ptr = 0;
      if (!field_va(category_va, ptrsize(), cls_field) || !read_pointer_at(cls_field, cls_ptr)) {
        ++out_.malformed;
        continue;
      }
      const auto listed = class_index_.find(cls_ptr);
      if (listed == class_index_.end()) {
        ++out_.malformed;  // orphan: the class this category extends is not in the class list
        continue;
      }
      std::uint64_t instance_field = 0;
      std::uint64_t instance_list = 0;
      std::uint64_t class_field = 0;
      std::uint64_t class_list = 0;
      std::uint64_t protocols_field = 0;
      std::uint64_t protocols_list = 0;
      if (!field_va(category_va, 2 * ptrsize(), instance_field) ||
          !read_pointer_at(instance_field, instance_list) ||
          !field_va(category_va, 3 * ptrsize(), class_field) ||
          !read_pointer_at(class_field, class_list) ||
          !field_va(category_va, 4 * ptrsize(), protocols_field) ||
          !read_pointer_at(protocols_field, protocols_list)) {
        ++out_.malformed;
        continue;
      }
      ObjcCategory category;
      category.name = std::move(name);
      category.class_name = out_.classes[listed->second].name;
      category.class_address = cls_ptr;
      read_method_list(instance_list, false, category.methods);
      read_method_list(class_list, true, category.methods);
      read_protocol_list(protocols_list, category.protocols);
      out_.categories.push_back(std::move(category));
    }
  }

  void walk_selrefs(const Section& section) {
    const ByteReader slots(file_.subspan(static_cast<std::size_t>(section.file_offset),
                                         static_cast<std::size_t>(section.file_size)));
    const std::uint64_t count = section.file_size / ptrsize();
    if (section.file_size % ptrsize() != 0) {
      ++out_.malformed;
    }
    for (std::uint64_t i = 0; i < count; ++i) {
      std::uint64_t slot_va = 0;
      std::uint64_t selector_ptr = 0;
      std::string selector;
      if (!read_pointer_in(slots, i * ptrsize(), selector_ptr) ||
          checked::add_overflow(section.address, i * ptrsize(), slot_va) ||
          !name_at(selector_ptr, selector)) {
        ++out_.malformed;
        continue;
      }
      out_.selector_refs.emplace(slot_va, std::move(selector));
    }
  }

  const BinaryImage& image_;
  std::span<const std::byte> file_;
  ByteReader reader_;
  ObjcReadLimits limits_;
  ObjcMetadata out_;
  std::size_t total_methods_ = 0;
  std::size_t metadata_entries_ = 0;
  std::size_t metadata_bytes_ = 0;
  std::set<std::uint64_t> visited_classes_;
  std::set<std::uint64_t> visited_meta_;
  /// class_t address to the index of the class in `out_.classes`, from the class-list walk;
  /// a category resolves its class through it.
  std::map<std::uint64_t, std::size_t> class_index_;
};

bool section_present(const Section* section) {
  return section != nullptr && section->has_file_data && section->file_size > 0;
}

}  // namespace

Result<ObjcMetadata> read_objc_of_image(const BinaryImage& image, std::span<const std::byte> file,
                                        ObjcReadLimits limits) {
  if (image.format != BinaryFormat::MachO) {
    return ObjcMetadata{};
  }
  const Section* classlist = find_objc_section(image, "__objc_classlist");
  const Section* catlist = find_objc_section(image, "__objc_catlist");
  const Section* selrefs = find_objc_section(image, "__objc_selrefs");
  const bool has_classes = section_present(classlist);
  const bool has_categories = section_present(catlist);
  const bool has_selrefs = section_present(selrefs);
  if (!has_classes && !has_categories && !has_selrefs) {
    return ObjcMetadata{};
  }
  // Pointer encoding first: below this gate every pointer is a plain virtual address.
  if (image.macho_filetype == kMhObject) {
    return objc_error(Status::Unsupported, "objc.object_file",
                      "Objective-C metadata in a Mach-O object file needs its relocations, "
                      "which are not applied; the metadata is not read",
                      has_classes ? classlist->file_offset
                                  : (has_categories ? catlist->file_offset : selrefs->file_offset));
  }
  if (image.chained_fixups_size != 0) {
    return objc_error(Status::Unsupported, "objc.chained_fixups",
                      "the image uses dyld chained fixups, so its pointers are not plain "
                      "addresses; Objective-C metadata is not read (decoding chained "
                      "fixups is separate work)",
                      image.chained_fixups_offset);
  }
  if (image.bits != 32 && image.bits != 64) {
    return objc_error(Status::InvalidInput, "objc.bad_pointer_size",
                      "the image is neither 32-bit nor 64-bit", 0);
  }
  for (const Section* section :
       {has_classes ? classlist : nullptr, has_categories ? catlist : nullptr,
        has_selrefs ? selrefs : nullptr}) {
    if (section != nullptr &&
        !checked::in_range(section->file_offset, section->file_size, file.size())) {
      return objc_error(Status::InvalidInput, "objc.outside_file",
                        "an Objective-C section lies outside the file", section->file_offset);
    }
  }
  const std::uint64_t ptrsize = image.is_64_bit() ? 8 : 4;
  if (has_classes && classlist->file_size / ptrsize > limits.max_classes) {
    return Result<ObjcMetadata>(Diagnostic::make(
        Status::ResourceLimit, "objc.too_many_classes",
        "the Objective-C class list lists more classes than the limit", classlist->file_offset));
  }
  if (has_categories && catlist->file_size / ptrsize > limits.max_categories) {
    return Result<ObjcMetadata>(
        Diagnostic::make(Status::ResourceLimit, "objc.too_many_categories",
                         "the Objective-C category list lists more categories than the limit",
                         catlist->file_offset));
  }
  if (has_selrefs && selrefs->file_size / ptrsize > limits.max_selector_refs) {
    return Result<ObjcMetadata>(Diagnostic::make(
        Status::ResourceLimit, "objc.too_many_selector_refs",
        "the selector-reference section lists more slots than the limit", selrefs->file_offset));
  }
  Walker walker(image, file, limits);
  return walker.run(has_classes ? classlist : nullptr, has_categories ? catlist : nullptr,
                    has_selrefs ? selrefs : nullptr);
}

}  // namespace donkey
