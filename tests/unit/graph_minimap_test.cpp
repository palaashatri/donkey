#include "graph_minimap.h"

#include <gtest/gtest.h>

#include <vector>

namespace donkey::ui {
namespace {

TEST(GraphMinimap, ComputeGraphBoundsHandlesEmptySingleMultiAndNegative) {
  const Rect2f empty = compute_graph_bounds({});
  EXPECT_FLOAT_EQ(empty.x, 0.0f);
  EXPECT_FLOAT_EQ(empty.y, 0.0f);
  EXPECT_FLOAT_EQ(empty.w, 0.0f);
  EXPECT_FLOAT_EQ(empty.h, 0.0f);

  std::vector<GraphNode> nodes;
  GraphNode a;
  a.x = -120.0f;
  a.y = -40.0f;
  a.width = 200.0f;
  a.height = 80.0f;
  nodes.push_back(a);

  const Rect2f single = compute_graph_bounds(nodes);
  EXPECT_FLOAT_EQ(single.x, -120.0f);
  EXPECT_FLOAT_EQ(single.y, -40.0f);
  EXPECT_FLOAT_EQ(single.w, 200.0f);
  EXPECT_FLOAT_EQ(single.h, 80.0f);

  GraphNode b;
  b.x = 300.0f;
  b.y = 200.0f;
  b.width = 100.0f;
  b.height = 60.0f;
  nodes.push_back(b);

  const Rect2f multi = compute_graph_bounds(nodes);
  EXPECT_FLOAT_EQ(multi.x, -120.0f);
  EXPECT_FLOAT_EQ(multi.y, -40.0f);
  EXPECT_FLOAT_EQ(multi.w, 520.0f);
  EXPECT_FLOAT_EQ(multi.h, 300.0f);
}

TEST(GraphMinimap, TransformPreservesAspectRatioAndCenters) {
  const Rect2f outer{100.0f, 50.0f, 180.0f, 120.0f};
  // Wide world: constrained by inner width (168 / 400 = 0.42).
  const MinimapTransform wide =
      compute_minimap_transform(outer, 6.0f, Rect2f{0.0f, 0.0f, 400.0f, 100.0f});
  EXPECT_NEAR(wide.scale, 168.0f / 400.0f, 1e-5f);
  const Rect2f wide_mapped = world_rect_to_minimap(Rect2f{0.0f, 0.0f, 400.0f, 100.0f}, wide);
  EXPECT_NEAR(wide_mapped.x, wide.inner.x, 1e-4f);
  EXPECT_NEAR(wide_mapped.w, wide.inner.w, 1e-4f);
  EXPECT_NEAR(wide_mapped.y + wide_mapped.h * 0.5f, wide.inner.y + wide.inner.h * 0.5f, 1e-4f);

  // Tall world: constrained by inner height (108 / 600 = 0.18).
  const MinimapTransform tall =
      compute_minimap_transform(outer, 6.0f, Rect2f{10.0f, 20.0f, 100.0f, 600.0f});
  EXPECT_NEAR(tall.scale, 108.0f / 600.0f, 1e-5f);
  const Rect2f tall_mapped = world_rect_to_minimap(Rect2f{10.0f, 20.0f, 100.0f, 600.0f}, tall);
  EXPECT_NEAR(tall_mapped.y, tall.inner.y, 1e-4f);
  EXPECT_NEAR(tall_mapped.h, tall.inner.h, 1e-4f);
  EXPECT_NEAR(tall_mapped.x + tall_mapped.w * 0.5f, tall.inner.x + tall.inner.w * 0.5f, 1e-4f);
}

TEST(GraphMinimap, ViewportClampsAndPointPanRoundTrips) {
  const Rect2f outer{500.0f, 400.0f, 180.0f, 120.0f};
  const Rect2f world{-50.0f, -20.0f, 1000.0f, 800.0f};
  const MinimapTransform t = compute_minimap_transform(outer, 6.0f, world);

  const Rect2f full_clamped =
      viewport_rect_on_minimap(Vec2f{1200.0f, 900.0f}, Vec2f{200.0f, 200.0f}, 0.1f, t);
  EXPECT_NEAR(full_clamped.x, t.inner.x, 1e-4f);
  EXPECT_NEAR(full_clamped.y, t.inner.y, 1e-4f);
  EXPECT_NEAR(full_clamped.w, t.inner.w, 1e-4f);
  EXPECT_NEAR(full_clamped.h, t.inner.h, 1e-4f);

  const Rect2f offscreen_clamped =
      viewport_rect_on_minimap(Vec2f{1200.0f, 900.0f}, Vec2f{2000.0f, 2000.0f}, 0.1f, t);
  EXPECT_FLOAT_EQ(offscreen_clamped.w, 0.0f);
  EXPECT_FLOAT_EQ(offscreen_clamped.h, 0.0f);

  const Vec2f canvas{800.0f, 600.0f};
  const float zoom = 1.5f;
  const Vec2f target_world{320.0f, 210.0f};
  const Vec2f minimap_pt{t.offset.x + target_world.x * t.scale,
                         t.offset.y + target_world.y * t.scale};
  const Vec2f pan = pan_for_minimap_point(minimap_pt, t, canvas, zoom);
  EXPECT_NEAR(pan.x + target_world.x * zoom, canvas.x * 0.5f, 1e-3f);
  EXPECT_NEAR(pan.y + target_world.y * zoom, canvas.y * 0.5f, 1e-3f);
}

TEST(GraphMinimap, ZoomPanKeepsAnchorFixedAndGuardsNonPositiveOldZoom) {
  const Vec2f pan{40.0f, -25.0f};
  const Vec2f anchor{300.0f, 200.0f};
  const float old_zoom = 0.8f;
  const float new_zoom = 1.6f;

  const float world_x = (anchor.x - pan.x) / old_zoom;
  const float world_y = (anchor.y - pan.y) / old_zoom;
  const Vec2f updated = zoom_pan_around_anchor(pan, old_zoom, new_zoom, anchor);
  EXPECT_NEAR(updated.x + world_x * new_zoom, anchor.x, 1e-3f);
  EXPECT_NEAR(updated.y + world_y * new_zoom, anchor.y, 1e-3f);

  const Vec2f unchanged_zero = zoom_pan_around_anchor(pan, 0.0f, new_zoom, anchor);
  EXPECT_FLOAT_EQ(unchanged_zero.x, pan.x);
  EXPECT_FLOAT_EQ(unchanged_zero.y, pan.y);

  const Vec2f unchanged_neg = zoom_pan_around_anchor(pan, -1.0f, new_zoom, anchor);
  EXPECT_FLOAT_EQ(unchanged_neg.x, pan.x);
  EXPECT_FLOAT_EQ(unchanged_neg.y, pan.y);
}

}  // namespace
}  // namespace donkey::ui
