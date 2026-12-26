#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "donkey/binary/pdb.h"
#include "donkey/project/types.h"

namespace {

std::string fixture(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/pdb/" + name;
}

std::vector<std::byte> read_file(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  const std::vector<char> raw((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());
  std::vector<std::byte> bytes;
  bytes.reserve(raw.size());
  for (const char c : raw) {
    bytes.push_back(static_cast<std::byte>(c));
  }
  return bytes;
}

const donkey::PdbFunction* function_named(const donkey::PdbInfo& info, const std::string& name) {
  for (const donkey::PdbFunction& function : info.functions) {
    if (function.name == name) {
      return &function;
    }
  }
  return nullptr;
}

const donkey::PdbType* complete_type_named(const donkey::PdbInfo& info, const std::string& name) {
  for (const donkey::PdbType& type : info.types) {
    if (!type.forward && type.name == name) {
      return &type;
    }
  }
  return nullptr;
}

const donkey::PdbMethod* method_named(const donkey::PdbType& type, const std::string& name) {
  for (const donkey::PdbMethod& method : type.methods) {
    if (method.name == name) {
      return &method;
    }
  }
  return nullptr;
}

const donkey::PdbVtShape* vtshape_at(const donkey::PdbInfo& info, std::uint32_t index) {
  for (const donkey::PdbVtShape& shape : info.vtshapes) {
    if (shape.index == index) {
      return &shape;
    }
  }
  return nullptr;
}

const donkey::TypeField* field_named(const donkey::TypeDefinition& type, const std::string& name) {
  for (const donkey::TypeField& field : type.fields) {
    if (field.name == name) {
      return &field;
    }
  }
  return nullptr;
}

}  // namespace

// The oracle is `llvm-pdbutil dump` on the same PDB (tests/fixtures/pdb/PROVENANCE.md): the
// modules, the procedures with their section, offset, code size and type, the global, the
// struct's two type records, and the section table.
TEST(PdbReader, ReadsTheInfoModulesSectionsAndProcedures) {
  const auto file = read_file(fixture("sample.pdb"));
  ASSERT_TRUE(donkey::is_pdb(file));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code << ": "
                                  << result.diagnostic().message;
  const donkey::PdbInfo& info = result.value();
  EXPECT_FALSE(info.partial);

  EXPECT_EQ(info.age, 1U);
  EXPECT_EQ(info.guid_text(), "{AAC9DDFC-7CBA-9D49-4C4C-44205044422E}");

  ASSERT_EQ(info.modules.size(), 2U);
  EXPECT_EQ(info.modules[0].object, "/home/user/donkey/tests/fixtures/pdb/sample.obj");
  EXPECT_EQ(info.modules[1].name, "* Linker *");

  ASSERT_EQ(info.sections.size(), 3U);
  EXPECT_EQ(info.sections[0].name, ".text");
  EXPECT_EQ(info.sections[0].rva, 0x1000U);
  EXPECT_EQ(info.sections[0].virtual_size, 0x8aU);
  EXPECT_EQ(info.sections[1].rva, 0x2000U);
  EXPECT_EQ(info.sections[2].name, ".data");
  EXPECT_EQ(info.sections[2].rva, 0x3000U);

  const donkey::PdbFunction* entry = function_named(info, "sample_entry");
  ASSERT_NE(entry, nullptr);
  EXPECT_EQ(entry->section, 1U);
  EXPECT_EQ(entry->offset, 0U);
  EXPECT_EQ(entry->rva, 0x1000U);
  EXPECT_EQ(entry->size, 75U);
  EXPECT_EQ(entry->type, 0x1001U);
  EXPECT_TRUE(entry->global);
  EXPECT_EQ(entry->module, "/home/user/donkey/tests/fixtures/pdb/sample.obj");

  const donkey::PdbFunction* scale = function_named(info, "scale");
  ASSERT_NE(scale, nullptr);
  // The call from sample_entry targets 0x140001050 in the executable: scale starts at RVA 0x1050.
  EXPECT_EQ(scale->rva, 0x1050U);
  EXPECT_EQ(scale->size, 58U);
  EXPECT_EQ(scale->type, 0x1007U);
  EXPECT_FALSE(scale->global);
}

TEST(PdbReader, ReadsTheGlobalDataAndTheStructTypes) {
  const auto file = read_file(fixture("sample.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbInfo& info = result.value();

  ASSERT_EQ(info.variables.size(), 1U);
  EXPECT_EQ(info.variables[0].name, "shared_total");
  EXPECT_EQ(info.variables[0].section, 3U);
  EXPECT_EQ(info.variables[0].rva, 0x3000U);
  EXPECT_EQ(info.variables[0].type, 0x0074U);  // int

  // `point` has a forward reference (size 0) and its complete definition (size 12).
  const donkey::PdbType* forward = nullptr;
  const donkey::PdbType* complete = nullptr;
  for (const donkey::PdbType& type : info.types) {
    if (type.name != "point") {
      continue;
    }
    if (type.index == 0x1002) {
      forward = &type;
    } else if (type.index == 0x1004) {
      complete = &type;
    }
  }
  ASSERT_NE(forward, nullptr);
  ASSERT_NE(complete, nullptr);
  EXPECT_EQ(complete->kind, "struct");
  EXPECT_TRUE(forward->forward);
  EXPECT_EQ(forward->size, 0U);
  EXPECT_FALSE(complete->forward);
  EXPECT_EQ(complete->size, 12U);
}

TEST(PdbReader, ANonPdbIsRejectedWithItsCode) {
  const auto file = read_file(fixture("../objects/tls.c"));
  EXPECT_FALSE(donkey::is_pdb(file));
  auto result = donkey::read_pdb(file);
  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.diagnostic().code, "pdb.magic");
}

// A PDB cut short keeps what its streams hold and says what was lost. It is never read past its
// end, and it never yields a stream of garbage.
TEST(PdbReader, ATruncatedPdbIsBoundedAndCoded) {
  const auto file = read_file(fixture("sample.pdb"));
  const std::span<const std::byte> cut(file.data(), 8192);
  auto result = donkey::read_pdb(cut);
  if (result.has_value()) {
    EXPECT_TRUE(result.value().partial);
  } else {
    EXPECT_EQ(result.diagnostic().code.rfind("pdb.", 0), 0U) << result.diagnostic().code;
  }
}

// The fields of `point` (its LF_FIELDLIST 0x1003) with their types and byte offsets, as the
// llvm-pdbutil dump gives them: x and y are int at 0 and 4, tag is long at 8, and the complete
// struct is 12 bytes.
TEST(PdbReader, ReadsTheFieldsOfTheCompleteStruct) {
  const auto file = read_file(fixture("sample.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbType* point = nullptr;
  for (const donkey::PdbType& type : result.value().types) {
    if (!type.forward && type.name == "point") {
      point = &type;
    }
  }
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(point->index, 0x1004U);
  EXPECT_EQ(point->size, 12U);
  EXPECT_EQ(point->field_list, 0x1003U);
  ASSERT_TRUE(point->members_complete);
  ASSERT_EQ(point->members.size(), 3U);
  EXPECT_EQ(point->members[0].name, "x");
  EXPECT_EQ(point->members[0].type, 0x0074U);  // int
  EXPECT_EQ(point->members[0].offset, 0U);
  EXPECT_EQ(point->members[1].name, "y");
  EXPECT_EQ(point->members[1].type, 0x0074U);
  EXPECT_EQ(point->members[1].offset, 4U);
  EXPECT_EQ(point->members[2].name, "tag");
  EXPECT_EQ(point->members[2].type, 0x0012U);  // long
  EXPECT_EQ(point->members[2].offset, 8U);
}

// The pointer 0x1005 (to the forward reference 0x1002, 8 bytes) and the two procedures, with the
// parameter lists their argument records (0x1000 and 0x1006) name.
TEST(PdbReader, ReadsPointersAndProcedureParameters) {
  const auto file = read_file(fixture("sample.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbInfo& info = result.value();
  const donkey::PdbDerived* pointer = nullptr;
  const donkey::PdbDerived* scale = nullptr;
  const donkey::PdbDerived* entry = nullptr;
  for (const donkey::PdbDerived& derived : info.derived) {
    if (derived.index == 0x1005U) pointer = &derived;
    if (derived.index == 0x1007U) scale = &derived;
    if (derived.index == 0x1001U) entry = &derived;
  }
  ASSERT_NE(pointer, nullptr);
  EXPECT_EQ(pointer->kind, "pointer");
  EXPECT_EQ(pointer->referent, 0x1002U);
  EXPECT_EQ(pointer->size, 8U);
  ASSERT_NE(entry, nullptr);
  EXPECT_EQ(entry->kind, "procedure");
  EXPECT_EQ(entry->referent, 0x0074U);
  EXPECT_EQ(entry->arguments, std::vector<std::uint32_t>{0x0074U});
  ASSERT_NE(scale, nullptr);
  EXPECT_EQ(scale->arguments, (std::vector<std::uint32_t>{0x1005U, 0x0074U}));
  EXPECT_FALSE(info.partial);
}

// The fixture maps completely: `point` is a 12-byte struct of int, int and long fields, the
// pointer targets the complete struct and not the forward reference, the procedure takes the
// pointer and an int, and the table validates.
TEST(PdbTypes, MapsTheFixtureTypesAndTheyValidate) {
  const auto file = read_file(fixture("sample.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  std::vector<donkey::Diagnostic> unmapped;
  const donkey::TypeTable table = donkey::types_from_pdb(result.value(), &unmapped);
  for (const donkey::Diagnostic& diagnostic : unmapped) {
    ADD_FAILURE() << diagnostic.code << ": " << diagnostic.message;
  }
  auto valid = table.validate();
  EXPECT_TRUE(valid.has_value()) << valid.diagnostic().code << ": " << valid.diagnostic().message;

  const donkey::TypeDefinition* point = table.find(donkey::TypeId(0x1004));
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(point->kind, donkey::TypeKind::Struct);
  EXPECT_EQ(point->name, "point");
  EXPECT_EQ(point->provenance, donkey::TypeProvenance::Pdb);
  EXPECT_EQ(point->size, 12U);
  ASSERT_EQ(point->fields.size(), 3U);
  EXPECT_EQ(point->fields[1].name, "y");
  EXPECT_EQ(point->fields[1].offset, 4U);
  const donkey::TypeDefinition* field_int = table.find(point->fields[1].type);
  ASSERT_NE(field_int, nullptr);
  EXPECT_EQ(field_int->kind, donkey::TypeKind::Integer);
  EXPECT_EQ(field_int->size, 4U);
  EXPECT_TRUE(field_int->is_signed);
  const donkey::TypeDefinition* field_long = table.find(point->fields[2].type);
  ASSERT_NE(field_long, nullptr);
  EXPECT_EQ(field_long->name, "long");
  EXPECT_EQ(field_long->size, 4U);

  const donkey::TypeDefinition* pointer = table.find(donkey::TypeId(0x1005));
  ASSERT_NE(pointer, nullptr);
  EXPECT_EQ(pointer->kind, donkey::TypeKind::Pointer);
  EXPECT_EQ(pointer->target, donkey::TypeId(0x1004));
  EXPECT_EQ(pointer->size, 8U);

  const donkey::TypeDefinition* scale = table.find(donkey::TypeId(0x1007));
  ASSERT_NE(scale, nullptr);
  EXPECT_EQ(scale->kind, donkey::TypeKind::Function);
  ASSERT_EQ(scale->fields.size(), 2U);
  EXPECT_EQ(scale->fields[0].type, donkey::TypeId(0x1005));
  auto size = table.size_of(donkey::TypeId(0x1004));
  ASSERT_TRUE(size.has_value());
  EXPECT_EQ(size.value(), 12U);
}

// A class whose layout is not all read (here a base class or method made it incomplete) is not
// mapped as if it were complete. It is reported, and a pointer to it is not mapped either, so the
// table cannot hide the gap.
TEST(PdbTypes, AnIncompleteClassIsReportedAndNotMapped) {
  donkey::PdbInfo info;
  donkey::PdbType cls;
  cls.index = 0x1000;
  cls.kind = "class";
  cls.name = "widget";
  cls.size = 16;
  cls.members_complete = false;
  info.types.push_back(cls);
  donkey::PdbDerived pointer;
  pointer.index = 0x1001;
  pointer.kind = "pointer";
  pointer.referent = 0x1000;
  pointer.size = 8;
  info.derived.push_back(pointer);
  std::vector<donkey::Diagnostic> unmapped;
  const donkey::TypeTable table = donkey::types_from_pdb(info, &unmapped);
  EXPECT_EQ(table.find(donkey::TypeId(0x1000)), nullptr);
  EXPECT_EQ(table.find(donkey::TypeId(0x1001)), nullptr);
  ASSERT_EQ(unmapped.size(), 2U);
  EXPECT_EQ(unmapped[0].code, "pdb.type_unmapped");
}

// The enum of tests/fixtures/pdb/enum (G06): its enumerators are read with their values in
// field-list order (red 0, green 5, blue 6), and its underlying type is int.
TEST(PdbReader, ReadsEnumeratorsWithTheirValues) {
  const auto file = read_file(fixture("enum/enum.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbType* color = nullptr;
  for (const donkey::PdbType& type : result.value().types) {
    if (!type.forward && type.name == "color") {
      color = &type;
    }
  }
  ASSERT_NE(color, nullptr);
  EXPECT_EQ(color->kind, "enum");
  EXPECT_EQ(color->index, 0x1005U);
  EXPECT_EQ(color->field_list, 0x1004U);
  EXPECT_EQ(color->underlying, 0x0074U);  // int
  ASSERT_TRUE(color->enumerators_complete);
  ASSERT_EQ(color->enumerators.size(), 3U);
  EXPECT_EQ(color->enumerators[0].name, "red");
  EXPECT_EQ(color->enumerators[0].value, 0);
  EXPECT_EQ(color->enumerators[1].name, "green");
  EXPECT_EQ(color->enumerators[1].value, 5);
  EXPECT_EQ(color->enumerators[2].name, "blue");
  EXPECT_EQ(color->enumerators[2].value, 6);
}

// The enum maps to an Enum type with its three enumerators, and the struct field of enum type
// refers to it. The struct is 8 bytes: the enum at 0 and the int at 4.
TEST(PdbTypes, MapsAnEnumWithItsEnumerators) {
  const auto file = read_file(fixture("enum/enum.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  std::vector<donkey::Diagnostic> unmapped;
  const donkey::TypeTable table = donkey::types_from_pdb(result.value(), &unmapped);
  for (const donkey::Diagnostic& diagnostic : unmapped) {
    ADD_FAILURE() << diagnostic.code << ": " << diagnostic.message;
  }
  auto valid = table.validate();
  EXPECT_TRUE(valid.has_value()) << valid.diagnostic().code << ": " << valid.diagnostic().message;

  const donkey::TypeDefinition* color = table.find(donkey::TypeId(0x1005));
  ASSERT_NE(color, nullptr);
  EXPECT_EQ(color->kind, donkey::TypeKind::Enum);
  EXPECT_EQ(color->size, 4U);
  ASSERT_EQ(color->enumerators.size(), 3U);
  EXPECT_EQ(color->enumerators[1].name, "green");
  EXPECT_EQ(color->enumerators[1].value, 5);
  EXPECT_EQ(color->enumerators[2].value, 6);

  const donkey::TypeDefinition* paint = table.find(donkey::TypeId(0x1007));
  ASSERT_NE(paint, nullptr);
  EXPECT_EQ(paint->kind, donkey::TypeKind::Struct);
  EXPECT_EQ(paint->size, 8U);
  ASSERT_EQ(paint->fields.size(), 2U);
  EXPECT_EQ(paint->fields[0].type, donkey::TypeId(0x1005));
  EXPECT_EQ(paint->fields[1].offset, 4U);
}

// The C++ fixture (tests/fixtures/pdb/cxx): a class with a vftable, a struct deriving from it, a
// second polymorphic struct, a struct deriving from both, a polymorphic class after a
// non-polymorphic base, an abstract class and a class with virtual bases. The oracle is the
// source and the MSVC x64 layout it compiles to (see the fixture's PROVENANCE.md): the sizes and
// offsets below are its sizeof and offsetof values.
TEST(PdbReader, ReadsCppClassesWithBasesVftablesAndMethods) {
  const auto file = read_file(fixture("cxx/cxx.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbInfo& info = result.value();
  EXPECT_FALSE(info.partial);

  const donkey::PdbType* shape = complete_type_named(info, "Shape");
  ASSERT_NE(shape, nullptr);
  EXPECT_EQ(shape->kind, "class");
  EXPECT_EQ(shape->size, 16U);
  EXPECT_TRUE(shape->members_complete);
  EXPECT_TRUE(shape->bases.empty());
  ASSERT_EQ(shape->vftables.size(), 1U);
  EXPECT_NE(shape->vtshape, 0U);
  ASSERT_EQ(shape->members.size(), 1U);
  EXPECT_EQ(shape->members[0].name, "sides");
  EXPECT_EQ(shape->members[0].offset, 8U);
  const donkey::PdbMethod* area = method_named(*shape, "area");
  ASSERT_NE(area, nullptr);
  EXPECT_EQ(area->vtable_offset, 0);
  const donkey::PdbMethod* perimeter = method_named(*shape, "perimeter");
  ASSERT_NE(perimeter, nullptr);
  EXPECT_EQ(perimeter->vtable_offset, 8);
  EXPECT_NE(method_named(*shape, "doubled"), nullptr);

  const donkey::PdbType* square = complete_type_named(info, "Square");
  ASSERT_NE(square, nullptr);
  EXPECT_EQ(square->size, 24U);
  ASSERT_EQ(square->bases.size(), 1U);
  EXPECT_EQ(square->bases[0].offset, 0U);
  EXPECT_FALSE(square->bases[0].virtual_base);
  ASSERT_EQ(square->members.size(), 1U);
  EXPECT_EQ(square->members[0].name, "edge");
  EXPECT_EQ(square->members[0].offset, 16U);

  const donkey::PdbType* colored_square = complete_type_named(info, "ColoredSquare");
  ASSERT_NE(colored_square, nullptr);
  EXPECT_EQ(colored_square->size, 48U);
  ASSERT_EQ(colored_square->bases.size(), 2U);
  EXPECT_EQ(colored_square->bases[0].offset, 0U);
  EXPECT_EQ(colored_square->bases[1].offset, 24U);
  ASSERT_EQ(colored_square->members.size(), 1U);
  EXPECT_EQ(colored_square->members[0].name, "alpha");
  EXPECT_EQ(colored_square->members[0].offset, 40U);

  // The vfptr comes first, before a non-polymorphic base.
  const donkey::PdbType* poly = complete_type_named(info, "PolyAfterPlain");
  ASSERT_NE(poly, nullptr);
  EXPECT_EQ(poly->size, 16U);
  ASSERT_EQ(poly->bases.size(), 1U);
  EXPECT_EQ(poly->bases[0].offset, 8U);
  ASSERT_EQ(poly->vftables.size(), 1U);

  const donkey::PdbType* abstract = complete_type_named(info, "Abstract");
  ASSERT_NE(abstract, nullptr);
  EXPECT_EQ(abstract->size, 8U);
  const donkey::PdbMethod* pure = method_named(*abstract, "pure");
  ASSERT_NE(pure, nullptr);
  EXPECT_EQ((pure->attributes >> 2U) & 0x7U, 6U);  // pure introducing virtual
  EXPECT_EQ(pure->vtable_offset, 0);

  const donkey::PdbType* diamond = complete_type_named(info, "Diamond");
  ASSERT_NE(diamond, nullptr);
  EXPECT_EQ(diamond->size, 24U);
  ASSERT_EQ(diamond->bases.size(), 2U);
  EXPECT_TRUE(diamond->bases[0].virtual_base);
  EXPECT_TRUE(diamond->bases[1].virtual_base);

  const donkey::PdbVtShape* shape_shape = vtshape_at(info, shape->vtshape);
  ASSERT_NE(shape_shape, nullptr);
  EXPECT_EQ(shape_shape->entries, (std::vector<std::uint8_t>{5U, 5U}));  // two near32 slots
  const donkey::PdbType* colored = complete_type_named(info, "Colored");
  ASSERT_NE(colored, nullptr);
  const donkey::PdbVtShape* colored_shape = vtshape_at(info, colored->vtshape);
  ASSERT_NE(colored_shape, nullptr);
  EXPECT_EQ(colored_shape->entries, (std::vector<std::uint8_t>{5U}));
}

// The C++ classes map with their base subobjects and vfptrs as fields, so each class's stored
// size is the padded end of its layout and the table validates. The class with virtual bases is
// reported and left out: its bases have no fixed offset to record.
TEST(PdbTypes, MapsCppClassLayoutsWithTheirBases) {
  const auto file = read_file(fixture("cxx/cxx.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbInfo& info = result.value();
  std::vector<donkey::Diagnostic> unmapped;
  const donkey::TypeTable table = donkey::types_from_pdb(info, &unmapped);
  auto valid = table.validate();
  EXPECT_TRUE(valid.has_value()) << valid.diagnostic().code << ": " << valid.diagnostic().message;

  const donkey::PdbType* shape = complete_type_named(info, "Shape");
  ASSERT_NE(shape, nullptr);
  const donkey::TypeDefinition* shape_type = table.find(donkey::TypeId(shape->index));
  ASSERT_NE(shape_type, nullptr);
  EXPECT_EQ(shape_type->kind, donkey::TypeKind::Struct);
  EXPECT_EQ(shape_type->provenance, donkey::TypeProvenance::Pdb);
  EXPECT_EQ(shape_type->size, 16U);
  const donkey::TypeField* vftable = field_named(*shape_type, "__vftable");
  ASSERT_NE(vftable, nullptr);
  EXPECT_EQ(vftable->offset, 0U);
  const donkey::TypeDefinition* vftable_type = table.find(vftable->type);
  ASSERT_NE(vftable_type, nullptr);
  EXPECT_EQ(vftable_type->kind, donkey::TypeKind::Pointer);
  EXPECT_EQ(vftable_type->target, donkey::TypeId{});
  EXPECT_EQ(vftable_type->size, 8U);
  const donkey::TypeField* sides = field_named(*shape_type, "sides");
  ASSERT_NE(sides, nullptr);
  EXPECT_EQ(sides->offset, 8U);

  const donkey::PdbType* square = complete_type_named(info, "Square");
  ASSERT_NE(square, nullptr);
  const donkey::TypeDefinition* square_type = table.find(donkey::TypeId(square->index));
  ASSERT_NE(square_type, nullptr);
  EXPECT_EQ(square_type->size, 24U);
  ASSERT_EQ(square_type->fields.size(), 2U);
  EXPECT_EQ(square_type->fields[0].name, "Shape");
  EXPECT_EQ(square_type->fields[0].offset, 0U);
  EXPECT_EQ(square_type->fields[0].type, donkey::TypeId(shape->index));
  EXPECT_EQ(square_type->fields[1].name, "edge");
  EXPECT_EQ(square_type->fields[1].offset, 16U);

  const donkey::PdbType* colored_square = complete_type_named(info, "ColoredSquare");
  ASSERT_NE(colored_square, nullptr);
  const donkey::TypeDefinition* colored_square_type =
      table.find(donkey::TypeId(colored_square->index));
  ASSERT_NE(colored_square_type, nullptr);
  EXPECT_EQ(colored_square_type->size, 48U);
  ASSERT_EQ(colored_square_type->fields.size(), 3U);
  EXPECT_EQ(colored_square_type->fields[0].name, "Square");
  EXPECT_EQ(colored_square_type->fields[0].offset, 0U);
  EXPECT_EQ(colored_square_type->fields[1].name, "Colored");
  EXPECT_EQ(colored_square_type->fields[1].offset, 24U);
  EXPECT_EQ(colored_square_type->fields[2].name, "alpha");
  EXPECT_EQ(colored_square_type->fields[2].offset, 40U);

  const donkey::PdbType* poly = complete_type_named(info, "PolyAfterPlain");
  ASSERT_NE(poly, nullptr);
  const donkey::TypeDefinition* poly_type = table.find(donkey::TypeId(poly->index));
  ASSERT_NE(poly_type, nullptr);
  ASSERT_EQ(poly_type->fields.size(), 3U);
  EXPECT_EQ(poly_type->fields[0].name, "__vftable");
  EXPECT_EQ(poly_type->fields[0].offset, 0U);
  EXPECT_EQ(poly_type->fields[1].name, "Plain");
  EXPECT_EQ(poly_type->fields[1].offset, 8U);
  EXPECT_EQ(poly_type->fields[2].name, "extra");
  EXPECT_EQ(poly_type->fields[2].offset, 12U);

  // A method maps as a function whose first field is the implicit this pointer.
  donkey::TypeId area_id{};
  for (const donkey::TypeDefinition& definition : table.list()) {
    if (definition.name == "Shape::area") {
      area_id = definition.id;
    }
  }
  ASSERT_TRUE(area_id.valid());
  const donkey::TypeDefinition* area = table.find(area_id);
  ASSERT_NE(area, nullptr);
  EXPECT_EQ(area->kind, donkey::TypeKind::Function);
  EXPECT_EQ(area->provenance, donkey::TypeProvenance::Pdb);
  ASSERT_EQ(area->fields.size(), 1U);
  const donkey::TypeDefinition* returns = table.find(area->target);
  ASSERT_NE(returns, nullptr);
  EXPECT_EQ(returns->name, "int");

  const donkey::PdbType* diamond = complete_type_named(info, "Diamond");
  ASSERT_NE(diamond, nullptr);
  EXPECT_EQ(table.find(donkey::TypeId(diamond->index)), nullptr);
  bool virtual_base_reported = false;
  for (const donkey::Diagnostic& diagnostic : unmapped) {
    if (diagnostic.message.find("virtual base") != std::string::npos) {
      virtual_base_reported = true;
    }
  }
  EXPECT_TRUE(virtual_base_reported);
}

// A variadic member function's argument list ends with T_NOTYPE (type 0), as a procedure's does.
// It maps as a variadic function instead of being dropped: its fields are the implicit this
// pointer and the named parameter, and the trailing T_NOTYPE is not a parameter.
TEST(PdbTypes, MapsAVariadicMethod) {
  const auto file = read_file(fixture("cxx/cxx.pdb"));
  auto result = donkey::read_pdb(file);
  ASSERT_TRUE(result.has_value()) << result.diagnostic().code;
  const donkey::PdbInfo& info = result.value();
  const donkey::PdbType* variadic = complete_type_named(info, "Variadic");
  ASSERT_NE(variadic, nullptr);
  const donkey::PdbMethod* sum = method_named(*variadic, "sum");
  ASSERT_NE(sum, nullptr);

  std::vector<donkey::Diagnostic> unmapped;
  const donkey::TypeTable table = donkey::types_from_pdb(info, &unmapped);
  donkey::TypeId sum_id{};
  for (const donkey::TypeDefinition& definition : table.list()) {
    if (definition.name == "Variadic::sum") {
      sum_id = definition.id;
    }
  }
  ASSERT_TRUE(sum_id.valid());
  const donkey::TypeDefinition* function = table.find(sum_id);
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->kind, donkey::TypeKind::Function);
  EXPECT_TRUE(function->variadic);
  ASSERT_EQ(function->fields.size(), 2U);  // the implicit this pointer and const char*
  const donkey::TypeDefinition* parameter = table.find(function->fields[1].type);
  ASSERT_NE(parameter, nullptr);
  EXPECT_EQ(parameter->kind, donkey::TypeKind::Pointer);
  auto valid = table.validate();
  EXPECT_TRUE(valid.has_value()) << valid.diagnostic().code << ": " << valid.diagnostic().message;
}

namespace {

void pdb_push_u8(std::vector<std::byte>& out, std::uint8_t v) {
  out.push_back(static_cast<std::byte>(v));
}

void pdb_push_u16(std::vector<std::byte>& out, std::uint16_t v) {
  pdb_push_u8(out, static_cast<std::uint8_t>(v & 0xFFU));
  pdb_push_u8(out, static_cast<std::uint8_t>((v >> 8U) & 0xFFU));
}

void pdb_push_u32(std::vector<std::byte>& out, std::uint32_t v) {
  for (int i = 0; i < 4; ++i) {
    pdb_push_u8(out, static_cast<std::uint8_t>((v >> (i * 8)) & 0xFFU));
  }
}

void pdb_pad4(std::vector<std::byte>& out) {
  while ((out.size() % 4U) != 0U) {
    pdb_push_u8(out, 0);
  }
}

void pdb_append_record(std::vector<std::byte>& tpi, std::uint16_t kind,
                       std::vector<std::byte> body) {
  pdb_pad4(body);
  pdb_push_u16(tpi, static_cast<std::uint16_t>(2 + body.size()));
  pdb_push_u16(tpi, kind);
  tpi.insert(tpi.end(), body.begin(), body.end());
}

std::vector<std::byte> make_lf_class_body(std::uint32_t derived_list, const char* name) {
  std::vector<std::byte> body;
  pdb_push_u16(body, 0);             // count
  pdb_push_u16(body, 0);             // property
  pdb_push_u32(body, 0);             // field_list
  pdb_push_u32(body, derived_list);  // derived_list
  pdb_push_u32(body, 0);             // vtshape
  pdb_push_u16(body, 8);             // size (LF_USHORT-free inline numeric < 0x8000)
  for (const char* p = name; *p != '\0'; ++p) {
    pdb_push_u8(body, static_cast<std::uint8_t>(*p));
  }
  pdb_push_u8(body, 0);
  return body;
}

std::vector<std::byte> build_synthetic_pdb(const std::vector<std::byte>& tpi_records) {
  constexpr std::uint32_t kBlockSize = 512;
  constexpr std::uint32_t kBlockCount = 6;  // 0=sb, 1=bmap, 2=dir, 3=info, 4=tpi, 5=dbi
  std::vector<std::byte> file(kBlockSize * kBlockCount, std::byte{0});

  auto write_u32 = [&](std::size_t off, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) {
      file[off + static_cast<std::size_t>(i)] = static_cast<std::byte>((v >> (i * 8)) & 0xFFU);
    }
  };

  // Stream 1: PDB Info (28 bytes).
  std::vector<std::byte> info_stream;
  pdb_push_u32(info_stream, 20000404);
  pdb_push_u32(info_stream, 0);
  pdb_push_u32(info_stream, 1);  // age
  for (int i = 0; i < 16; ++i) pdb_push_u8(info_stream, static_cast<std::uint8_t>(i));

  // Stream 2: TPI (56-byte header + records).
  std::vector<std::byte> tpi_stream;
  pdb_push_u32(tpi_stream, 20040203);
  pdb_push_u32(tpi_stream, 56);      // header_size
  pdb_push_u32(tpi_stream, 0x1000);  // type_index_begin
  tpi_stream.resize(56, std::byte{0});
  tpi_stream.insert(tpi_stream.end(), tpi_records.begin(), tpi_records.end());
  EXPECT_LE(tpi_stream.size(), kBlockSize);

  // Stream 3: minimal 64-byte DBI header (symbols stream = 0xffff).
  std::vector<std::byte> dbi_stream(64, std::byte{0});
  dbi_stream[20] = std::byte{0xff};
  dbi_stream[21] = std::byte{0xff};

  // Stream directory (4 streams: 0=nil, 1=info@blk3, 2=tpi@blk4, 3=dbi@blk5).
  std::vector<std::byte> dir;
  pdb_push_u32(dir, 4);  // stream count
  pdb_push_u32(dir, 0xffff'ffffU);
  pdb_push_u32(dir, static_cast<std::uint32_t>(info_stream.size()));
  pdb_push_u32(dir, static_cast<std::uint32_t>(tpi_stream.size()));
  pdb_push_u32(dir, static_cast<std::uint32_t>(dbi_stream.size()));
  pdb_push_u32(dir, 3);  // stream 1 block
  pdb_push_u32(dir, 4);  // stream 2 block
  pdb_push_u32(dir, 5);  // stream 3 block

  static constexpr char kMagic[32] = {'M', 'i', 'c',  'r',  'o',  's', 'o', 'f', 't', ' ', 'C',
                                      '/', 'C', '+',  '+',  ' ',  'M', 'S', 'F', ' ', '7', '.',
                                      '0', '0', '\r', '\n', 0x1a, 'D', 'S', 0,   0,   0};
  for (std::size_t i = 0; i < 32; ++i) {
    file[i] = static_cast<std::byte>(kMagic[i]);
  }
  write_u32(32, kBlockSize);
  write_u32(36, 1);            // free block map
  write_u32(40, kBlockCount);  // block count
  write_u32(44, static_cast<std::uint32_t>(dir.size()));
  write_u32(48, 0);
  write_u32(52, 1);  // block map at block 1

  // Block 1: directory block map -> [2]
  write_u32(kBlockSize * 1, 2);
  // Block 2: directory
  std::copy(dir.begin(), dir.end(), file.begin() + kBlockSize * 2);
  // Block 3: PDB info stream
  std::copy(info_stream.begin(), info_stream.end(), file.begin() + kBlockSize * 3);
  // Block 4: TPI stream
  std::copy(tpi_stream.begin(), tpi_stream.end(), file.begin() + kBlockSize * 4);
  // Block 5: DBI stream
  std::copy(dbi_stream.begin(), dbi_stream.end(), file.begin() + kBlockSize * 5);
  return file;
}

}  // namespace

TEST(PdbReader, ReadsValidLfDerivedList) {
  std::vector<std::byte> tpi;
  pdb_append_record(tpi, 0x1504, make_lf_class_body(0x1003, "Base"));  // 0x1000
  pdb_append_record(tpi, 0x1504, make_lf_class_body(0, "ChildA"));     // 0x1001
  pdb_append_record(tpi, 0x1504, make_lf_class_body(0, "ChildB"));     // 0x1002
  std::vector<std::byte> derived;
  pdb_push_u32(derived, 2);
  pdb_push_u32(derived, 0x1001);
  pdb_push_u32(derived, 0x1002);
  pdb_append_record(tpi, 0x1204, std::move(derived));  // 0x1003 (LF_DERIVED)

  const auto pdb = build_synthetic_pdb(tpi);
  auto res = donkey::read_pdb(pdb);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().code << ": " << res.diagnostic().message;
  EXPECT_FALSE(res.value().partial);
  const donkey::PdbType* base = complete_type_named(res.value(), "Base");
  ASSERT_NE(base, nullptr);
  EXPECT_EQ(base->derived, (std::vector<std::uint32_t>{0x1001U, 0x1002U}));
}

TEST(PdbReader, ReportsTruncatedAndMissingLfDerivedLists) {
  {
    std::vector<std::byte> tpi;
    std::vector<std::byte> bad_derived;
    pdb_push_u32(bad_derived, 4);       // claims 4 derived indices
    pdb_push_u32(bad_derived, 0x1001);  // only 1 present
    pdb_append_record(tpi, 0x1204, std::move(bad_derived));

    const auto pdb = build_synthetic_pdb(tpi);
    auto res = donkey::read_pdb(pdb);
    ASSERT_TRUE(res.has_value());
    EXPECT_TRUE(res.value().partial);
    bool reported = false;
    for (const auto& d : res.value().diagnostics) {
      reported = reported || d.code == "pdb.derived_list";
    }
    EXPECT_TRUE(reported);
  }
  {
    std::vector<std::byte> tpi;
    pdb_append_record(tpi, 0x1504, make_lf_class_body(0x1099, "OrphanBase"));  // missing index
    const auto pdb = build_synthetic_pdb(tpi);
    auto res = donkey::read_pdb(pdb);
    ASSERT_TRUE(res.has_value());
    EXPECT_TRUE(res.value().partial);
    bool reported = false;
    for (const auto& d : res.value().diagnostics) {
      reported = reported || d.code == "pdb.derived_list";
    }
    EXPECT_TRUE(reported);
  }
}
