#include "theme.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

#include "imgui.h"

namespace donkey::ui::theme {
namespace {

// Monospace faces are loaded from the host at runtime (never redistributed) so
// addresses and hex columns line up. Everything degrades to the built-in font.
bool load_monospace_font() {
  static const char* const kCandidates[] = {
      "/System/Library/Fonts/SFNSMono.ttf",
      "/System/Library/Fonts/Menlo.ttc",
      "/Library/Fonts/Menlo.ttc",
      "C:\\Windows\\Fonts\\CascadiaMono.ttf",
      "C:\\Windows\\Fonts\\consola.ttf",
      "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
      "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
      "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono.ttf",
      "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
      "/usr/share/fonts/truetype/noto/NotoSansMono-Regular.ttf",
      "/usr/local/share/fonts/dejavu/DejaVuSansMono.ttf",
  };
  ImGuiIO& io = ImGui::GetIO();
  for (const char* path : kCandidates) {
    // ImGui asserts on a missing file in debug builds, so probe first.
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
      continue;
    }
    ImFont* font = io.Fonts->AddFontFromFileTTF(path, 15.0f);
    if (font != nullptr) {
      std::fprintf(stderr, "donkey: ui font %s\n", path);
      return true;
    }
  }
  std::fprintf(stderr, "donkey: ui font built-in fallback\n");
  io.Fonts->AddFontDefault();
  return false;
}

struct CurrentTheme {
  Theme tokens;
  float scale = 1.0f;
};

CurrentTheme& current_theme() {
  static CurrentTheme theme;
  return theme;
}

void apply_style(float scale, const Theme& tokens) {
  ImGuiStyle& style = ImGui::GetStyle();
  // Start from defaults so re-applying at a new display scale does not
  // compound the previous scale.
  style = ImGuiStyle();
  ImGui::StyleColorsDark(&style);
  static bool font_loaded = false;
  if (!font_loaded) {
    load_monospace_font();
    font_loaded = true;
  }

  const ImVec4 accent = tokens.accent;
  const ImVec4 accent_dim = tokens.accent_dim;
  const ImVec4 surface = tokens.surface;
  const ImVec4 surface_alt = tokens.surface_alt;
  const ImVec4 surface_hi = tokens.surface_hi;
  const ImVec4 text = tokens.text;
  const ImVec4 text_dim = tokens.text_dim;

  style.Colors[ImGuiCol_Text] = text;
  style.Colors[ImGuiCol_TextDisabled] = text_dim;
  style.Colors[ImGuiCol_WindowBg] = surface;
  style.Colors[ImGuiCol_ChildBg] = surface;
  style.Colors[ImGuiCol_PopupBg] = surface_alt;
  style.Colors[ImGuiCol_Border] = ImVec4(0.22f, 0.24f, 0.28f, 0.70f);
  style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  style.Colors[ImGuiCol_FrameBg] = surface_alt;
  style.Colors[ImGuiCol_FrameBgHovered] = surface_hi;
  style.Colors[ImGuiCol_FrameBgActive] = surface_hi;
  style.Colors[ImGuiCol_TitleBg] = surface;
  style.Colors[ImGuiCol_TitleBgActive] = surface_alt;
  style.Colors[ImGuiCol_TitleBgCollapsed] = surface;
  style.Colors[ImGuiCol_MenuBarBg] = surface_alt;
  style.Colors[ImGuiCol_ScrollbarBg] = surface;
  style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.28f, 0.30f, 0.34f, 1.0f);
  style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.34f, 0.37f, 0.42f, 1.0f);
  style.Colors[ImGuiCol_ScrollbarGrabActive] = accent_dim;
  style.Colors[ImGuiCol_CheckMark] = accent;
  style.Colors[ImGuiCol_SliderGrab] = accent_dim;
  style.Colors[ImGuiCol_SliderGrabActive] = accent;
  style.Colors[ImGuiCol_Button] = surface_hi;
  style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.32f, 0.42f, 1.0f);
  style.Colors[ImGuiCol_ButtonActive] = accent_dim;
  style.Colors[ImGuiCol_Header] = ImVec4(0.20f, 0.27f, 0.38f, 1.0f);
  style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.24f, 0.33f, 0.47f, 1.0f);
  style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.27f, 0.38f, 0.55f, 1.0f);
  style.Colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.24f, 0.28f, 0.80f);
  style.Colors[ImGuiCol_SeparatorHovered] = accent_dim;
  style.Colors[ImGuiCol_SeparatorActive] = accent;
  style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.30f, 0.34f, 0.40f, 0.60f);
  style.Colors[ImGuiCol_ResizeGripHovered] = accent_dim;
  style.Colors[ImGuiCol_ResizeGripActive] = accent;
  style.Colors[ImGuiCol_Tab] = surface_alt;
  style.Colors[ImGuiCol_TabHovered] = ImVec4(0.26f, 0.34f, 0.46f, 1.0f);
  style.Colors[ImGuiCol_TabSelected] = ImVec4(0.20f, 0.28f, 0.40f, 1.0f);
  style.Colors[ImGuiCol_TabDimmed] = surface_alt;
  style.Colors[ImGuiCol_TabDimmedSelected] = surface_hi;
  style.Colors[ImGuiCol_TableHeaderBg] = surface_alt;
  style.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.22f, 0.24f, 0.28f, 0.90f);
  style.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.18f, 0.20f, 0.23f, 0.70f);
  style.Colors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  style.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.02f);
  style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(accent.x, accent.y, accent.z, 0.35f);
  style.Colors[ImGuiCol_NavCursor] = accent;

  style.WindowRounding = 4.0f;
  style.ChildRounding = 3.0f;
  style.FrameRounding = 3.0f;
  style.PopupRounding = 4.0f;
  style.ScrollbarRounding = 6.0f;
  style.GrabRounding = 3.0f;
  style.TabRounding = 4.0f;
  style.WindowBorderSize = 1.0f;
  style.FrameBorderSize = 0.0f;
  style.WindowPadding = ImVec2(10.0f, 8.0f);
  style.FramePadding = ImVec2(7.0f, 4.0f);
  style.ItemSpacing = ImVec2(8.0f, 6.0f);
  style.ScrollbarSize = 12.0f;

  style.ScaleAllSizes(scale);
  // The user's font scale multiplies the display scale; layout sizes above
  // follow the display scale only.
  style.FontScaleDpi = scale * tokens.font_scale;
}

