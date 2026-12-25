#include "donkey/plugin/extensions.h"

#include <gtest/gtest.h>

namespace donkey {
namespace {

ExtensionDescriptor make_desc(std::string id, std::string plugin_id, ExtensionKind kind,
                              std::int32_t priority, std::uint64_t caps = DONKEY_CAP_NONE) {
  ExtensionDescriptor d;
  d.id = std::move(id);
  d.plugin_id = std::move(plugin_id);
  d.display_name = "Ext " + d.id;
  d.kind = kind;
  d.priority = priority;
  d.required_capabilities = caps;
  return d;
}

TEST(PluginExtensions, RegistersSortsByPriorityAndFiltersByKind) {
  ExtensionRegistry reg;
  ASSERT_TRUE(reg.register_extension(make_desc("ldr.beta", "plug_a", ExtensionKind::Loader, 10,
                                               DONKEY_CAP_READ_BINARY),
                                     DONKEY_CAP_READ_BINARY)
                  .has_value());
  ASSERT_TRUE(reg.register_extension(make_desc("ldr.alpha", "plug_a", ExtensionKind::Loader, 10,
                                               DONKEY_CAP_READ_BINARY),
                                     DONKEY_CAP_READ_BINARY)
                  .has_value());
  ASSERT_TRUE(reg.register_extension(make_desc("ana.high", "plug_b", ExtensionKind::Analyzer, 100,
                                               DONKEY_CAP_ANALYSIS),
                                     DONKEY_CAP_ANALYSIS)
                  .has_value());
  ASSERT_TRUE(reg.register_extension(make_desc("exp.json", "plug_b", ExtensionKind::Exporter, 5),
                                     DONKEY_CAP_NONE)
                  .has_value());
  ASSERT_TRUE(reg.register_extension(make_desc("ui.jump", "plug_c", ExtensionKind::UiAction, 0),
                                     DONKEY_CAP_NONE)
                  .has_value());

  EXPECT_EQ(reg.size(), 5u);
  const auto all = reg.list();
  ASSERT_EQ(all.size(), 5u);
  EXPECT_EQ(all[0].id, "ana.high");
  EXPECT_EQ(all[1].id, "ldr.alpha");
  EXPECT_EQ(all[2].id, "ldr.beta");
  EXPECT_EQ(all[3].id, "exp.json");
  EXPECT_EQ(all[4].id, "ui.jump");

  const auto loaders = reg.list(ExtensionKind::Loader);
  ASSERT_EQ(loaders.size(), 2u);
  EXPECT_EQ(loaders[0].id, "ldr.alpha");
  EXPECT_EQ(loaders[1].id, "ldr.beta");
  EXPECT_STREQ(extension_kind_name(ExtensionKind::UiAction), "ui_action");
}

TEST(PluginExtensions, EnforcesCapabilitiesValidationAndUnregister) {
  ExtensionRegistry reg;

  auto denied = reg.register_extension(
      make_desc("ana.write", "plug_a", ExtensionKind::Analyzer, 0, DONKEY_CAP_PROJECT_WRITE),
      DONKEY_CAP_READ_BINARY);
  ASSERT_FALSE(denied.has_value());
  EXPECT_EQ(denied.diagnostic().status, Status::PermissionDenied);
  EXPECT_EQ(denied.diagnostic().code, "extensions.capability_denied");

  auto unknown_cap = reg.register_extension(
      make_desc("ana.badcap", "plug_a", ExtensionKind::Analyzer, 0, (1ULL << 60)), ~0ULL);
  ASSERT_FALSE(unknown_cap.has_value());
  EXPECT_EQ(unknown_cap.diagnostic().code, "extensions.unknown_capability");

  auto bad_id = reg.register_extension(make_desc("1bad", "plug_a", ExtensionKind::Loader, 0), 0);
  ASSERT_FALSE(bad_id.has_value());
  EXPECT_EQ(bad_id.diagnostic().code, "extensions.invalid_id");

  ExtensionDescriptor ctrl = make_desc("ui.ctrl", "plug_a", ExtensionKind::UiAction, 0);
  ctrl.display_name = "bad\nname";
  auto bad_name = reg.register_extension(ctrl, 0);
  ASSERT_FALSE(bad_name.has_value());
  EXPECT_EQ(bad_name.diagnostic().code, "extensions.invalid_display_name");

  ASSERT_TRUE(
      reg.register_extension(make_desc("e1", "plug_x", ExtensionKind::Exporter, 1), 0).has_value());
  ASSERT_TRUE(
      reg.register_extension(make_desc("e2", "plug_x", ExtensionKind::Analyzer, 2), 0).has_value());
  auto dup = reg.register_extension(make_desc("e1", "plug_y", ExtensionKind::Exporter, 1), 0);
  ASSERT_FALSE(dup.has_value());
  EXPECT_EQ(dup.diagnostic().code, "extensions.duplicate_id");

  EXPECT_EQ(reg.unregister_plugin("plug_x"), 2u);
  EXPECT_EQ(reg.size(), 0u);
  EXPECT_FALSE(reg.unregister_extension("missing"));
}

}  // namespace
}  // namespace donkey
