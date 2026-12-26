#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"

namespace {

donkey::RttiInfo read_classes(const std::string& path) {
  auto loaded = donkey::load_binary(path);
  EXPECT_TRUE(loaded.has_value()) << path;
  if (!loaded) {
    return {};
  }
  auto info = donkey::read_itanium_rtti(loaded.value().image, loaded.value().data);
  EXPECT_TRUE(info.has_value()) << info.diagnostic().code;
  return info.has_value() ? info.value() : donkey::RttiInfo{};
}

const donkey::RttiClass* named_class(const donkey::RttiInfo& info, const std::string& name) {
  for (const auto& cls : info.classes) {
    if (cls.name == name) {
      return &cls;
    }
  }
  return nullptr;
}

std::vector<std::string> slot_names(const donkey::RttiVtableGroup& group) {
  std::vector<std::string> names;
  for (const auto& slot : group.slots) {
    names.push_back(slot.pure_virtual ? slot.name + " [pure]" : slot.name);
  }
  return names;
}

/// The class graph and vtables of tests/fixtures/rtti/hierarchy.cpp. The expected names
/// and slots were read from `gdb` on the non-PIE build (`x/a` of each vtable and typeinfo),
/// and the PIE build must give the same graph.
void expect_hierarchy(const donkey::RttiInfo& info) {
  EXPECT_FALSE(info.partial);
  EXPECT_EQ(info.classes.size(), 6U);

  const auto* shape = named_class(info, "Shape");
  ASSERT_NE(shape, nullptr);
  EXPECT_EQ(shape->kind, donkey::RttiKind::Class);
  EXPECT_TRUE(shape->bases.empty());
  ASSERT_EQ(shape->groups.size(), 1U);
  // The two destructor slots of an abstract class are compiler-dependent: GCC leaves them null
  // (the gdb oracle), Clang fills them with the destructor. Both are accepted; the rest is exact.
  const auto& shape_slots = shape->groups[0].slots;
  ASSERT_EQ(shape_slots.size(), 4U);
  for (std::size_t i = 0; i < 2; ++i) {
    const bool null_slot = shape_slots[i].address == 0 && shape_slots[i].name.empty();
    const bool destructor = shape_slots[i].name == "Shape::~Shape()";
    EXPECT_TRUE(null_slot || destructor) << "slot " << i << " is " << shape_slots[i].name;
  }
  EXPECT_EQ(shape_slots[2].name, "__cxa_pure_virtual");
  EXPECT_TRUE(shape_slots[2].pure_virtual);
  EXPECT_EQ(shape_slots[3].name, "Shape::label() const");

  const auto* named = named_class(info, "Named");
  ASSERT_NE(named, nullptr);
  EXPECT_EQ(named->kind, donkey::RttiKind::Class);
  ASSERT_EQ(named->groups.size(), 1U);
  EXPECT_EQ(slot_names(named->groups[0]),
            (std::vector<std::string>{"Named::name() const", "Named::rank() const"}));

  const auto* lone = named_class(info, "Lone");
  ASSERT_NE(lone, nullptr);
  EXPECT_EQ(lone->kind, donkey::RttiKind::Class);
  ASSERT_EQ(lone->groups.size(), 1U);
  EXPECT_EQ(slot_names(lone->groups[0]),
            (std::vector<std::string>{"Lone::ping()", "Lone::pong(int)"}));

  const auto* square = named_class(info, "Square");
  ASSERT_NE(square, nullptr);
  EXPECT_EQ(square->kind, donkey::RttiKind::Single);
  ASSERT_EQ(square->bases.size(), 1U);
  EXPECT_EQ(square->bases[0], shape->typeinfo_address);
  ASSERT_EQ(square->groups.size(), 1U);
  EXPECT_EQ(slot_names(square->groups[0]),
            (std::vector<std::string>{"Square::~Square()", "Square::~Square()",
                                      "Square::area() const", "Square::label() const"}));

  const auto* cube = named_class(info, "Cube");
  ASSERT_NE(cube, nullptr);
  EXPECT_EQ(cube->kind, donkey::RttiKind::Single);
  ASSERT_EQ(cube->bases.size(), 1U);
  EXPECT_EQ(cube->bases[0], square->typeinfo_address);
  EXPECT_EQ(slot_names(cube->groups[0]),
            (std::vector<std::string>{"Cube::~Cube()", "Cube::~Cube()", "Cube::area() const",
                                      "Square::label() const"}));

  // Two bases: the primary group, then the Named subobject's group, whose offset-to-top is -16
  // and whose first entry is the thunk that adjusts `this` before `Tagged::name()`.
  const auto* tagged = named_class(info, "Tagged");
  ASSERT_NE(tagged, nullptr);
  EXPECT_EQ(tagged->kind, donkey::RttiKind::Multiple);
  ASSERT_EQ(tagged->bases.size(), 2U);
  EXPECT_EQ(tagged->bases[0], shape->typeinfo_address);
  EXPECT_EQ(tagged->bases[1], named->typeinfo_address);
  EXPECT_TRUE(tagged->virtual_bases.empty());
  ASSERT_EQ(tagged->base_details.size(), 2U);
  EXPECT_EQ(tagged->base_details[0].typeinfo_address, shape->typeinfo_address);
  EXPECT_EQ(tagged->base_details[0].offset, 0);
  EXPECT_FALSE(tagged->base_details[0].is_virtual);
  EXPECT_TRUE(tagged->base_details[0].is_public);
  EXPECT_FALSE(tagged->base_details[0].resolved_vbase_offset.has_value());
  EXPECT_EQ(tagged->base_details[1].typeinfo_address, named->typeinfo_address);
  EXPECT_EQ(tagged->base_details[1].offset, 16);
  EXPECT_FALSE(tagged->base_details[1].is_virtual);
  EXPECT_TRUE(tagged->base_details[1].is_public);
  ASSERT_EQ(tagged->groups.size(), 2U);
  EXPECT_EQ(tagged->groups[0].offset_to_top, 0);
  EXPECT_EQ(
      slot_names(tagged->groups[0]),
      (std::vector<std::string>{"Tagged::~Tagged()", "Tagged::~Tagged()", "Tagged::area() const",
                                "Shape::label() const", "Tagged::name() const"}));
  EXPECT_EQ(tagged->groups[1].offset_to_top, -16);
  EXPECT_EQ(slot_names(tagged->groups[1]),
            (std::vector<std::string>{"non-virtual thunk to Tagged::name() const",
                                      "Named::rank() const"}));

  // The lookup by typeinfo address finds the same class.
  const auto* found = donkey::find_rtti_class(info, square->typeinfo_address);
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->name, "Square");
  EXPECT_EQ(donkey::find_rtti_class(info, 1), nullptr);
}