std::string trim(const std::string& text) {
  const std::size_t first = text.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) {
    return {};
  }
  const std::size_t last = text.find_last_not_of(" \t\r\n");
  return text.substr(first, last - first + 1);
}

/// Parse exactly `count` floats covering the whole string.
bool parse_floats(const std::string& text, float* values, std::size_t count) {
  const char* cursor = text.c_str();
  for (std::size_t i = 0; i < count; ++i) {
    char* end = nullptr;
    const float value = std::strtof(cursor, &end);
    if (end == cursor || !std::isfinite(value)) {
      return false;
    }
    values[i] = value;
    cursor = end;
    while (*cursor == ' ' || *cursor == '\t') {
      ++cursor;
    }
  }
  return *cursor == '\0';
}

bool parse_color(Theme& theme, const std::string& key, const std::string& value) {
  ImVec4* target = nullptr;
  if (key == "accent") {
    target = &theme.accent;
  } else if (key == "accent_dim") {
    target = &theme.accent_dim;
  } else if (key == "surface") {
    target = &theme.surface;
  } else if (key == "surface_alt") {
    target = &theme.surface_alt;
  } else if (key == "surface_hi") {
    target = &theme.surface_hi;
  } else if (key == "text") {
    target = &theme.text;
  } else if (key == "text_dim") {
    target = &theme.text_dim;
  } else {
    return false;
  }
  float channels[4] = {};
  if (!parse_floats(value, channels, 4)) {
    return false;
  }
  *target = ImVec4(channels[0], channels[1], channels[2], channels[3]);
  return true;
}

