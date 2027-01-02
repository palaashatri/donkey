#include "donkey/project/struct_synth.h"

#include <gtest/gtest.h>

#include <vector>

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

}  // namespace
}  // namespace donkey
