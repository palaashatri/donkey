#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/binary/rtti.h"

// MSVC RTTI (G10-T3): the x64 PE fixture tests/fixtures/rtti/msvc/hierarchy.exe (see its
// PROVENANCE.md). The expected classes, bases and vtable slot counts come from the source file, not
// from the reader.

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/" + name;
}

const donkey::RttiClass* named_class(const donkey::RttiInfo& info, const std::string& name) {
  for (const donkey::RttiClass& cls : info.classes) {
    if (cls.name == name) {
      return &cls;
    }
  }
  return nullptr;
}

}  // namespace

TEST(RttiMsvc, ReadsTheClassesOfAnX64PeImage) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  EXPECT_FALSE(info.value().partial);
  ASSERT_EQ(info.value().classes.size(), 5U);
  for (const char* name : {"Shape", "Square", "Tagged", "Named", "Cube"}) {
    EXPECT_NE(named_class(info.value(), name), nullptr) << name;
  }
}

TEST(RttiMsvc, BasesAreTheDirectBasesInDeclarationOrder) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value());
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value());
  const donkey::RttiClass* shape = named_class(info.value(), "Shape");
  const donkey::RttiClass* square = named_class(info.value(), "Square");
  const donkey::RttiClass* tagged = named_class(info.value(), "Tagged");
  const donkey::RttiClass* named = named_class(info.value(), "Named");
  ASSERT_NE(shape, nullptr);
  ASSERT_NE(square, nullptr);
  ASSERT_NE(tagged, nullptr);
  ASSERT_NE(named, nullptr);
  EXPECT_TRUE(shape->bases.empty());
  EXPECT_TRUE(named->bases.empty());
  ASSERT_EQ(square->bases.size(), 1U);
  EXPECT_EQ(square->bases[0], shape->typeinfo_address);
  ASSERT_EQ(tagged->bases.size(), 2U);
  EXPECT_EQ(tagged->bases[0], shape->typeinfo_address);
  EXPECT_EQ(tagged->bases[1], named->typeinfo_address);
  // Cube derives from Square, which derives from Shape. Its hierarchy array lists Shape too, as an
  // indirect base: only Square is a direct base.
  const donkey::RttiClass* cube = named_class(info.value(), "Cube");
  ASSERT_NE(cube, nullptr);
  ASSERT_EQ(cube->bases.size(), 1U);
  EXPECT_EQ(cube->bases[0], square->typeinfo_address);
  EXPECT_EQ(cube->kind, donkey::RttiKind::Single);
  EXPECT_EQ(shape->kind, donkey::RttiKind::Class);
  EXPECT_EQ(square->kind, donkey::RttiKind::Single);
  EXPECT_EQ(tagged->kind, donkey::RttiKind::Multiple);
}

TEST(RttiMsvc, EachVtableGroupHasTheSourcesVirtualFunctions) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value());
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value());
  const donkey::RttiClass* square = named_class(info.value(), "Square");
  ASSERT_NE(square, nullptr);
  ASSERT_EQ(square->groups.size(), 1U);
  EXPECT_EQ(square->groups[0].slots.size(), 3U);  // destructor, area, label
  const donkey::RttiClass* tagged = named_class(info.value(), "Tagged");
  ASSERT_NE(tagged, nullptr);
  ASSERT_EQ(tagged->groups.size(), 2U);  // the primary, then the Named subobject
  EXPECT_EQ(tagged->groups[0].offset_to_top, 0);
  EXPECT_EQ(tagged->groups[0].slots.size(), 3U);
  EXPECT_EQ(tagged->groups[1].offset_to_top, -16);
  EXPECT_EQ(tagged->groups[1].slots.size(), 2U);  // name, rank
  const donkey::RttiClass* named = named_class(info.value(), "Named");
  ASSERT_NE(named, nullptr);
  ASSERT_EQ(named->groups.size(), 1U);
  EXPECT_EQ(named->groups[0].slots.size(), 2U);
  const donkey::RttiClass* cube = named_class(info.value(), "Cube");
  ASSERT_NE(cube, nullptr);
  ASSERT_EQ(cube->groups.size(), 1U);
  EXPECT_EQ(cube->groups[0].slots.size(), 3U);  // destructor, area (override), label (inherited)
  // The slots point at code: the destructor of Square is the first slot of its primary vtable.
  for (const donkey::RttiSlot& slot : square->groups[0].slots) {
    EXPECT_NE(loaded.value().image.section_for_va(slot.address), nullptr);
  }
}

TEST(RttiMsvc, TheVtableOfSquareIsWhereItsLocatorIsReferenced) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value());
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value());
  const donkey::RttiClass* square = named_class(info.value(), "Square");
  ASSERT_NE(square, nullptr);
  // The locator sits at RVA 0x2020 and slot -1 of the vtable at RVA 0x2008 refers to it (the object
  // file dump in PROVENANCE.md); the vtable is therefore at image base + 0x2008.
  EXPECT_EQ(square->vtable_address, loaded.value().image.image_base + 0x2008);
}

