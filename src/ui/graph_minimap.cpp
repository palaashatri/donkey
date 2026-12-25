#include "graph_minimap.h"

#include <algorithm>

namespace donkey::ui {

Rect2f compute_graph_bounds(std::span<const GraphNode> nodes) noexcept {
  if (nodes.empty()) {
    return Rect2f{};
  }
  float min_x = nodes.front().x;
  float min_y = nodes.front().y;
  float max_x = nodes.front().x + nodes.front().width;
  float max_y = nodes.front().y + nodes.front().height;
  for (std::size_t i = 1; i < nodes.size(); ++i) {
    const GraphNode& node = nodes[i];
    min_x = std::min(min_x, node.x);
    min_y = std::min(min_y, node.y);
    max_x = std::max(max_x, node.x + node.width);
    max_y = std::max(max_y, node.y + node.height);
  }
  return Rect2f{min_x, min_y, max_x - min_x, max_y - min_y};
}

MinimapTransform compute_minimap_transform(Rect2f minimap_outer, float padding,
                                           Rect2f world_bounds) noexcept {
  MinimapTransform transform;
  transform.outer = minimap_outer;
  const float pad = std::max(0.0f, padding);
  const float inner_w = std::max(1.0f, minimap_outer.w - pad * 2.0f);
  const float inner_h = std::max(1.0f, minimap_outer.h - pad * 2.0f);
  transform.inner = Rect2f{minimap_outer.x + pad, minimap_outer.y + pad, inner_w, inner_h};
  transform.world = world_bounds;

  const float world_w = std::max(1.0f, world_bounds.w);
  const float world_h = std::max(1.0f, world_bounds.h);
  transform.scale = std::min(inner_w / world_w, inner_h / world_h);
  transform.offset = Vec2f{
      transform.inner.x + (inner_w - world_w * transform.scale) * 0.5f -
          world_bounds.x * transform.scale,
      transform.inner.y + (inner_h - world_h * transform.scale) * 0.5f -
          world_bounds.y * transform.scale,
  };
  return transform;
}

Rect2f world_rect_to_minimap(Rect2f world_rect, const MinimapTransform& transform) noexcept {
  return Rect2f{
      transform.offset.x + world_rect.x * transform.scale,
      transform.offset.y + world_rect.y * transform.scale,
      world_rect.w * transform.scale,
      world_rect.h * transform.scale,
  };
}

Rect2f viewport_rect_on_minimap(Vec2f canvas_size, Vec2f pan, float zoom,
                                const MinimapTransform& transform) noexcept {
  const float safe_zoom = zoom > 0.0f ? zoom : 1.0f;
  const Rect2f world_view{-pan.x / safe_zoom, -pan.y / safe_zoom, canvas_size.x / safe_zoom,
                          canvas_size.y / safe_zoom};
  const Rect2f raw = world_rect_to_minimap(world_view, transform);
  const float left = std::clamp(raw.x, transform.inner.x, transform.inner.right());
  const float top = std::clamp(raw.y, transform.inner.y, transform.inner.bottom());
  const float right = std::clamp(raw.right(), transform.inner.x, transform.inner.right());
  const float bottom = std::clamp(raw.bottom(), transform.inner.y, transform.inner.bottom());
  return Rect2f{left, top, std::max(0.0f, right - left), std::max(0.0f, bottom - top)};
}

Vec2f pan_for_minimap_point(Vec2f minimap_point, const MinimapTransform& transform,
                            Vec2f canvas_size, float zoom) noexcept {
  const float safe_scale = transform.scale > 0.0f ? transform.scale : 1.0f;
  const float world_x = (minimap_point.x - transform.offset.x) / safe_scale;
  const float world_y = (minimap_point.y - transform.offset.y) / safe_scale;
  return Vec2f{canvas_size.x * 0.5f - world_x * zoom, canvas_size.y * 0.5f - world_y * zoom};
}

Vec2f zoom_pan_around_anchor(Vec2f pan, float old_zoom, float new_zoom, Vec2f anchor) noexcept {
  if (old_zoom <= 0.0f) {
    return pan;
  }
  const float ratio = new_zoom / old_zoom;
  return Vec2f{
      anchor.x - (anchor.x - pan.x) * ratio,
      anchor.y - (anchor.y - pan.y) * ratio,
  };
}

}  // namespace donkey::ui
