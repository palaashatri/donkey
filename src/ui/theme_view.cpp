// The Theme window (G17): edits the existing theme tokens (theme.h) through
// the shared components. Changes apply live; the caller persists them when
// an edit ends (or on Reset), through the configuration directory's
// theme.ini, so a drag does not rewrite the file every frame.

#include <functional>

#include "components.h"
#include "imgui.h"
#include "theme.h"
#include "workspace.h"

namespace donkey::ui {

void draw_theme_editor(ThemeEditorState& state,
                       const std::function<void(const theme::Theme&, bool)>& on_change) {
  if (!state.open) {
    return;
  }
  ImGui::SetNextWindowSize(ImVec2(420.0f, 0.0f), ImGuiCond_FirstUseEver);
  if (!ImGui::Begin("Theme", &state.open, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::End();
    return;
  }
  components::heading("Theme", "changes apply immediately");

  theme::Theme candidate = state.theme;
  bool changed = false;
  bool persist = false;
  // A field counts as a change for live application; finishing its edit
  // (releasing a slider, closing a colour picker) is when the caller saves.
  const auto field = [&](bool field_changed) {
    changed = changed || field_changed;
    persist = persist || ImGui::IsItemDeactivatedAfterEdit();
  };
  field(components::color_field("Accent", candidate.accent));
  field(components::color_field("Accent dim", candidate.accent_dim));
  field(components::color_field("Window background", candidate.surface));
  field(components::color_field("Surface", candidate.surface_alt));
  field(components::color_field("Surface highlight", candidate.surface_hi));
  field(components::color_field("Text", candidate.text));
  field(components::color_field("Dim text", candidate.text_dim));
  field(components::float_field("Font scale", candidate.font_scale, 0.5f, 2.0f));

  ImGui::Separator();
  if (components::toolbar_button("Reset to defaults",
                                 "Restore the built-in dark theme colours and font scale")) {
    candidate = theme::defaults();
    changed = true;
    persist = true;
  }
  if (!state.status.empty()) {
    ImGui::TextDisabled("%s", state.status.c_str());
  }

  if (changed && on_change) {
    on_change(candidate, persist);
  }
  ImGui::End();
}

}  // namespace donkey::ui
