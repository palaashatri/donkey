#include "donkey/project/struct_synth.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "donkey/project/cdecl.h"

namespace donkey {
namespace {

TEST(StructSynth, BuildsValidatedStructWithGapsTrailingPadAndCoalescing) {
  TypeTable table;
  const std::vector<ObservedFieldAccess> accesses = {
      {16, 1, "flags"},
      {0, 4, "count"},
      {0, 4, ""},  // duplicate should coalesce with named "count"
      {8, 8, "next"},
  };
  auto res = synthesize_struct_type(table, "node_t", accesses);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_EQ(res.value().size, 24u);
  EXPECT_EQ(res.value().field_count, 3u);
  EXPECT_EQ(res.value().padding_count, 1u);
  ASSERT_TRUE(table.validate().has_value());

  const TypeDefinition* st = table.find(res.value().struct_id);
  ASSERT_NE(st, nullptr);
  ASSERT_EQ(st->fields.size(), 4u);
  EXPECT_EQ(st->fields[0].name, "count");
  EXPECT_EQ(st->fields[0].offset, 0u);
  EXPECT_EQ(st->fields[1].name, "pad_0x4");
  EXPECT_EQ(st->fields[1].offset, 4u);
  EXPECT_EQ(st->fields[2].name, "next");
  EXPECT_EQ(st->fields[2].offset, 8u);
  EXPECT_EQ(st->fields[3].name, "flags");
  EXPECT_EQ(st->fields[3].offset, 16u);
  EXPECT_EQ(c_declaration(table, res.value().struct_id, "p"), "struct node_t p");
}

TEST(StructSynth, HandlesUnalignedAccessAndRejectsBadInputsWithoutMutation) {
  TypeTable table;
  const std::vector<ObservedFieldAccess> unaligned = {
      {2, 4, "raw_u32"},
  };
  auto ok = synthesize_struct_type(table, "packed_view", unaligned);
  ASSERT_TRUE(ok.has_value()) << ok.diagnostic().message;
  ASSERT_TRUE(table.validate().has_value());
  EXPECT_EQ(ok.value().size, 6u);

  const std::size_t size_before = table.size();
  const std::vector<ObservedFieldAccess> overlap = {{0, 8, "a"}, {4, 4, "b"}};
  auto r_ov = synthesize_struct_type(table, "bad_ov", overlap);
  ASSERT_FALSE(r_ov.has_value());
  EXPECT_EQ(r_ov.diagnostic().code, "struct_synth.overlapping_fields");
  EXPECT_EQ(table.size(), size_before);

  const std::vector<ObservedFieldAccess> neg = {{-4, 4, "a"}};
  EXPECT_EQ(synthesize_struct_type(table, "bad_neg", neg).diagnostic().code,
            "struct_synth.negative_offset");
  const std::vector<ObservedFieldAccess> badw = {{0, 3, "a"}};
  EXPECT_EQ(synthesize_struct_type(table, "bad_w", badw).diagnostic().code,
            "struct_synth.unsupported_width");
  EXPECT_EQ(synthesize_struct_type(table, "bad_empty", {}).diagnostic().code, "struct_synth.empty");
  const std::vector<ObservedFieldAccess> kw_struct = {{0, 4, "value"}};
  EXPECT_FALSE(synthesize_struct_type(table, "int", kw_struct).has_value());
  const std::vector<ObservedFieldAccess> kw_member = {{0, 4, "return"}};
  EXPECT_FALSE(synthesize_struct_type(table, "ok_name", kw_member).has_value());
  EXPECT_EQ(table.size(), size_before);
}

TEST(StructSynth, ExcludesBooleanTypesEnforcesGapRepresentabilityAndRejectsTagConflicts) {
  TypeTable table;
  TypeDefinition bool_def;
  bool_def.id = table.next_id();
  bool_def.kind = TypeKind::Integer;
  bool_def.name = "_Bool";
  bool_def.size = 1;
  bool_def.is_signed = false;
  table.put(bool_def);

  TypeDefinition cpp_bool;
  cpp_bool.id = table.next_id();
  cpp_bool.kind = TypeKind::Integer;
  cpp_bool.name = "bool";
  cpp_bool.size = 1;
  cpp_bool.is_signed = false;
  table.put(cpp_bool);

  const std::vector<ObservedFieldAccess> byte_acc = {{0, 1, "raw_byte"}};
  auto byte_res = synthesize_struct_type(table, "byte_holder", byte_acc);
  ASSERT_TRUE(byte_res.has_value()) << byte_res.diagnostic().message;
  const TypeDefinition* holder = table.find(byte_res.value().struct_id);
  ASSERT_NE(holder, nullptr);
  ASSERT_EQ(holder->fields.size(), 1u);
  const std::string field_decl = c_declaration(table, holder->fields[0].type, "raw_byte");
  EXPECT_EQ(field_decl, "uint8_t raw_byte");

  // Reject conflicting visible struct tags without mutating table.
  const std::size_t before_conflict = table.size();
  auto conflict = synthesize_struct_type(table, "byte_holder", byte_acc);
  ASSERT_FALSE(conflict.has_value());
  EXPECT_EQ(conflict.diagnostic().code, "struct_synth.tag_conflict");
  EXPECT_EQ(table.size(), before_conflict);

  // insert_gap_padding = false accepts natural ABI alignment gaps, rejects unrepresentable gaps.
  StructSynthOptions no_pad;
  no_pad.insert_gap_padding = false;
  const std::vector<ObservedFieldAccess> natural_gap = {{0, 1, "a"}, {4, 4, "b"}};
  auto nat_ok = synthesize_struct_type(table, "natural_s", natural_gap, no_pad);
  ASSERT_TRUE(nat_ok.has_value()) << nat_ok.diagnostic().message;
  EXPECT_EQ(nat_ok.value().size, 8u);
  EXPECT_EQ(nat_ok.value().padding_count, 0u);

  const std::size_t before_gap = table.size();
  const std::vector<ObservedFieldAccess> leading_gap = {{8, 4, "value"}};
  auto gap_fail = synthesize_struct_type(table, "bad_gap", leading_gap, no_pad);
  ASSERT_FALSE(gap_fail.has_value());
  EXPECT_EQ(gap_fail.diagnostic().code, "struct_synth.unrepresentable_gap");
  EXPECT_EQ(table.size(), before_gap);

  const std::vector<ObservedFieldAccess> middle_gap = {{0, 4, "a"}, {8, 4, "b"}};
  auto mid_fail = synthesize_struct_type(table, "bad_mid_gap", middle_gap, no_pad);
  ASSERT_FALSE(mid_fail.has_value());
  EXPECT_EQ(mid_fail.diagnostic().code, "struct_synth.unrepresentable_gap");
  EXPECT_EQ(table.size(), before_gap);
}

TEST(StructSynth, AvoidsShadowedTypedefScalarAndRoundTripsThroughCdecl) {
  // An existing typedef `uint64_t` with 4-byte alignment must not be selected when synthesizing
  // a naturally 8-byte-aligned field: the fallback must pick `unsigned long long` so reparsing
  // the printed fields reproduces the exact layout (offset 8, size 16).
  TypeTable base;
  TypeDefinition misaligned_u64;
  misaligned_u64.id = base.next_id();
  misaligned_u64.kind = TypeKind::Integer;
  misaligned_u64.name = "uint64_t";
  misaligned_u64.typedef_named = true;
  misaligned_u64.size = 8;
  misaligned_u64.alignment = 4;
  misaligned_u64.is_signed = false;
  base.put(misaligned_u64);

  TypeTable synth = base;
  StructSynthOptions no_pad;
  no_pad.insert_gap_padding = false;
  const std::vector<ObservedFieldAccess> accesses = {{0, 1, "a"}, {8, 8, "b"}};
  auto res = synthesize_struct_type(synth, "shadow_test", accesses, no_pad);
  ASSERT_TRUE(res.has_value()) << res.diagnostic().message;
  EXPECT_EQ(res.value().size, 16u);

  const TypeDefinition* st = synth.find(res.value().struct_id);
  ASSERT_NE(st, nullptr);
  ASSERT_EQ(st->fields.size(), 2u);
  std::string decl = "struct shadow_test { ";
  for (const TypeField& f : st->fields) {
    decl += c_declaration(synth, f.type, f.name) + "; ";
  }
  decl += "};";
  EXPECT_NE(decl.find("unsigned long long b;"), std::string::npos) << decl;

  auto reparsed = parse_c_declarations(decl, base);
  ASSERT_TRUE(reparsed.has_value()) << reparsed.diagnostic().message;
  const TypeDefinition* reparsed_st = nullptr;
  for (const TypeDefinition& d : reparsed.value()) {
    if (d.kind == TypeKind::Struct && d.name == "shadow_test") {
      reparsed_st = &d;
      break;
    }
  }
  ASSERT_NE(reparsed_st, nullptr);
  EXPECT_EQ(reparsed_st->size, 16u);
  ASSERT_EQ(reparsed_st->fields.size(), 2u);
  EXPECT_EQ(reparsed_st->fields[0].offset, 0u);
  EXPECT_EQ(reparsed_st->fields[1].offset, 8u);

  // Normal compatible `typedef unsigned char uint8_t;` round-trips cleanly.
  TypeTable normal_td;
  auto td_parsed = parse_c_declarations("typedef unsigned char uint8_t;", normal_td);
  ASSERT_TRUE(td_parsed.has_value()) << td_parsed.diagnostic().message;
  for (const TypeDefinition& d : td_parsed.value()) {
    normal_td.put(d);
  }
  const std::vector<ObservedFieldAccess> small_acc = {{0, 1, "x"}, {4, 4, "y"}};
  auto normal_res = synthesize_struct_type(normal_td, "normal_s", small_acc, no_pad);
  ASSERT_TRUE(normal_res.has_value()) << normal_res.diagnostic().message;
  EXPECT_EQ(normal_res.value().size, 8u);

  // If both `uint64_t` and `unsigned long long` are shadowed/incompatible, fail cleanly without
  // mutating `table`.
  TypeTable blocked = base;
  TypeDefinition misaligned_ull;
  misaligned_ull.id = blocked.next_id();
  misaligned_ull.kind = TypeKind::Integer;
  misaligned_ull.name = "unsigned long long";
  misaligned_ull.size = 8;
  misaligned_ull.alignment = 4;
  misaligned_ull.is_signed = false;
  blocked.put(misaligned_ull);
  const std::size_t blocked_before = blocked.size();
  auto fail = synthesize_struct_type(blocked, "blocked_s", accesses, no_pad);
  ASSERT_FALSE(fail.has_value());
  EXPECT_EQ(fail.diagnostic().code, "struct_synth.scalar_conflict");
  EXPECT_EQ(blocked.size(), blocked_before);
}

}  // namespace
}  // namespace donkey
