#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "components.h"
#include "donkey/debug/controller.h"
#include "donkey/debug/import_breakpoints.h"
#include "imgui.h"
#include "names.h"
#include "views.h"

namespace donkey::ui::views {

namespace {

using debug::DebugSnapshot;
using debug::SessionState;
using debug::StopReason;

constexpr ImGuiTableFlags kTableFlags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                        ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;

std::vector<std::string> split_arguments(const char* text) {
  std::vector<std::string> out;
  std::istringstream in(text);
  std::string word;
  while (in >> word) {
    out.push_back(word);
  }
  return out;
}

debug::DebugController& controller(UiState& state) {
  return state.ensure_debug_controller();
}

bool is_live(SessionState s) {
  return s == SessionState::Stopped || s == SessionState::Running;
}

void launch(const Document& document, UiState& state) {
  debug::LaunchConfig config;
  config.binary_path = document.loaded.image.path;
  config.arguments = split_arguments(state.debug_arguments);
  config.stop_at_entry = true;
  controller(state).launch(std::move(config));
}

void draw_launch_modal(const Document& document, UiState& state) {
  if (state.debug_confirm_launch) {
    ImGui::OpenPopup("Run program under debugger?");
    state.debug_confirm_launch = false;
  }
  ImGui::SetNextWindowSize(ImVec2(520.0f, 0.0f), ImGuiCond_Appearing);
  if (ImGui::BeginPopupModal("Run program under debugger?", nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::PushTextWrapPos(500.0f);
    ImGui::TextUnformatted(
        "Debugging executes the program on this computer with your permissions. Opening a file "
        "in Donkey never runs it; this does. Only continue for programs you trust or inside a "
        "disposable VM.");
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", document.loaded.image.path.c_str());
    ImGui::SetNextItemWidth(380.0f);
    ImGui::InputText("Arguments", state.debug_arguments, sizeof(state.debug_arguments));
    ImGui::Spacing();
    if (ImGui::Button("Run")) {
      launch(document, state);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }
}

void draw_controls(const Document& document, UiState& state, const DebugSnapshot& snap) {
  auto& ctl = controller(state);
  if (snap.busy) {
    ImGui::BeginDisabled();
  }
  if (!is_live(snap.state)) {
    const bool can = snap.capabilities.can_launch;
    if (!can) {
      ImGui::BeginDisabled();
    }
    if (ImGui::Button(state.debug_simulation ? "Launch simulation" : "Launch...")) {
      if (state.debug_simulation) {
        launch(document, state);
      } else {
        state.debug_confirm_launch = true;
      }
    }
    if (!can) {
      ImGui::EndDisabled();
    }
  } else {
    if (snap.state == SessionState::Stopped) {
      if (ImGui::Button("Continue")) {
        ctl.resume();
      }
      ImGui::SameLine();
      if (ImGui::Button("Step Into")) {
        ctl.step_into();
      }
      ImGui::SameLine();
      if (ImGui::Button("Step Over")) {
        ctl.step_over();
      }
      ImGui::SameLine();
      if (ImGui::Button("Step Out")) {
        ctl.step_out();
      }
    } else if (ImGui::Button("Pause")) {
      ctl.pause();
    }
    ImGui::SameLine();
    if (ImGui::Button("Terminate")) {
      ctl.terminate();
    }
    ImGui::SameLine();
    if (ImGui::Button("Detach")) {
      ctl.detach();
    }
  }
  if (snap.busy) {
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextDisabled("working...");
  }
}

void draw_breakpoints(const Document& document, UiState& state, const DebugSnapshot& snap) {
  if (ImGui::Button("Toggle breakpoint at selection") && state.selected_address != 0) {
    controller(state).toggle_breakpoint(state.selected_address);
  }
  ImGui::SetNextItemWidth(220.0f);
  const bool import_enter = ImGui::InputTextWithHint(
      "##bp_import", "import name (e.g. puts or kernel32!CreateFileW)", state.debug_import_name,
      sizeof(state.debug_import_name), ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SameLine();
  if (ImGui::Button("Break on import") || import_enter) {
    const auto resolved = debug::resolve_executable_import_addresses(
        document.loaded.image, document.analysis, state.debug_import_name);
    if (!resolved) {
      state.debug_import_status = resolved.diagnostic().code + ": " + resolved.diagnostic().message;
    } else {
      std::size_t added = 0;
      std::size_t already_set = 0;
      std::string addrs;
      for (const std::uint64_t addr : resolved.value()) {
        if (!addrs.empty()) {
          addrs += ", ";
        }
        addrs += components::format_address(addr);
        if (std::find(snap.breakpoints.begin(), snap.breakpoints.end(), addr) !=
            snap.breakpoints.end()) {
          ++already_set;
        } else {
          controller(state).toggle_breakpoint(addr);
          ++added;
        }
      }
      state.debug_import_status = "Added " + std::to_string(added) + " breakpoint(s), " +
                                  std::to_string(already_set) + " already set (" + addrs + ").";
    }
  }
  if (!state.debug_import_status.empty()) {
    ImGui::TextDisabled("%s", state.debug_import_status.c_str());
  }
  if (snap.breakpoints.empty()) {
    ImGui::TextDisabled("No breakpoints. Select an instruction and toggle one.");
    return;
  }
  const float rows = static_cast<float>(std::min<std::size_t>(snap.breakpoints.size(), 4) + 1);
  const float height = rows * ImGui::GetFrameHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;
  if (ImGui::BeginTable("##breakpoints", 3, kTableFlags, ImVec2(0.0f, height))) {
    ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthFixed, 140.0f);
    ImGui::TableSetupColumn("Symbol", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableHeadersRow();
    for (std::uint64_t address : snap.breakpoints) {
      ImGui::PushID(static_cast<int>(address & 0x7fffffff));
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      if (ImGui::Selectable(components::format_address(address).c_str(), false)) {
        state.navigate_to(address, &document);
      }
      ImGui::TableSetColumnIndex(1);
      const Symbol* symbol = document.loaded.image.symbol_at(address);
      std::string display_symbol = symbol != nullptr ? symbol->name : std::string();
      if (display_symbol.empty()) {
        for (const Function& fn : document.analysis.functions) {
          if (fn.address == address && !fn.name.empty()) {
            display_symbol = fn.name;
            break;
          }
        }
      }
      ImGui::TextDisabled("%s", display_symbol.c_str());
      ImGui::TableSetColumnIndex(2);
      if (ImGui::SmallButton("Remove")) {
        controller(state).toggle_breakpoint(address);
      }
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
}

void draw_memory(UiState& state, const DebugSnapshot& snap) {
  ImGui::SetNextItemWidth(180.0f);
  const bool enter = ImGui::InputTextWithHint(
      "##mem_address", "runtime address (hex)", state.debug_memory_address,
      sizeof(state.debug_memory_address), ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SameLine();
  if (ImGui::Button("Read 256 bytes") || enter) {
    controller(state).read_memory(std::strtoull(state.debug_memory_address, nullptr, 16), 256);
  }
  for (std::size_t row = 0; row < snap.memory.size(); row += 16) {
    char line[128];
    int used = std::snprintf(line, sizeof(line), "%016" PRIx64 "  ", snap.memory_address + row);
    for (std::size_t i = row; i < row + 16 && i < snap.memory.size(); ++i) {
      used += std::snprintf(line + used, sizeof(line) - static_cast<std::size_t>(used), "%02x ",
                            std::to_integer<unsigned>(snap.memory[i]));
    }
    ImGui::TextUnformatted(line);
  }
}

/// "Emulate from stop" (G27-T4b): enabled only while the target is stopped.
/// The click only sets a request Workspace forwards to the emulation
/// scheduler -- the capture and the run never touch this thread, and the
/// target is only read. The last from-stop run's outcome is shown here with
/// the core's diagnostics verbatim (including `emulation.address_space`
/// under a non-zero ASLR delta); the full outcome, registers and writes are
/// in the Decompiler's Emulate panel, which shares the run state.
void draw_emulate_from_stop(UiState& state, const DebugSnapshot& snap) {
  const bool stopped = snap.state == SessionState::Stopped;
  ImGui::BeginDisabled(!stopped);
  if (ImGui::Button("Emulate from stop")) {
    state.emulate_from_stop_requested = true;
  }
  ImGui::EndDisabled();
  ImGui::SameLine();
  if (!stopped) {
    ImGui::TextDisabled("Available while the target is stopped.");
  } else {
    ImGui::TextDisabled("Runs the stop's function from the stop's PC, over a copy.");
  }
  if (!state.emulate) {
    return;
  }
  struct Snapshot {
    bool running = false;
    bool from_stop = false;
    std::string error;
    std::string status;
    std::optional<IrEmulationOutcome> outcome;
    std::uint64_t static_pc = 0;
    std::uint64_t runtime_pc = 0;
    std::vector<std::string> refused_registers;
    bool runtime_space = false;
  };
  Snapshot last;
  {
    std::lock_guard<std::mutex> lock(state.emulate->mutex);
    last.running = state.emulate->running;
    last.from_stop = state.emulate->from_stop;
    last.error = state.emulate->error;
    last.status = state.emulate->status;
    last.outcome = state.emulate->outcome;
    last.static_pc = state.emulate->from_stop_static_pc;
    last.runtime_pc = state.emulate->from_stop_runtime_pc;
    last.refused_registers = state.emulate->from_stop_refused_registers;
    last.runtime_space = state.emulate->from_stop_runtime_space;
  }
  if (!last.from_stop) {
    return;
  }
  if (last.running) {
    ImGui::TextDisabled(
        "Emulating from the stop on a background thread (the target stays stopped and "
        "is only read); a newer run replaces this one.");
    return;
  }
  if (!last.error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextWrapped("%s", last.error.c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  } else if (last.outcome.has_value()) {
    const IrEmulationOutcome& outcome = *last.outcome;
    if (outcome.return_value.has_value()) {
      ImGui::TextColored(components::status_color("Complete"),
                         "From stop: returned %s in %zu steps",
                         components::format_address(*outcome.return_value).c_str(), outcome.steps);
    } else {
      ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
      ImGui::TextWrapped("From stop: stopped %s (%s) at %s, block %zu, statement %zu",
                         outcome.code.c_str(), outcome.message.c_str(),
                         components::format_address(outcome.source_address).c_str(), outcome.block,
                         outcome.statement);
      ImGui::PopStyleColor();
    }
  }
  ImGui::TextDisabled("Stop: static %s, runtime %s.",
                      components::format_address(last.static_pc).c_str(),
                      components::format_address(last.runtime_pc).c_str());
  if (last.runtime_space) {
    ImGui::TextDisabled("Ran in the runtime address space (non-zero ASLR delta).");
  }
  if (!last.refused_registers.empty()) {
    std::string refused;
    for (const std::string& name : last.refused_registers) {
      refused += (refused.empty() ? "" : ", ") + name;
    }
    ImGui::TextDisabled("Registers not preset from the stop: %s.", refused.c_str());
  }
}

}  // namespace

void debugger(const Document& document, UiState& state) {
  // Reading the snapshot is a copy under a short lock; nothing here waits for
  // the target.
  const DebugSnapshot snap = controller(state).snapshot();

  // Follow each new stop in the code views once.
  if (snap.state == SessionState::Stopped && snap.revision != state.debug_followed_revision &&
      !snap.busy) {
    state.debug_followed_revision = snap.revision;
    if (snap.static_pc != 0 && document.loaded.image.section_for_va(snap.static_pc) != nullptr) {
      state.navigate_to(snap.static_pc, &document);
    }
  }

  components::heading(state.debug_simulation ? "Debugger (simulation)" : "Debugger");
  ImGui::SameLine();
  components::badge(
      debug::session_state_name(snap.state),
      components::status_color(snap.state == SessionState::Stopped   ? "Complete"
                               : snap.state == SessionState::Running ? "Partial"
                                                                     : "Unsupported"));

  static const bool native_available =
      debug::create_debug_adapter(false)->capabilities().can_launch;
  ImGui::PushTextWrapPos(0.0f);
  if (state.debug_simulation) {
    ImGui::TextDisabled(
        "Simulation adapter: registers, memory and the call stack are synthetic and do not "
        "come from the loaded binary.");
  } else if (!native_available) {
    ImGui::TextDisabled(
        "Native debugging is not implemented on this host (it is available on Linux x86-64/"
        "AArch64 and Windows x64). You can explore the controls with the simulation adapter.");
  }
  ImGui::PopTextWrapPos();
  if (!is_live(snap.state) && !snap.busy) {
    bool simulation = state.debug_simulation;
    if (ImGui::Checkbox("Use simulation adapter", &simulation)) {
      state.debug_simulation = simulation;
      state.reset_debug_controller();
      return;
    }
  }

  draw_controls(document, state, snap);
  draw_launch_modal(document, state);

  if (snap.stop.reason != StopReason::None) {
    ImGui::Text("%s at %s", debug::stop_reason_name(snap.stop.reason),
                components::format_address(snap.stop.address).c_str());
    if (snap.static_pc != 0) {
      ImGui::SameLine();
      ImGui::TextDisabled("(static %s)", components::format_address(snap.static_pc).c_str());
    }
    if (!snap.stop.description.empty()) {
      ImGui::SameLine();
      ImGui::TextDisabled("- %s", snap.stop.description.c_str());
    }
  }
  if (!snap.message.empty()) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextColored(components::status_color("Unsupported"), "%s", snap.message.c_str());
    ImGui::PopTextWrapPos();
  }

  ImGui::Separator();
  draw_emulate_from_stop(state, snap);
  ImGui::Separator();
  draw_breakpoints(document, state, snap);
  ImGui::Separator();

  if (ImGui::BeginTabBar("##debug_tabs")) {
    if (ImGui::BeginTabItem("Registers")) {
      if (snap.registers.empty()) {
        ImGui::TextDisabled("Registers are available while the target is stopped.");
      } else if (ImGui::BeginTable("##registers", 2, kTableFlags, ImVec2(0.0f, 220.0f))) {
        ImGui::TableSetupColumn("Register", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        for (const auto& reg : snap.registers) {
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0);
          ImGui::TextUnformatted(reg.name.c_str());
          ImGui::TableSetColumnIndex(1);
          ImGui::Text("0x%016" PRIx64, reg.value);
        }
        ImGui::EndTable();
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Call Stack")) {
      if (snap.frames.empty()) {
        ImGui::TextDisabled("The call stack is available while the target is stopped.");
      } else if (ImGui::BeginTable("##frames", 5, kTableFlags, ImVec2(0.0f, 220.0f))) {
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 30.0f);
        ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("Runtime", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("Static", ImGuiTableColumnFlags_WidthFixed, 140.0f);
        ImGui::TableSetupColumn("Module", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        for (const auto& frame : snap.frames) {
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0);
          ImGui::Text("%u", frame.index);
          ImGui::TableSetColumnIndex(1);
          ImGui::PushID(static_cast<int>(frame.index));
          const std::string name =
              frame.function_name.empty() ? std::string("?") : readable_name(frame.function_name);
          const bool clicked =
              ImGui::Selectable(name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
          if (ImGui::IsItemHovered() && !frame.function_name.empty() &&
              name != frame.function_name) {
            ImGui::SetTooltip("%s", frame.function_name.c_str());
          }
          if (clicked && document.loaded.image.section_for_va(frame.static_address) != nullptr) {
            state.navigate_to(frame.static_address, &document);
          }
          ImGui::PopID();
          ImGui::TableSetColumnIndex(2);
          ImGui::TextUnformatted(components::format_address(frame.instruction_pointer).c_str());
          ImGui::TableSetColumnIndex(3);
          ImGui::TextUnformatted(components::format_address(frame.static_address).c_str());
          ImGui::TableSetColumnIndex(4);
          ImGui::TextDisabled("%s", frame.module_name.c_str());
        }
        ImGui::EndTable();
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Threads")) {
      for (const auto& thread : snap.threads) {
        ImGui::BulletText("%" PRIu64 "  %s%s", thread.id, thread.name.c_str(),
                          thread.is_current ? "  [current]" : "");
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Modules")) {
      for (const auto& module : snap.modules) {
        ImGui::BulletText("%s  %s  (%s)", components::format_address(module.base_address).c_str(),
                          module.name.c_str(), module.path.c_str());
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Memory")) {
      draw_memory(state, snap);
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }
}

}  // namespace donkey::ui::views