/// The file's bytes with every pointer that a RELATIVE relocation fills set to zero. What is
/// left in the file is then only the relocation table, so the reader can learn those
/// pointers from `.rela.dyn` alone.
/// `addends_in_place`, when given, is set if the file holds a non-zero addend at a relocated place.
std::vector<std::byte> without_relative_pointers(const donkey::LoadedBinary& loaded,
                                                 bool* addends_in_place = nullptr) {
  std::vector<std::byte> bytes = loaded.data.to_vector();
  auto u64_at = [&bytes](std::uint64_t offset) {
    std::uint64_t value = 0;
    for (int i = 0; i < 8; ++i) {
      value |= static_cast<std::uint64_t>(std::to_integer<std::uint8_t>(bytes[offset + i]))
               << (8 * i);
    }
    return value;
  };
  // R_X86_64_RELATIVE or R_AARCH64_RELATIVE: the relative type of the image's own architecture.
  const std::uint64_t relative =
      loaded.image.architecture == donkey::Architecture::AArch64 ? 1027 : 8;
  for (const auto& section : loaded.image.sections) {
    if (section.name != ".rela.dyn") {
      continue;
    }
    for (std::uint64_t entry = section.file_offset;
         entry + 24 <= section.file_offset + section.file_size; entry += 24) {
      if ((u64_at(entry + 8) & 0xffffffffU) != relative) {
        continue;
      }
      const auto place = loaded.image.va_to_file_offset(u64_at(entry));
      if (!place) {
        continue;
      }
      if (addends_in_place != nullptr && u64_at(place.value()) != 0) {
        *addends_in_place = true;
      }
      for (std::uint64_t i = 0; i < 8; ++i) {
        bytes[place.value() + i] = std::byte{0};
      }
    }
  }
  return bytes;
}

