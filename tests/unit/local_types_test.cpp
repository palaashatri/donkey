#include <gtest/gtest.h>

#include <string>

#include "donkey/project/cdecl.h"
#include "donkey/project/local_types.h"
#include "donkey/project/types.h"

namespace {

donkey::CDeclarationOptions sysv_options() {
  donkey::CDeclarationOptions options;
  options.bit_fields = donkey::CBitFieldLayout::SystemV;
  options.long_double_size = 16;
  return options;
}

donkey::TypeTable table_with(std::string_view declarations) {
  auto parsed = donkey::parse_c_declarations(declarations, donkey::TypeTable{}, sysv_options());
  EXPECT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  donkey::TypeTable table;
  if (parsed.has_value()) {
    for (const donkey::TypeDefinition& definition : parsed.value()) {
      table.put(definition);
    }
  }
  return table;
}

}  // namespace

// G12-T3: a snippet is checked by the bounded C declaration parser and stored as a declaration
// template around the reserved declarator.
TEST(LocalTypeResolve, SnippetsBecomeTemplates) {
  const donkey::TypeTable empty;
  const auto integer = donkey::resolve_local_type("int", empty, sysv_options());
  ASSERT_TRUE(integer.has_value()) << integer.diagnostic().message;
  EXPECT_EQ(integer.value().declaration_template, "int __donkey_local_type__");

  const auto pointer = donkey::resolve_local_type("char *", empty, sysv_options());
  ASSERT_TRUE(pointer.has_value()) << pointer.diagnostic().message;
  EXPECT_EQ(pointer.value().declaration_template, "char *__donkey_local_type__");

  const auto unsigned_long = donkey::resolve_local_type("unsigned long", empty, sysv_options());
  ASSERT_TRUE(unsigned_long.has_value()) << unsigned_long.diagnostic().message;
  EXPECT_EQ(unsigned_long.value().declaration_template, "unsigned long __donkey_local_type__");
}

TEST(LocalTypeResolve, StoreNamesResolveByName) {
  const donkey::TypeTable table = table_with(
      "struct point { int x; int y; };\ntypedef struct point point_t;\ntypedef int scores[4];\n");
  const auto by_typedef = donkey::resolve_local_type("point_t", table, sysv_options());
  ASSERT_TRUE(by_typedef.has_value()) << by_typedef.diagnostic().message;
  EXPECT_EQ(by_typedef.value().declaration_template, "point_t __donkey_local_type__");
  EXPECT_TRUE(by_typedef.value().added.empty());

  const auto by_tag = donkey::resolve_local_type("point", table, sysv_options());
  ASSERT_TRUE(by_tag.has_value()) << by_tag.diagnostic().message;
  EXPECT_EQ(by_tag.value().declaration_template, "struct point __donkey_local_type__");

  const auto array = donkey::resolve_local_type("scores", table, sysv_options());
  ASSERT_TRUE(array.has_value()) << array.diagnostic().message;
  EXPECT_EQ(array.value().declaration_template, "scores __donkey_local_type__");
}

// A typedef named like the reserved declarator would declare it twice, so selecting it by id is
// refused as the text resolver refuses it.
TEST(LocalTypeResolve, ATypeNamedLikeTheReservedDeclaratorIsRefusedById) {
  const donkey::TypeTable table = table_with("typedef int __donkey_local_type__;\n");
  bool found = false;
  for (const donkey::TypeDefinition& type : table.list()) {
    if (type.name == "__donkey_local_type__") {
      found = true;
      const auto by_id = donkey::resolve_local_type_id(type.id, table);
      EXPECT_FALSE(by_id.has_value());
    }
  }
  EXPECT_TRUE(found);
}

TEST(LocalTypeResolve, AStructDefinitionInASnippetIsReturnedForStorage) {
  const donkey::TypeTable empty;
  const auto resolved =
      donkey::resolve_local_type("struct rect { int w; int h; } *", empty, sysv_options());
  ASSERT_TRUE(resolved.has_value()) << resolved.diagnostic().message;
  EXPECT_EQ(resolved.value().declaration_template, "struct rect *__donkey_local_type__");
  bool stored_rect = false;
  for (const donkey::TypeDefinition& definition : resolved.value().added) {
    stored_rect = stored_rect || definition.name == "rect";
    EXPECT_NE(definition.name, "__donkey_local_type__");
  }
  EXPECT_TRUE(stored_rect);
}

