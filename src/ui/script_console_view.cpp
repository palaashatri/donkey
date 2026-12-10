#include <string>
#include <utility>

#include "components.h"
#include "imgui.h"
#include "views.h"

namespace donkey::ui::views {

void script_console(UiState& state) {
  components::heading("Script console");
  ImGui::PushTextWrapPos(0.0f);
  ImGui::TextDisabled(
      "One JSON-RPC request per line (docs/RPC.md), run off the UI thread against the live "
      "session. There is no embedded interpreter; external Python uses the same protocol "
      "through donkey-cli serve.");
  ImGui::PopTextWrapPos();

  const std::shared_ptr<ScriptRunner> runner = state.script_runner;
  if (!runner) {
    ImGui::TextDisabled("The script runner is not available.");
    return;
  }

  ImGui::SetNextItemWidth(460.0f);
  const bool line_submitted = ImGui::InputTextWithHint(
      "##script_line", "request: {\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"hello\"}",
      state.script_line_input, sizeof(state.script_line_input),
      ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SameLine();
  if ((line_submitted || components::toolbar_button("Run")) && state.script_line_input[0] != '\0') {
    runner->submit_line(std::string(state.script_line_input));
    state.script_line_input[0] = '\0';
  }

  ImGui::SetNextItemWidth(460.0f);
  ImGui::InputTextWithHint("##script_file", "script file (one request per line)",
                           state.script_file_input, sizeof(state.script_file_input));
  ImGui::SameLine();
  if (components::toolbar_button("Run file") && state.script_file_input[0] != '\0') {
    runner->submit_file(std::string(state.script_file_input));
  }
  ImGui::SameLine();
  const bool running = runner->running();
  if (!running) {
    ImGui::BeginDisabled();
  }
  const bool stop = components::toolbar_button("Stop", "Cancel the running script");
  if (!running) {
    ImGui::EndDisabled();
  }
  if (stop) {
    runner->stop();
  }
  ImGui::SameLine();
  if (components::toolbar_button("Clear", "Clear the console output")) {
    runner->clear_output();
  }
  ImGui::SameLine();
  components::badge(running ? "Running" : "Idle",
                    components::status_color(running ? "Partial" : "Complete"));

  const std::uint64_t version = runner->output_version();
  const bool changed = version != state.script_output_version;
  if (changed) {
    state.script_output_cache = runner->output();
    state.script_output_version = version;
  }
  if (ImGui::BeginChild("##script_output", ImVec2(0.0f, 0.0f), true)) {
    for (const std::string& line : state.script_output_cache) {
      ImGui::TextUnformatted(line.c_str());
    }
    // Follow new output to the bottom, but only on the frame it arrives:
    // a reader's own scroll position stands otherwise.
    if (changed && ImGui::GetScrollMaxY() > 0.0f) {
      ImGui::SetScrollHereY(1.0f);
    }
  }
  ImGui::EndChild();
}

}  // namespace donkey::ui::views