TEST(RttiMsvc, ReadsTheClassesOfAnX86PeImage) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy_x86.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  EXPECT_FALSE(info.value().partial);
  EXPECT_EQ(info.value().pointer_size, 4U);
  ASSERT_EQ(info.value().classes.size(), 5U);
  for (const char* name : {"Shape", "Square", "Tagged", "Named", "Cube"}) {
    EXPECT_NE(named_class(info.value(), name), nullptr) << name;
  }
  const donkey::RttiClass* shape = named_class(info.value(), "Shape");
  const donkey::RttiClass* square = named_class(info.value(), "Square");
  const donkey::RttiClass* tagged = named_class(info.value(), "Tagged");
  ASSERT_NE(shape, nullptr);
  ASSERT_NE(square, nullptr);
  ASSERT_NE(tagged, nullptr);
  ASSERT_EQ(square->bases.size(), 1U);
  EXPECT_EQ(square->bases[0], shape->typeinfo_address);
  EXPECT_EQ(tagged->groups.size(), 2U);  // the primary, then the Named subobject
  // The slot lookup strides by the image's pointer size.
  ASSERT_FALSE(square->groups.empty());
  ASSERT_FALSE(square->groups[0].slots.empty());
  const auto match =
      donkey::find_rtti_slot(info.value(), square->groups[0].address + info.value().pointer_size);
  ASSERT_TRUE(match.has_value());
  EXPECT_EQ(match->cls, square);
  EXPECT_EQ(match->slot, 1U);
}

TEST(RttiMsvc, VirtualBasesComeFromTheVirtualBaseTable) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy_virtual.exe"));
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().code;
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value()) << info.diagnostic().code;
  EXPECT_FALSE(info.value().partial);
  ASSERT_EQ(info.value().classes.size(), 4U);  // Base, Left, Right, Diamond
  const donkey::RttiClass* base = named_class(info.value(), "Base");
  const donkey::RttiClass* left = named_class(info.value(), "Left");
  const donkey::RttiClass* right = named_class(info.value(), "Right");
  const donkey::RttiClass* diamond = named_class(info.value(), "Diamond");
  ASSERT_NE(base, nullptr);
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  ASSERT_NE(diamond, nullptr);
  EXPECT_TRUE(base->bases.empty());
  EXPECT_TRUE(base->virtual_bases.empty());
  EXPECT_EQ(base->kind, donkey::RttiKind::Class);
  // A virtual base has no fixed offset, so it is not a plain base; it is still the only base.
  EXPECT_TRUE(left->bases.empty());
  ASSERT_EQ(left->virtual_bases.size(), 1U);
  EXPECT_EQ(left->virtual_bases[0], base->typeinfo_address);
  EXPECT_EQ(left->kind, donkey::RttiKind::Multiple);
  // Diamond's non-virtual direct bases keep their declaration order; Base is shared, once.
  ASSERT_EQ(diamond->bases.size(), 2U);
  EXPECT_EQ(diamond->bases[0], left->typeinfo_address);
  EXPECT_EQ(diamond->bases[1], right->typeinfo_address);
  ASSERT_EQ(diamond->virtual_bases.size(), 1U);
  EXPECT_EQ(diamond->virtual_bases[0], base->typeinfo_address);
  EXPECT_EQ(diamond->kind, donkey::RttiKind::Multiple);
}

TEST(RttiMsvc, NoVirtualBaseWithoutVirtualInheritance) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value());
  auto info = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(info.has_value());
  for (const donkey::RttiClass& cls : info.value().classes) {
    EXPECT_TRUE(cls.virtual_bases.empty()) << cls.name;
  }
}

TEST(RttiMsvc, AnElfImageIsRefusedByThisReader) {
  auto loaded = donkey::load_binary(fixture("rtti/hierarchy-aarch64-nopie"));
  if (!loaded.has_value()) {
    GTEST_SKIP() << "the AArch64 fixture is not present";
  }
  auto refused = donkey::read_msvc_rtti(loaded.value().image, loaded.value().data);
  ASSERT_FALSE(refused.has_value());
  EXPECT_EQ(refused.diagnostic().code, "rtti.unsupported_image");
  auto dispatched = donkey::read_rtti(loaded.value().image, loaded.value().data);
  ASSERT_TRUE(dispatched.has_value());
  EXPECT_FALSE(dispatched.value().classes.empty());
}