TEST(LocalTypeResolve, UnknownAndUnusableTypesAreRefused) {
  const donkey::TypeTable empty;
  const auto unknown = donkey::resolve_local_type("nosuchtype *", empty, sysv_options());
  ASSERT_FALSE(unknown.has_value());
  EXPECT_EQ(unknown.diagnostic().code, "cdecl.unknown_type");

  const auto garbage = donkey::resolve_local_type("int [", empty, sysv_options());
  ASSERT_FALSE(garbage.has_value());

  const auto void_local = donkey::resolve_local_type("void", empty, sysv_options());
  ASSERT_FALSE(void_local.has_value());
  EXPECT_EQ(void_local.diagnostic().code, "project.local_type_invalid");
  EXPECT_TRUE(donkey::resolve_local_type("void *", empty, sysv_options()).has_value());

  const auto blank = donkey::resolve_local_type("  ", empty, sysv_options());
  ASSERT_FALSE(blank.has_value());
  EXPECT_EQ(blank.diagnostic().code, "project.local_type_invalid");

  const auto reserved =
      donkey::resolve_local_type("int __donkey_local_type__", empty, sysv_options());
  ASSERT_FALSE(reserved.has_value());
}

TEST(LocalTypeResolve, FunctionAndIncompleteTypesAreRefusedByValueOnly) {
  const donkey::TypeTable table = table_with("int puts(char *s);\nstruct opaque;\n");
  const auto function = donkey::resolve_local_type("puts", table, sysv_options());
  ASSERT_FALSE(function.has_value());
  EXPECT_EQ(function.diagnostic().code, "project.local_type_invalid");

  const auto incomplete = donkey::resolve_local_type("struct opaque", table, sysv_options());
  ASSERT_FALSE(incomplete.has_value());
  const auto pointer = donkey::resolve_local_type("struct opaque *", table, sysv_options());
  ASSERT_TRUE(pointer.has_value()) << pointer.diagnostic().message;
  EXPECT_EQ(pointer.value().declaration_template, "struct opaque *__donkey_local_type__");
}

// G05-T4: a surface that chose a row resolves the type by id, so a duplicate name cannot pick
// another type, and an unusable type or unknown id is refused the same way as by name.
TEST(LocalTypeResolve, ATypeResolvesByIdEvenWhenItsNameRepeats) {
  donkey::TypeTable table = table_with("struct point { int x; int y; };\nlong long point_sum();\n");
  donkey::TypeId point_id{};
  donkey::TypeId function_id{};
  for (const donkey::TypeDefinition& type : table.list()) {
    if (type.name == "point") {
      point_id = type.id;
    }
    if (type.name == "point_sum") {
      function_id = type.id;
    }
  }
  ASSERT_TRUE(point_id.valid());
  ASSERT_TRUE(function_id.valid());

  donkey::TypeDefinition other;
  other.id = donkey::TypeId{1000};
  other.kind = donkey::TypeKind::Integer;
  other.name = "point";  // the same name as the struct, a different type
  other.size = 4;
  other.is_signed = true;
  table.put(other);

  const auto by_id = donkey::resolve_local_type_id(point_id, table);
  ASSERT_TRUE(by_id.has_value()) << by_id.diagnostic().message;
  EXPECT_EQ(by_id.value().declaration_template, "struct point __donkey_local_type__");
  EXPECT_TRUE(by_id.value().added.empty());
  const auto other_by_id = donkey::resolve_local_type_id(donkey::TypeId{1000}, table);
  ASSERT_TRUE(other_by_id.has_value()) << other_by_id.diagnostic().message;
  // The integer prints its own name, so the two templates differ even though the names do not.
  EXPECT_EQ(other_by_id.value().declaration_template, "point __donkey_local_type__");
  EXPECT_NE(other_by_id.value().declaration_template, by_id.value().declaration_template);

  const auto function = donkey::resolve_local_type_id(function_id, table);
  ASSERT_FALSE(function.has_value());
  EXPECT_EQ(function.diagnostic().code, "project.local_type_invalid");
  const auto unknown = donkey::resolve_local_type_id(donkey::TypeId{9999}, table);
  ASSERT_FALSE(unknown.has_value());
  EXPECT_EQ(unknown.diagnostic().code, "project.local_type_unknown");
}
