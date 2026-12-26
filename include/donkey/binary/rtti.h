#pragma once

// Itanium C++ ABI RTTI and vtables (G10-T3), read from ELF images of x86-64 and AArch64.
// Classes come from the `_ZTI` typeinfo objects, their vtables from the matching `_ZTV`
// symbols. Nothing is executed and no call site is rewritten: this is a description of the
// class layout that other views and the decompiler may read.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// The shape of a class's typeinfo object, from the ABI's `__class_type_info` family.
enum class RttiKind : std::uint8_t {
  Class,     ///< no base classes (`__class_type_info`)
  Single,    ///< one base class (`__si_class_type_info`)
  Multiple,  ///< several base classes (`__vmi_class_type_info`)
};

const char* rtti_kind_name(RttiKind kind) noexcept;

/// One entry of a vtable group. `address` is 0 for a null entry (an abstract class's
/// destructor slots are null in the final image). An entry that is a symbol relocation has
/// no address here; its `name` is the symbol it names.
struct RttiSlot {
  std::uint64_t address = 0;
  std::string name;  ///< demangled symbol at `address`, or the import it calls; "" if unknown
  bool pure_virtual = false;  ///< the entry calls `__cxa_pure_virtual`
};

/// One subobject's function table inside a class's vtable symbol. Group 0 is the primary
/// vtable; later groups belong to base subobjects and have their own offset-to-top.
struct RttiVtableGroup {
  /// Address of the group's first function slot: the vptr value an object of this subobject
  /// holds (Itanium: after the offset-to-top and typeinfo pair; MSVC: the vftable itself). 0
  /// when the group has no address.
  std::uint64_t address = 0;
  std::int64_t offset_to_top = 0;
  std::vector<RttiSlot> slots;
};

/// One base-class entry decoded from RTTI (Itanium `__si_class_type_info` /
/// `__vmi_class_type_info` base table).
struct RttiBaseDetail {
  std::uint64_t typeinfo_address = 0;
  /// Non-virtual: signed byte offset of the base subobject inside this class.
  /// Itanium virtual: signed vtable offset relative to the primary vptr address point.
  std::int64_t offset = 0;
  /// For Itanium virtual bases whose vbase-offset slot lies strictly inside the primary vtable
  /// prefix before `offset_to_top`: the resolved runtime byte offset of the virtual base.
  std::optional<std::int64_t> resolved_vbase_offset;
  bool is_virtual = false;
  bool is_public = true;
};

struct RttiClass {
  std::string name;             ///< demangled class name, e.g. "ns::Box"
  std::string typeinfo_symbol;  ///< the mangled `_ZTI` name
  std::uint64_t typeinfo_address = 0;
  RttiKind kind = RttiKind::Class;
  std::vector<std::uint64_t>
      bases;  ///< typeinfo addresses of the direct non-virtual bases, in order
  /// The virtual bases the hierarchy names (MSVC from a base descriptor with a virtual base
  /// table displacement; Itanium from `__vmi_class_type_info` entries with `__virtual_mask`).
  /// A virtual base is shared and has no fixed offset, so it is not in `bases`; each appears once,
  /// in the order it first appears. Empty when there are none.
  std::vector<std::uint64_t> virtual_bases;
  /// MSVC only: every direct base, virtual ones included, in declaration order.
  std::vector<std::uint64_t> direct_bases;
  /// Detailed base-class records (populated by the Itanium reader; empty for MSVC). For classes
  /// with virtual bases, secondary-group vcall-offset prefixes before secondary headers are not
  /// yet separated from the preceding group's slots.
  std::vector<RttiBaseDetail> base_details;
  std::uint64_t vtable_address = 0;  ///< 0 when no `_ZTV` symbol exists
  std::vector<RttiVtableGroup> groups;
};

struct RttiInfo {
  std::vector<RttiClass> classes;  ///< sorted by typeinfo address
  std::vector<Diagnostic> diagnostics;
  bool partial = false;
  /// The image's pointer size: a vtable group's slots are that far apart.
  std::uint8_t pointer_size = 8;
};

struct RttiOptions {
  std::size_t max_classes = 100'000;
  std::size_t max_slots = 1'000'000;
};

/// Reads the classes of an ELF image (64-bit, little-endian, x86-64 or AArch64). Other
/// images return `rtti.unsupported_image` (Unsupported). Relocations are read from
/// `.rela.dyn`, so pointers in position-independent images resolve to their addends. Malformed
/// entries become diagnostics and `partial`, never guesses.
[[nodiscard]] Result<RttiInfo> read_itanium_rtti(const BinaryImage& image,
                                                 std::span<const std::byte> data,
                                                 const RttiOptions& options = {});

/// The MSVC C++ RTTI of an x86 or x64 PE image: complete object locators, type descriptors and
/// class hierarchy descriptors (G10-T3). Names are the decorated class names read back. Slots are
/// read while the entries point at code (the MSVC vftable has no count). Other images are refused.
[[nodiscard]] Result<RttiInfo> read_msvc_rtti(const BinaryImage& image,
                                              std::span<const std::byte> data,
                                              const RttiOptions& options = {});

/// The C++ RTTI of an image by its format: Itanium for ELF, MSVC for x86 and x64 PE. Anything else
/// is refused with `rtti.unsupported_image`.
[[nodiscard]] Result<RttiInfo> read_rtti(const BinaryImage& image, std::span<const std::byte> data,
                                         const RttiOptions& options = {});

/// Every direct base once, virtual ones included, in declaration order where the reader recorded
/// it (Itanium's `base_details`), else `bases`.
[[nodiscard]] std::vector<std::uint64_t> rtti_direct_bases(const RttiClass& cls);

/// The class whose typeinfo object is at `typeinfo_address`, or nullptr.
[[nodiscard]] const RttiClass* find_rtti_class(const RttiInfo& info,
                                               std::uint64_t typeinfo_address) noexcept;

/// A function-table entry found by its address: the class, its group and the slot in it.
struct RttiSlotMatch {
  const RttiClass* cls = nullptr;
  std::size_t group = 0;
  std::size_t slot = 0;
};

/// The vtable slot at `slot_address` (the address a vptr plus a slot index names), or nullopt.
/// A group is searched by its first slot's address, so a null (pure virtual) slot is found too,
/// and so is an MSVC slot with no symbol. A group with no address is not searched.
[[nodiscard]] std::optional<RttiSlotMatch> find_rtti_slot(const RttiInfo& info,
                                                          std::uint64_t slot_address) noexcept;

/// The display name of a slot: its demangled function name, or, when the image has no name for
/// it, `Class::vtable[N]` with N its index over the class's groups (primary group first). Never
/// empty for a class read.
[[nodiscard]] std::string rtti_slot_name(const RttiClass& cls, std::size_t group, std::size_t slot);

}  // namespace donkey
