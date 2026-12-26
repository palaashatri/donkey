#pragma once

// Mach-O Objective-C runtime metadata (G25-T3): the class list, each class's instance and class
// method lists, the category list, and the selector-reference slots. The on-disk layout is the
// one `llvm-objdump --objc-meta-data` prints: a `class_t` {isa, superclass, cache, vtable, data}
// whose data word, with its low fast-flag bits stripped, names the `class_ro_t` in the file
// holding the class name and the base method list; the metaclass reached through `isa` holds
// the class methods. (The runtime's `class_rw_t` is the in-memory replacement made when a
// class is realized; it is never the on-disk form.) A method list is either absolute (three
// pointers: selector, types, imp) or relative (three 32-bit offsets from each field's own
// address), selected by the 0x80000000 flag in its header; a relative selector offset reaches
// a `__objc_selrefs` slot unless the 0x40000000 direct flag is set. A category is a
// `category_t` {name, cls, instanceMethods, classMethods, protocols} named by a
// `__objc_catlist` pointer, its class resolved against the class list. Reads bytes only;
// nothing is run, and no pointer is followed without a bounds check against the image.

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// Caps on counts taken from the file, in the `kEhFrameMaxRecords` style: no allocation or
/// walk is sized from file data past one of these. A class, category or selector-ref count
/// over its cap refuses the whole read; a method count over a cap counts the list malformed
/// (per list) or stops the walk truncated (in total), and the rest stands.
inline constexpr std::size_t kObjcMaxClasses = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxCategories = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxMethodsPerClass = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxTotalMethods = std::size_t{1} << 20;
inline constexpr std::size_t kObjcMaxProtocolsPerOwner = std::size_t{1} << 12;
inline constexpr std::size_t kObjcMaxIvarsPerClass = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxPropertiesPerClass = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxSelectorRefs = std::size_t{1} << 20;
/// Protocol, ivar and property entries read over all classes and categories, and the string
/// bytes kept from them. Many owners can share one list, so per-owner limits alone do not bound.
inline constexpr std::size_t kObjcMaxTotalMetadata = std::size_t{1} << 20;
inline constexpr std::size_t kObjcMaxTotalMetadataBytes = std::size_t{64} << 20;
/// Class, category and selector strings are kept only when printable ASCII within this length.
inline constexpr std::size_t kObjcMaxNameLength = 1024;

struct ObjcReadLimits {
  std::size_t max_classes = kObjcMaxClasses;
  std::size_t max_categories = kObjcMaxCategories;
  std::size_t max_methods_per_class = kObjcMaxMethodsPerClass;
  std::size_t max_total_methods = kObjcMaxTotalMethods;
  std::size_t max_protocols_per_owner = kObjcMaxProtocolsPerOwner;
  std::size_t max_ivars_per_class = kObjcMaxIvarsPerClass;
  std::size_t max_properties_per_class = kObjcMaxPropertiesPerClass;
  std::size_t max_selector_refs = kObjcMaxSelectorRefs;
  std::size_t max_total_metadata = kObjcMaxTotalMetadata;
  std::size_t max_total_metadata_bytes = kObjcMaxTotalMetadataBytes;
};

struct ObjcMethod {
  std::string selector;
  /// The implementation address as read (0 or outside every executable section included: the
  /// reader keeps the method, the analysis seed gate decides).
  std::uint64_t imp = 0;
  /// The method type encoding, kept unparsed; empty when its pointer could not be read.
  std::string types;
  /// True for a class method (from the metaclass's list), false for an instance method.
  bool is_class_method = false;
};

struct ObjcIvar {
  std::string name;
  /// The ObjC type encoding string; empty when absent or unreadable.
  std::string type;
  /// Log2 byte alignment from `ivar_t::alignmentRaw`.
  std::uint32_t alignment_log2 = 0;
  std::uint32_t size = 0;
  /// Virtual address of the `int32_t` offset variable (`ivar_t::offset`).
  std::uint64_t offset_var_address = 0;
  /// Mapped value of the offset variable when readable in the image.
  std::optional<std::int32_t> offset;
};

