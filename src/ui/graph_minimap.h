#pragma once

#include <span>

#include "donkey/analysis/graph_layout.h"

namespace donkey::ui {

struct Vec2f {
  float x = 0.0f;
  float y = 0.0f;
};

struct Rect2f {
  float x = 0.0f;
  float y = 0.0f;
  float w = 0.0f;
  float h = 0.0f;

  [[nodiscard]] constexpr float right() const noexcept { return x + w; }
  [[nodiscard]] constexpr float bottom() const noexcept { return y + h; }
  [[nodiscard]] constexpr bool contains(Vec2f p) const noexcept {
    return p.x >= x && p.x <= right() && p.y >= y && p.y <= bottom();
  }
};

struct MinimapTransform {
  Rect2f outer;
  Rect2f inner;
  Rect2f world;
  float scale = 1.0f;
  Vec2f offset;
};

[[nodiscard]] Rect2f compute_graph_bounds(std::span<const GraphNode> nodes) noexcept;

[[nodiscard]] MinimapTransform compute_minimap_transform(Rect2f minimap_outer, float padding,
                                                         Rect2f world_bounds) noexcept;

[[nodiscard]] Rect2f world_rect_to_minimap(Rect2f world_rect,
                                           const MinimapTransform& transform) noexcept;

[[nodiscard]] Rect2f viewport_rect_on_minimap(Vec2f canvas_size, Vec2f pan, float zoom,
                                              const MinimapTransform& transform) noexcept;

[[nodiscard]] Vec2f pan_for_minimap_point(Vec2f minimap_point, const MinimapTransform& transform,
                                          Vec2f canvas_size, float zoom) noexcept;

[[nodiscard]] Vec2f zoom_pan_around_anchor(Vec2f pan, float old_zoom, float new_zoom,
                                           Vec2f anchor) noexcept;

}  // namespace donkey::ui