/// The hierarchy fixtures are built by the host toolchain. Itanium RTTI is read from ELF images
/// only, so a host that builds Mach-O or PE fixtures skips those tests instead of expecting a
/// reading it does not give.
bool host_fixture_is_elf(const std::string& path) {
  auto loaded = donkey::load_binary(path);
  return loaded.has_value() && loaded.value().image.format == donkey::BinaryFormat::Elf;
}

}  // namespace

// Position-independent executables store every vtable pointer as a relocation addend; the
// non-PIE build stores it in the file. Both must describe the same classes.
TEST(Rtti, ReadsThePieHierarchyFromRelocations) {
  if (!host_fixture_is_elf(DONKEY_TEST_HIERARCHY_PATH)) {
    GTEST_SKIP() << "the host builds the hierarchy fixture as a non-ELF image";
  }
  expect_hierarchy(read_classes(DONKEY_TEST_HIERARCHY_PATH));
}

TEST(Rtti, PiePointersComeFromTheRelocationTableNotTheFile) {
  if (!host_fixture_is_elf(DONKEY_TEST_HIERARCHY_PATH)) {
    GTEST_SKIP() << "the host builds the hierarchy fixture as a non-ELF image";
  }
  auto loaded = donkey::load_binary(DONKEY_TEST_HIERARCHY_PATH);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  bool addends_in_place = false;
  const std::vector<std::byte> zeroed =
      without_relative_pointers(loaded.value(), &addends_in_place);
  // GNU ld writes each addend into its place too, so zeroing changes the copy. lld keeps the
  // addends in `.rela.dyn` only, and the places are already zero, so the copy equals the file.
  // The hierarchy read below is then the proof: it needs the relocation table.
  if (addends_in_place) {
    EXPECT_NE(zeroed, loaded.value().data.to_vector());
  }
  // The copy describes the same hierarchy: the vtable and typeinfo pointers come from `.rela.dyn`.
  auto info = donkey::read_itanium_rtti(loaded.value().image, zeroed);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  expect_hierarchy(info.value());
}

TEST(Rtti, ReadsTheNonPieHierarchyFromTheFile) {
  if (!host_fixture_is_elf(DONKEY_TEST_HIERARCHY_NOPIE_PATH)) {
    GTEST_SKIP() << "the host builds the hierarchy fixture as a non-ELF image";
  }
  expect_hierarchy(read_classes(DONKEY_TEST_HIERARCHY_NOPIE_PATH));
}

// AArch64 builds of the same source (tests/fixtures/rtti/PROVENANCE.md). Their PLT entries load
// the GOT slot with ADRP and LDR, so the pure-virtual slot is named through its JUMP_SLOT, and
// the graph is complete (not partial).
TEST(Rtti, ReadsTheAArch64NonPieHierarchyWithItsPltNames) {
  expect_hierarchy(read_classes(std::string(DONKEY_FIXTURE_DIR) + "/rtti/hierarchy-aarch64-nopie"));
}