void write_color(std::ofstream& out, const char* key, const ImVec4& color) {
  out << key << '=' << color.x << ' ' << color.y << ' ' << color.z << ' ' << color.w << '\n';
}

}  // namespace

Theme defaults() {
  return Theme{};
}

void clamp(Theme& theme) {
  const auto clamp_color = [](ImVec4& color) {
    color.x = std::clamp(color.x, 0.0f, 1.0f);
    color.y = std::clamp(color.y, 0.0f, 1.0f);
    color.z = std::clamp(color.z, 0.0f, 1.0f);
    color.w = std::clamp(color.w, 0.0f, 1.0f);
  };
  clamp_color(theme.accent);
  clamp_color(theme.accent_dim);
  clamp_color(theme.surface);
  clamp_color(theme.surface_alt);
  clamp_color(theme.surface_hi);
  clamp_color(theme.text);
  clamp_color(theme.text_dim);
  theme.font_scale = std::clamp(theme.font_scale, 0.5f, 2.0f);
}

bool load(const std::filesystem::path& path, Theme& out) {
  out = defaults();
  std::ifstream in(path);
  if (!in) {
    return false;
  }
  std::string line;
  while (std::getline(in, line)) {
    const std::string text = trim(line);
    if (text.empty() || text.front() == '#') {
      continue;
    }
    const std::size_t equals = text.find('=');
    if (equals == std::string::npos) {
      continue;
    }
    const std::string key = trim(text.substr(0, equals));
    const std::string value = trim(text.substr(equals + 1));
    if (key == "font_scale") {
      float scale = 0.0f;
      if (parse_floats(value, &scale, 1)) {
        out.font_scale = scale;
      }
      continue;
    }
    (void)parse_color(out, key, value);
  }
  clamp(out);
  return true;
}

bool save(const std::filesystem::path& path, const Theme& theme_in) {
  if (path.empty()) {
    return false;
  }
  Theme theme = theme_in;
  clamp(theme);
  std::filesystem::path temporary = path;
  temporary += ".tmp";
  {
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) {
      return false;
    }
    out << "# Donkey theme tokens (G17); edited in the Theme window.\n";
    out.precision(6);
    write_color(out, "accent", theme.accent);
    write_color(out, "accent_dim", theme.accent_dim);
    write_color(out, "surface", theme.surface);
    write_color(out, "surface_alt", theme.surface_alt);
    write_color(out, "surface_hi", theme.surface_hi);
    write_color(out, "text", theme.text);
    write_color(out, "text_dim", theme.text_dim);
    out << "font_scale=" << theme.font_scale << '\n';
    out.flush();
    if (!out) {
      std::error_code ec;
      std::filesystem::remove(temporary, ec);
      return false;
    }
  }
  std::error_code ec;
  std::filesystem::rename(temporary, path, ec);
  if (ec) {
    // Some platforms will not rename over an existing file; replace it.
    std::filesystem::remove(path, ec);
    ec.clear();
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
      std::error_code ignored;
      std::filesystem::remove(temporary, ignored);
      return false;
    }
  }
  return true;
}

void apply(float scale) {
  CurrentTheme& current_theme_ref = current_theme();
  const float display_scale = scale > 0.0f ? scale : 1.0f;
  current_theme_ref.scale = display_scale;
  apply_style(display_scale, current_theme_ref.tokens);
}

void apply(float scale, const Theme& theme) {
  CurrentTheme& current_theme_ref = current_theme();
  current_theme_ref.tokens = theme;
  clamp(current_theme_ref.tokens);
  const float display_scale = scale > 0.0f ? scale : 1.0f;
  current_theme_ref.scale = display_scale;
  apply_style(display_scale, current_theme_ref.tokens);
}

Theme current() {
  return current_theme().tokens;
}

float current_scale() {
  return current_theme().scale;
}

}  // namespace donkey::ui::theme
