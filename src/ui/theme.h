#pragma once

#include <filesystem>

#include "imgui.h"

namespace donkey::ui::theme {

/// The user-editable theme tokens (G17). These are the colours the built-in
/// dark theme already derived its palette from, plus the font scale relative
/// to the display scale. Everything else in the style keeps its built-in
/// value. `theme.ini` (next to the dock `layout.ini`) holds these values.
struct Theme {
  ImVec4 accent{0.35f, 0.62f, 0.94f, 1.0f};
  ImVec4 accent_dim{0.25f, 0.45f, 0.70f, 1.0f};
  ImVec4 surface{0.11f, 0.12f, 0.14f, 1.0f};
  ImVec4 surface_alt{0.14f, 0.15f, 0.18f, 1.0f};
  ImVec4 surface_hi{0.19f, 0.21f, 0.25f, 1.0f};
  ImVec4 text{0.88f, 0.90f, 0.94f, 1.0f};
  ImVec4 text_dim{0.58f, 0.62f, 0.68f, 1.0f};
  float font_scale = 1.0f;

  [[nodiscard]] bool operator==(const Theme& other) const {
    const auto same_color = [](const ImVec4& a, const ImVec4& b) {
      return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
    };
    return same_color(accent, other.accent) && same_color(accent_dim, other.accent_dim) &&
           same_color(surface, other.surface) && same_color(surface_alt, other.surface_alt) &&
           same_color(surface_hi, other.surface_hi) && same_color(text, other.text) &&
           same_color(text_dim, other.text_dim) && font_scale == other.font_scale;
  }
};

/// The built-in dark theme.
[[nodiscard]] Theme defaults();

/// Clamp every colour channel to [0, 1] and the font scale to [0.5, 2].
void clamp(Theme& theme);

/// Load tokens from `path` (one `key=value` per line; colours are four
/// space-separated floats). A missing or unreadable file leaves `out` at the
/// defaults and returns false; malformed lines are ignored.
bool load(const std::filesystem::path& path, Theme& out);

/// Save tokens to `path` (through a temporary file renamed over it).
bool save(const std::filesystem::path& path, const Theme& theme);

/// Apply the Donkey dark theme. `scale` is the host display scale: it bakes
/// into sizes and, with the tokens' font scale, into the font scale. Call it
/// again when the display scale changes (the monospace font is loaded only
/// the first time). The overload without tokens re-applies the current ones,
/// so a display-scale change keeps the user's colours and font scale.
void apply(float scale);
void apply(float scale, const Theme& theme);

/// The tokens currently applied, and the display scale last passed to apply.
[[nodiscard]] Theme current();
[[nodiscard]] float current_scale();

}  // namespace donkey::ui::theme