TEST(Rtti, ReadsTheAArch64PieHierarchyFromRelocations) {
  expect_hierarchy(read_classes(std::string(DONKEY_FIXTURE_DIR) + "/rtti/hierarchy-aarch64-pie"));
}

TEST(Rtti, AnImageWithoutItaniumTypeinfoHasNoClasses) {
  const auto info = read_classes(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-elf-x86_64");
  EXPECT_TRUE(info.classes.empty());
  EXPECT_FALSE(info.partial);
}

TEST(Rtti, OtherFormatsAreUnsupportedNotGuessed) {
  auto loaded =
      donkey::load_binary(std::string(DONKEY_FIXTURE_DIR) + "/binaries/tiny-pe-x86_64.exe");
  ASSERT_TRUE(loaded.has_value());
  const auto info = donkey::read_itanium_rtti(loaded.value().image, loaded.value().data);
  ASSERT_FALSE(info.has_value());
  EXPECT_EQ(info.diagnostic().status, donkey::Status::Unsupported);
  EXPECT_EQ(info.diagnostic().code, "rtti.unsupported_image");
}

namespace {

void append_u64_le(std::vector<std::byte>& out, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    out.push_back(static_cast<std::byte>((value >> (i * 8)) & 0xFFU));
  }
}

void append_u32_le(std::vector<std::byte>& out, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    out.push_back(static_cast<std::byte>((value >> (i * 8)) & 0xFFU));
  }
}

}  // namespace

