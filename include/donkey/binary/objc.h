#pragma once

// Mach-O Objective-C runtime metadata (G25-T3): the class list, each class's instance and class
// method lists, and the selector-reference slots. The on-disk layout is the one
// `llvm-objdump --objc-meta-data` prints: a `class_t` {isa, superclass, cache, vtable, data}
// whose data word, with its low fast-flag bits stripped, names the `class_ro_t` in the file
// holding the class name and the base method list; the metaclass reached through `isa` holds
// the class methods. (The runtime's `class_rw_t` is the in-memory replacement made when a
// class is realized; it is never the on-disk form.) A method list is either absolute (three
// pointers: selector, types, imp) or relative (three 32-bit offsets from each field's own
// address), selected by the 0x80000000 flag in its header; a relative selector offset reaches
// a `__objc_selrefs` slot unless the 0x40000000 direct flag is set. Reads bytes only; nothing
// is run, and no pointer is followed without a bounds check against the image.

#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// Caps on counts taken from the file, in the `kEhFrameMaxRecords` style: no allocation or
/// walk is sized from file data past one of these. A class or selector-ref count over its cap
/// refuses the whole read; a method count over a cap counts the list malformed (per class) or
/// stops the walk truncated (in total), and the rest stands.
inline constexpr std::size_t kObjcMaxClasses = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxMethodsPerClass = std::size_t{1} << 16;
inline constexpr std::size_t kObjcMaxTotalMethods = std::size_t{1} << 20;
inline constexpr std::size_t kObjcMaxSelectorRefs = std::size_t{1} << 20;
/// Class and selector strings are kept only when printable ASCII within this length.
inline constexpr std::size_t kObjcMaxNameLength = 1024;

struct ObjcReadLimits {
  std::size_t max_classes = kObjcMaxClasses;
  std::size_t max_methods_per_class = kObjcMaxMethodsPerClass;
  std::size_t max_total_methods = kObjcMaxTotalMethods;
  std::size_t max_selector_refs = kObjcMaxSelectorRefs;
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

struct ObjcClass {
  std::string name;
  /// The `class_t` address named by the class list.
  std::uint64_t address = 0;
  /// Instance methods first, then class methods, each in list order.
  std::vector<ObjcMethod> methods;
};

struct ObjcMetadata {
  /// Classes in class-list order. A class with an unreadable name or an unmapped `class_t`
  /// is absent and counted in `malformed`; its methods are not guessed at.
  std::vector<ObjcClass> classes;
  /// Selector-reference slots that could be read: slot address to selector string. A slot to
  /// a call site is a data cross-reference the analysis already has; associating a slot with
  /// the `objc_msgSend` call it feeds is the analysis's block-local dataflow (G25-T3
  /// follow-up), for a direct call to a named `objc_msgSend` whose selector register
  /// provably holds the slot's contents — never guessed from proximity.
  std::map<std::uint64_t, std::string> selector_refs;
  /// Entries skipped as unreadable: a bad class/ro/method-list/selector/selref pointer, a
  /// bad entry size, a list running past its section, or a name outside the printable/length
  /// rule. Each is skipped, never repaired.
  std::size_t malformed = 0;
  /// The walk stopped at the total-method limit with lists unread; the classes read stand.
  bool truncated = false;
};

/// The Objective-C metadata of a Mach-O image: the `__objc_classlist` section (in `__DATA`,
/// `__DATA_CONST` or `__DATA_DIRTY`) and the `__objc_selrefs` section. An image of any other
/// format, and a Mach-O image with neither section, yields an empty result, not an error.
/// An image that has either section is refused whole when its pointers cannot be plain
/// addresses:
/// - `objc.chained_fixups`: it carries LC_DYLD_CHAINED_FIXUPS, so its pointers are
///   dyld-encoded fixups this reader does not decode;
/// - `objc.object_file`: it is an MH_OBJECT, whose section pointers need relocations;
/// - `objc.outside_file`: a class-list or selref section lies outside the file bytes;
/// - `objc.too_many_classes` / `objc.too_many_selector_refs`: a section count over the cap;
/// - `objc.bad_pointer_size`: the image is neither 32- nor 64-bit.
[[nodiscard]] Result<ObjcMetadata> read_objc_of_image(const BinaryImage& image,
                                                      std::span<const std::byte> file,
                                                      ObjcReadLimits limits = {});

}  // namespace donkey