TEST(RttiMsvc, PopulatesSlotNamesDemanglesMsvcAndMarksPureVirtual) {
  auto loaded = donkey::load_binary(fixture("rtti/msvc/hierarchy.exe"));
  ASSERT_TRUE(loaded.has_value());
  donkey::BinaryImage image = loaded.value().image;
  auto base_info = donkey::read_msvc_rtti(image, loaded.value().data);
  ASSERT_TRUE(base_info.has_value());
  const donkey::RttiClass* square = named_class(base_info.value(), "Square");
  ASSERT_NE(square, nullptr);
  ASSERT_EQ(square->groups.size(), 1U);
  ASSERT_GE(square->groups[0].slots.size(), 3U);

  const std::uint64_t slot0 = square->groups[0].slots[0].address;
  const std::uint64_t slot1 = square->groups[0].slots[1].address;
  const std::uint64_t slot2 = square->groups[0].slots[2].address;

  donkey::Symbol plain_data;
  plain_data.name = "wrong_data_sym";
  plain_data.address = slot0;
  plain_data.kind = donkey::SymbolKind::Object;
  plain_data.imported = true;
  image.symbols.push_back(plain_data);

  donkey::Symbol fn_sym;
  fn_sym.name = "Square_dtor";
  fn_sym.address = slot0;
  fn_sym.kind = donkey::SymbolKind::Function;
  image.symbols.push_back(fn_sym);

  donkey::Symbol mangled;
  mangled.name = "?area@Square@@UEBAHXZ";
  mangled.address = slot1;
  mangled.kind = donkey::SymbolKind::Function;
  image.symbols.push_back(mangled);

  donkey::Symbol pure_sym;
  pure_sym.name = "_purecall";
  pure_sym.address = slot2;
  pure_sym.kind = donkey::SymbolKind::Function;
  image.symbols.push_back(pure_sym);

  auto info = donkey::read_msvc_rtti(image, loaded.value().data);
  ASSERT_TRUE(info.has_value());
  const donkey::RttiClass* sq2 = named_class(info.value(), "Square");
  ASSERT_NE(sq2, nullptr);
  ASSERT_GE(sq2->groups[0].slots.size(), 3U);
  EXPECT_EQ(sq2->groups[0].slots[0].name, "Square_dtor");
  EXPECT_FALSE(sq2->groups[0].slots[0].pure_virtual);
  EXPECT_FALSE(sq2->groups[0].slots[1].name.empty());
  EXPECT_NE(sq2->groups[0].slots[1].name.find("Square::area"), std::string::npos)
      << sq2->groups[0].slots[1].name;
  EXPECT_FALSE(sq2->groups[0].slots[1].pure_virtual);
  EXPECT_EQ(sq2->groups[0].slots[2].name, "_purecall");
  EXPECT_TRUE(sq2->groups[0].slots[2].pure_virtual);
}