TEST(Rtti, ReadsItaniumVirtualBasesAndResolvesVbaseOffsetPrefix) {
  constexpr std::uint64_t kDataBase = 0x4000;
  constexpr std::uint64_t kTextBase = 0x2000;
  constexpr std::uint64_t kBaseTi = kDataBase + 0x00;         // 16 bytes
  constexpr std::uint64_t kNonVirtTi = kDataBase + 0x10;      // 16 bytes
  constexpr std::uint64_t kDerivedTi = kDataBase + 0x20;      // 40 bytes (1 virtual base)
  constexpr std::uint64_t kMixedTi = kDataBase + 0x50;        // 72 bytes (3 base entries)
  constexpr std::uint64_t kDerivedVtable = kDataBase + 0xA0;  // 32 bytes
  constexpr std::uint64_t kFnAddr = kTextBase;

  std::vector<std::byte> data(0x100, std::byte{0});
  auto put_u64 = [&](std::uint64_t addr, std::uint64_t val) {
    std::vector<std::byte> tmp;
    append_u64_le(tmp, val);
    const std::size_t off = static_cast<std::size_t>(addr - kDataBase);
    for (std::size_t i = 0; i < 8; ++i) data[off + i] = tmp[i];
  };
  auto put_u32 = [&](std::uint64_t addr, std::uint32_t val) {
    std::vector<std::byte> tmp;
    append_u32_le(tmp, val);
    const std::size_t off = static_cast<std::size_t>(addr - kDataBase);
    for (std::size_t i = 0; i < 4; ++i) data[off + i] = tmp[i];
  };

  // Single virtual base: D : public virtual Base, vbase offset stored at -24 from primary vptr.
  put_u32(kDerivedTi + 16, 0);
  put_u32(kDerivedTi + 20, 1);
  put_u64(kDerivedTi + 24, kBaseTi);
  put_u64(kDerivedTi + 32, static_cast<std::uint64_t>((std::int64_t{-24} << 8) | 0x3));

  // _ZTV1D: [0] vbase offset = 0x10, [1] offset_to_top = 0, [2] &kDerivedTi, [3] &D::f.
  put_u64(kDerivedVtable + 0, 0x10);
  put_u64(kDerivedVtable + 8, 0);
  put_u64(kDerivedVtable + 16, kDerivedTi);
  put_u64(kDerivedVtable + 24, kFnAddr);

  // Mixed hierarchy (no _ZTV): non-virtual private at +8, virtual public out-of-range,
  // duplicate virtual base entry (must deduplicate virtual_bases while preserving base_details).
  put_u32(kMixedTi + 16, 2);
  put_u32(kMixedTi + 20, 3);
  put_u64(kMixedTi + 24, kNonVirtTi);
  put_u64(kMixedTi + 32, static_cast<std::uint64_t>((std::int64_t{8} << 8) | 0x0));
  put_u64(kMixedTi + 40, kBaseTi);
  put_u64(kMixedTi + 48, static_cast<std::uint64_t>((std::int64_t{-40} << 8) | 0x3));
  put_u64(kMixedTi + 56, kBaseTi);
  put_u64(kMixedTi + 64, static_cast<std::uint64_t>((std::int64_t{-48} << 8) | 0x1));

  donkey::BinaryImage image;
  image.path = "<synthetic itanium vbase>";
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.file_size = data.size();

  donkey::Section sec;
  sec.id = donkey::SectionId{1};
  sec.name = ".data.rel.ro";
  sec.file_offset = 0;
  sec.file_size = data.size();
  sec.address = kDataBase;
  sec.virtual_size = data.size();
  sec.readable = true;
  sec.has_file_data = true;
  image.sections.push_back(sec);

  auto add_sym = [&](const char* name, std::uint64_t addr, std::uint64_t size,
                     donkey::SymbolKind kind = donkey::SymbolKind::Object) {
    donkey::Symbol sym;
    sym.name = name;
    sym.address = addr;
    sym.size = size;
    sym.kind = kind;
    image.symbols.push_back(std::move(sym));
  };
  add_sym("_ZTI4Base", kBaseTi, 16);
  add_sym("_ZTI7NonVirt", kNonVirtTi, 16);
  add_sym("_ZTI1D", kDerivedTi, 40);
  add_sym("_ZTV1D", kDerivedVtable, 32);
  add_sym("_ZTI5Mixed", kMixedTi, 72);
  add_sym("_ZN1D1fEv", kFnAddr, 8, donkey::SymbolKind::Function);

  auto res = donkey::read_itanium_rtti(image, data);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_FALSE(res.value().partial);

  const auto* derived = donkey::find_rtti_class(res.value(), kDerivedTi);
  ASSERT_NE(derived, nullptr);
  EXPECT_EQ(derived->kind, donkey::RttiKind::Multiple);
  EXPECT_TRUE(derived->bases.empty());
  ASSERT_EQ(derived->virtual_bases.size(), 1U);
  EXPECT_EQ(derived->virtual_bases[0], kBaseTi);
  ASSERT_EQ(derived->base_details.size(), 1U);
  EXPECT_TRUE(derived->base_details[0].is_virtual);
  EXPECT_TRUE(derived->base_details[0].is_public);
  EXPECT_EQ(derived->base_details[0].offset, -24);
  ASSERT_TRUE(derived->base_details[0].resolved_vbase_offset.has_value());
  EXPECT_EQ(*derived->base_details[0].resolved_vbase_offset, 16);
  ASSERT_EQ(derived->groups.size(), 1U);
  EXPECT_EQ(derived->groups[0].address, kDerivedVtable + 24);
  EXPECT_EQ(derived->groups[0].offset_to_top, 0);
  ASSERT_EQ(derived->groups[0].slots.size(), 1U);
  EXPECT_EQ(derived->groups[0].slots[0].name, "D::f()");

  const auto* mixed = donkey::find_rtti_class(res.value(), kMixedTi);
  ASSERT_NE(mixed, nullptr);
  ASSERT_EQ(mixed->bases.size(), 1U);
  EXPECT_EQ(mixed->bases[0], kNonVirtTi);
  ASSERT_EQ(mixed->virtual_bases.size(), 1U);
  EXPECT_EQ(mixed->virtual_bases[0], kBaseTi);
  ASSERT_EQ(mixed->base_details.size(), 3U);
  EXPECT_FALSE(mixed->base_details[0].is_virtual);
  EXPECT_FALSE(mixed->base_details[0].is_public);
  EXPECT_EQ(mixed->base_details[0].offset, 8);
  EXPECT_TRUE(mixed->base_details[1].is_virtual);
  EXPECT_TRUE(mixed->base_details[1].is_public);
  EXPECT_FALSE(mixed->base_details[1].resolved_vbase_offset.has_value());
  EXPECT_TRUE(mixed->base_details[2].is_virtual);
  EXPECT_FALSE(mixed->base_details[2].is_public);
  EXPECT_FALSE(mixed->base_details[2].resolved_vbase_offset.has_value());
}