struct ObjcProperty {
  std::string name;
  /// The raw ObjC property attribute string (e.g. `T@"NSString",C,N,V_title`).
  std::string attributes;
};

struct ObjcClass {
  std::string name;
  /// The `class_t` address named by the class list.
  std::uint64_t address = 0;
  /// Instance methods first, then class methods, each in list order.
  std::vector<ObjcMethod> methods;
  /// The `class_t::superclass` pointer as read; 0 for a root class.
  std::uint64_t superclass_address = 0;
  /// Resolved against `__objc_classlist`; empty when external/unlisted (never guessed).
  std::string superclass_name;
  std::uint32_t instance_start = 0;
  std::uint32_t instance_size = 0;
  /// Adopted protocol names from `class_ro_t::baseProtocols`.
  std::vector<std::string> protocols;
  /// Instance variables from `class_ro_t::ivars`.
  std::vector<ObjcIvar> ivars;
  /// Properties from `class_ro_t::baseProperties`.
  std::vector<ObjcProperty> properties;
};

struct ObjcCategory {
  /// The category name from the `category_t` (the part in parentheses in `-[Foo(Extras) sel]`).
  std::string name;
  /// The class name resolved through `__objc_classlist`. A category whose `cls` is not a
  /// listed class is skipped and counted in `malformed` (its methods are not guessed at).
  std::string class_name;
  /// The `class_t` the category's `cls` names.
  std::uint64_t class_address = 0;
  /// Instance methods first, then class methods, each in list order.
  std::vector<ObjcMethod> methods;
  /// Adopted protocol names from `category_t::protocols`.
  std::vector<std::string> protocols;
};

struct ObjcMetadata {
  /// Classes in class-list order. A class with an unreadable name or an unmapped `class_t`
  /// is absent and counted in `malformed`; its methods are not guessed at.
  std::vector<ObjcClass> classes;
  /// Categories in `__objc_catlist` order. A category with an unreadable name, an unmapped
  /// `category_t`, or a class not in the class list is absent and counted in `malformed`;
  /// its methods are not guessed at.
  std::vector<ObjcCategory> categories;
  /// Selector-reference slots that could be read: slot address to selector string. A slot to
  /// a call site is a data cross-reference the analysis already has; associating a slot with
  /// the `objc_msgSend` call it feeds is the analysis's block-local dataflow (G25-T3
  /// follow-up), for a direct call to a named `objc_msgSend` whose selector register
  /// provably holds the slot's contents — never guessed from proximity.
  std::map<std::uint64_t, std::string> selector_refs;
  /// Entries skipped as unreadable: a bad class/ro/method-list/selector/selref/category
  /// pointer, a category whose class is not listed, a bad entry size, a list running past its
  /// section, or a name outside the printable/length rule. Each is skipped, never repaired.
  std::size_t malformed = 0;
  /// The walk stopped at a total limit with lists unread; the classes read stand.
  bool truncated = false;
};

/// The Objective-C metadata of a Mach-O image: the `__objc_classlist` section (in `__DATA`,
/// `__DATA_CONST` or `__DATA_DIRTY`), the `__objc_catlist` section and the `__objc_selrefs`
/// section. An image of any other format, and a Mach-O image with none of them, yields an
/// empty result, not an error.
/// An image that has one of them is refused whole when its pointers cannot be plain
/// addresses:
/// - `objc.chained_fixups`: it carries LC_DYLD_CHAINED_FIXUPS, so its pointers are
///   dyld-encoded fixups this reader does not decode;
/// - `objc.object_file`: it is an MH_OBJECT, whose section pointers need relocations;
/// - `objc.outside_file`: a class-list, category-list or selref section lies outside the
///   file bytes;
/// - `objc.too_many_classes` / `objc.too_many_categories` / `objc.too_many_selector_refs`:
///   a section count over the cap;
/// - `objc.bad_pointer_size`: the image is neither 32- nor 64-bit.
[[nodiscard]] Result<ObjcMetadata> read_objc_of_image(const BinaryImage& image,
                                                      std::span<const std::byte> file,
                                                      ObjcReadLimits limits = {});

}  // namespace donkey