namespace {

void put_u32(std::vector<std::byte>& buf, std::size_t at, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    buf[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

void put_u64(std::vector<std::byte>& buf, std::size_t at, std::uint64_t value) {
  for (std::size_t i = 0; i < 8; ++i) {
    buf[at + i] = static_cast<std::byte>((value >> (8U * i)) & 0xFFU);
  }
}

struct SyntheticMsvcPe64 {
  donkey::BinaryImage image;
  std::vector<std::byte> bytes;
};

SyntheticMsvcPe64 make_synthetic_pe64(donkey::Architecture arch, const std::string& decorated) {
  constexpr std::uint64_t kBase = 0x140000000ULL;
  constexpr std::uint32_t kTextRva = 0x1000;
  constexpr std::uint32_t kRdataRva = 0x2000;
  // Layout inside .rdata (file offset 0x200, virtual address kBase + 0x2000):
  //   +0x00: vftable[-1] = COL VA
  //   +0x08: vftable[0]  = code VA
  //   +0x10: vftable[1]  = 0
  //   +0x20: COL (24 bytes)
  //   +0x40: CHD (16 bytes)
  //   +0x60: BCA (4 bytes: RVA of BCD)
  //   +0x80: BCD (24 bytes)
  //   +0xA0: TypeDescriptor (16 bytes header + decorated string + NUL)
  SyntheticMsvcPe64 out;
  out.bytes.assign(0x400, std::byte{0});
  const std::size_t rdata_off = 0x200;
  const std::uint32_t col_rva = kRdataRva + 0x20;
  const std::uint32_t chd_rva = kRdataRva + 0x40;
  const std::uint32_t bca_rva = kRdataRva + 0x60;
  const std::uint32_t bcd_rva = kRdataRva + 0x80;
  const std::uint32_t td_rva = kRdataRva + 0xA0;

  // vtable
  put_u64(out.bytes, rdata_off + 0x00, kBase + col_rva);
  put_u64(out.bytes, rdata_off + 0x08, kBase + kTextRva);
  put_u64(out.bytes, rdata_off + 0x10, 0);
  // COL (x64 signature=1, offset=0, cdOffset=0, pTypeDescriptor, pClassDescriptor, pSelf)
  put_u32(out.bytes, rdata_off + 0x20, 1);
  put_u32(out.bytes, rdata_off + 0x24, 0);
  put_u32(out.bytes, rdata_off + 0x28, 0);
  put_u32(out.bytes, rdata_off + 0x2C, td_rva);
  put_u32(out.bytes, rdata_off + 0x30, chd_rva);
  put_u32(out.bytes, rdata_off + 0x34, col_rva);
  // CHD (signature=0, attributes=0, numBaseClasses=1, pBaseClassArray)
  put_u32(out.bytes, rdata_off + 0x40, 0);
  put_u32(out.bytes, rdata_off + 0x44, 0);
  put_u32(out.bytes, rdata_off + 0x48, 1);
  put_u32(out.bytes, rdata_off + 0x4C, bca_rva);
  // BCA
  put_u32(out.bytes, rdata_off + 0x60, bcd_rva);
  // BCD (pTypeDescriptor, numContainedBases=0, mdisp=0, pdisp=-1, vdisp=0, attributes=0)
  put_u32(out.bytes, rdata_off + 0x80, td_rva);
  put_u32(out.bytes, rdata_off + 0x84, 0);
  put_u32(out.bytes, rdata_off + 0x88, 0);
  put_u32(out.bytes, rdata_off + 0x8C, 0xFFFFFFFFU);
  put_u32(out.bytes, rdata_off + 0x90, 0);
  put_u32(out.bytes, rdata_off + 0x94, 0);
  // TypeDescriptor name
  const std::size_t name_off = rdata_off + 0xA0 + 16;
  std::memcpy(out.bytes.data() + name_off, decorated.data(), decorated.size());
  out.bytes[name_off + decorated.size()] = std::byte{0};

  out.image.format = donkey::BinaryFormat::Pe;
  out.image.architecture = arch;
  out.image.bits = 64;
  out.image.endian = donkey::Endian::Little;
  out.image.image_base = kBase;
  out.image.file_size = out.bytes.size();

  donkey::Section text;
  text.name = ".text";
  text.address = kBase + kTextRva;
  text.virtual_size = 0x100;
  text.file_offset = 0x100;
  text.file_size = 0x100;
  text.readable = true;
  text.executable = true;
  text.has_file_data = true;
  out.image.sections.push_back(text);

  donkey::Section rdata;
  rdata.name = ".rdata";
  rdata.address = kBase + kRdataRva;
  rdata.virtual_size = 0x200;
  rdata.file_offset = rdata_off;
  rdata.file_size = 0x200;
  rdata.readable = true;
  rdata.has_file_data = true;
  out.image.sections.push_back(rdata);
  return out;
}

}  // namespace

TEST(RttiMsvc, HandlesAnonymousNamespaceRefusesMalformedScopeAndReadsArm64Pe) {
  {
    const auto pe =
        make_synthetic_pe64(donkey::Architecture::X86_64, ".?AVSecret@?A0xdeadbeef@app@@");
    auto info = donkey::read_msvc_rtti(pe.image, pe.bytes);
    ASSERT_TRUE(info.has_value()) << info.diagnostic().message;
    EXPECT_FALSE(info.value().partial);
    ASSERT_EQ(info.value().classes.size(), 1U);
    EXPECT_EQ(info.value().classes[0].name, "app::`anonymous namespace'::Secret");
  }
  {
    const auto bad = make_synthetic_pe64(donkey::Architecture::X86_64, ".?AVBad@?A0xZZZZ@@");
    auto info = donkey::read_msvc_rtti(bad.image, bad.bytes);
    ASSERT_TRUE(info.has_value());
    EXPECT_TRUE(info.value().partial);
    EXPECT_TRUE(info.value().classes.empty());
    ASSERT_FALSE(info.value().diagnostics.empty());
    EXPECT_EQ(info.value().diagnostics[0].code, "rtti.msvc_name");
  }
  {
    const auto arm64 = make_synthetic_pe64(donkey::Architecture::AArch64, ".?AVWidget@ui@@");
    auto info = donkey::read_msvc_rtti(arm64.image, arm64.bytes);
    ASSERT_TRUE(info.has_value()) << info.diagnostic().message;
    EXPECT_FALSE(info.value().partial);
    ASSERT_EQ(info.value().classes.size(), 1U);
    EXPECT_EQ(info.value().classes[0].name, "ui::Widget");
    EXPECT_EQ(info.value().classes[0].vtable_address, 0x140002008ULL);
    ASSERT_EQ(info.value().classes[0].groups.size(), 1U);
    ASSERT_EQ(info.value().classes[0].groups[0].slots.size(), 1U);
  }
}