TEST(Rtti, OutOfRangeVbaseOffsetStaysUnresolvedWithoutGuessing) {
  constexpr std::uint64_t kDataBase = 0x5000;
  constexpr std::uint64_t kBaseTi = kDataBase + 0x00;
  constexpr std::uint64_t kDerivedTi = kDataBase + 0x10;
  constexpr std::uint64_t kDerivedVtable = kDataBase + 0x40;

  std::vector<std::byte> data(0x80, std::byte{0});
  auto put_u64 = [&](std::uint64_t addr, std::uint64_t val) {
    std::vector<std::byte> tmp;
    append_u64_le(tmp, val);
    const std::size_t off = static_cast<std::size_t>(addr - kDataBase);
    for (std::size_t i = 0; i < 8; ++i) data[off + i] = tmp[i];
  };
  auto put_u32 = [&](std::uint64_t addr, std::uint32_t val) {
    std::vector<std::byte> tmp;
    append_u32_le(tmp, val);
    const std::size_t off = static_cast<std::size_t>(addr - kDataBase);
    for (std::size_t i = 0; i < 4; ++i) data[off + i] = tmp[i];
  };

  put_u32(kDerivedTi + 16, 0);
  put_u32(kDerivedTi + 20, 1);
  put_u64(kDerivedTi + 24, kBaseTi);
  // Offset -80 lands before words[0] of _ZTV; must remain nullopt.
  put_u64(kDerivedTi + 32, static_cast<std::uint64_t>((std::int64_t{-80} << 8) | 0x3));

  put_u64(kDerivedVtable + 0, 0x10);
  put_u64(kDerivedVtable + 8, 0);
  put_u64(kDerivedVtable + 16, kDerivedTi);

  donkey::BinaryImage image;
  image.path = "<synthetic out-of-range vbase>";
  image.format = donkey::BinaryFormat::Elf;
  image.architecture = donkey::Architecture::X86_64;
  image.bits = 64;
  image.file_size = data.size();
  donkey::Section sec;
  sec.id = donkey::SectionId{1};
  sec.name = ".data.rel.ro";
  sec.file_offset = 0;
  sec.file_size = data.size();
  sec.address = kDataBase;
  sec.virtual_size = data.size();
  sec.readable = true;
  sec.has_file_data = true;
  image.sections.push_back(sec);
  auto add_sym = [&](const char* name, std::uint64_t addr, std::uint64_t size) {
    donkey::Symbol sym;
    sym.name = name;
    sym.address = addr;
    sym.size = size;
    sym.kind = donkey::SymbolKind::Object;
    image.symbols.push_back(std::move(sym));
  };
  add_sym("_ZTI4Base", kBaseTi, 16);
  add_sym("_ZTI1D", kDerivedTi, 40);
  add_sym("_ZTV1D", kDerivedVtable, 24);

  auto res = donkey::read_itanium_rtti(image, data);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  const auto* derived = donkey::find_rtti_class(res.value(), kDerivedTi);
  ASSERT_NE(derived, nullptr);
  ASSERT_EQ(derived->base_details.size(), 1U);
  EXPECT_FALSE(derived->base_details[0].resolved_vbase_offset.has_value());
}
