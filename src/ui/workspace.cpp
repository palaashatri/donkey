#include "workspace.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <optional>

#include "components.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "theme.h"
#include "views.h"

namespace donkey::ui {
namespace {

std::string menu_shortcut(const KeyChord& chord) {
#if defined(__APPLE__)
  return shortcut_label(chord, true);
#else
  return shortcut_label(chord, false);
#endif
}

constexpr const char* kSectionsWindow = "Sections";
constexpr const char* kFunctionsWindow = "Functions";
constexpr const char* kDisassemblyWindow = "Disassembly";
constexpr const char* kDecompilerWindow = "Decompiler";
constexpr const char* kGraphWindow = "Graph";
constexpr const char* kHexWindow = "Hex";
constexpr const char* kStringsWindow = "Strings";
constexpr const char* kXrefsWindow = "Xrefs";
constexpr const char* kBookmarksWindow = "Bookmarks";
constexpr const char* kDataWindow = "Data";
constexpr const char* kDebuggerWindow = "Debugger";
constexpr const char* kOverviewWindow = "Overview";
constexpr const char* kDiagnosticsWindow = "Diagnostics";
constexpr const char* kClassesWindow = "Classes";
constexpr const char* kTypesWindow = "Types";
constexpr const char* kSearchWindow = "Search";
constexpr const char* kDiffWindow = "Diff";
constexpr const char* kScriptConsoleWindow = "Script Console";
constexpr const char* kSymbolsWindow = "Symbols";
constexpr const char* kXrefGraphWindow = "Xref Graph";
constexpr const char* kCommandPalette = "Command Palette";

ImGuiWindowFlags panel_flags() {
  return ImGuiWindowFlags_NoCollapse;
}

ImGuiKey to_imgui_key(KeyCode code) noexcept {
  switch (code) {
    case KeyCode::A:
      return ImGuiKey_A;
    case KeyCode::B:
      return ImGuiKey_B;
    case KeyCode::C:
      return ImGuiKey_C;
    case KeyCode::D:
      return ImGuiKey_D;
    case KeyCode::E:
      return ImGuiKey_E;
    case KeyCode::F:
      return ImGuiKey_F;
    case KeyCode::G:
      return ImGuiKey_G;
    case KeyCode::H:
      return ImGuiKey_H;
    case KeyCode::I:
      return ImGuiKey_I;
    case KeyCode::J:
      return ImGuiKey_J;
    case KeyCode::K:
      return ImGuiKey_K;
    case KeyCode::L:
      return ImGuiKey_L;
    case KeyCode::M:
      return ImGuiKey_M;
    case KeyCode::N:
      return ImGuiKey_N;
    case KeyCode::O:
      return ImGuiKey_O;
    case KeyCode::P:
      return ImGuiKey_P;
    case KeyCode::Q:
      return ImGuiKey_Q;
    case KeyCode::R:
      return ImGuiKey_R;
    case KeyCode::S:
      return ImGuiKey_S;
    case KeyCode::T:
      return ImGuiKey_T;
    case KeyCode::U:
      return ImGuiKey_U;
    case KeyCode::V:
      return ImGuiKey_V;
    case KeyCode::W:
      return ImGuiKey_W;
    case KeyCode::X:
      return ImGuiKey_X;
    case KeyCode::Y:
      return ImGuiKey_Y;
    case KeyCode::Z:
      return ImGuiKey_Z;
    case KeyCode::F1:
      return ImGuiKey_F1;
    case KeyCode::F2:
      return ImGuiKey_F2;
    case KeyCode::F3:
      return ImGuiKey_F3;
    case KeyCode::F4:
      return ImGuiKey_F4;
    case KeyCode::F5:
      return ImGuiKey_F5;
    case KeyCode::F6:
      return ImGuiKey_F6;
    case KeyCode::F7:
      return ImGuiKey_F7;
    case KeyCode::F8:
      return ImGuiKey_F8;
    case KeyCode::F9:
      return ImGuiKey_F9;
    case KeyCode::F10:
      return ImGuiKey_F10;
    case KeyCode::F11:
      return ImGuiKey_F11;
    case KeyCode::F12:
      return ImGuiKey_F12;
    case KeyCode::Semicolon:
      return ImGuiKey_Semicolon;
    case KeyCode::Space:
      return ImGuiKey_Space;
    case KeyCode::Escape:
      return ImGuiKey_Escape;
    case KeyCode::Tab:
      return ImGuiKey_Tab;
    case KeyCode::Left:
      return ImGuiKey_LeftArrow;
    case KeyCode::Right:
      return ImGuiKey_RightArrow;
    case KeyCode::Up:
      return ImGuiKey_UpArrow;
    case KeyCode::Down:
      return ImGuiKey_DownArrow;
    case KeyCode::None:
      return ImGuiKey_None;
  }
  return ImGuiKey_None;
}

bool chord_pressed(const KeyChord& chord, bool allow_repeat = false) {
  const ImGuiKey key = to_imgui_key(chord.key);
  if (key == ImGuiKey_None) {
    return false;
  }
  const ImGuiIO& io = ImGui::GetIO();
  const bool shortcut = (io.KeyMods & ImGuiMod_Shortcut) != 0;
  if (shortcut != chord.shortcut || io.KeyAlt != chord.alt || io.KeyShift != chord.shift) {
    return false;
  }
  return ImGui::IsKeyPressed(key, allow_repeat);
}

/// The code view a UI script names ("disassembly", "hex", "decompiler", "graph").
bool synchronised_view_from_name(const std::string& name, SynchronisedView& view) {
  std::string lower_name;
  for (const char c : name) {
    lower_name.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  if (lower_name == "disassembly" || lower_name == "disasm") {
    view = SynchronisedView::Disassembly;
  } else if (lower_name == "hex") {
    view = SynchronisedView::Hex;
  } else if (lower_name == "decompiler" || lower_name == "pseudocode") {
    view = SynchronisedView::Decompiler;
  } else if (lower_name == "graph" || lower_name == "cfg") {
    view = SynchronisedView::Graph;
  } else {
    return false;
  }
  return true;
}

}  // namespace

Workspace::Workspace(Session& session)
    : session_(session),
      pending_ui_actions_(std::make_shared<rpc::PendingUiActions>()),
      rpc_backend_(std::make_unique<LiveRpcBackend>(
          session, pending_ui_actions_, [this]() { return state_.existing_debug_controller(); })) {
  state_.script_runner = std::make_shared<ScriptRunner>(*rpc_backend_);
}

Workspace::~Workspace() {
  // The runner is stopped and destroyed while the backend and session it
  // references are still alive: ~ScriptRunner joins its worker before the
  // backend goes away.
  stop_script_runner();
  state_.script_runner.reset();
  rpc_backend_.reset();
}

void Workspace::stop_script_runner() {
  if (state_.script_runner) {
    state_.script_runner->stop();
  }
}

bool Workspace::has_background_activity() const {
  if (state_.async_decompile) {
    if (state_.async_decompile->scheduler.queued() != 0 ||
        state_.async_decompile->scheduler.running() != 0) {
      return true;
    }
    if (show_decompiler_ && state_.pseudocode_in_progress) {
      std::lock_guard<std::mutex> lock(state_.async_decompile->mutex);
      if (state_.async_decompile->ready) {
        return true;
      }
    }
  }
  if (state_.search) {
    std::lock_guard<std::mutex> lock(state_.search->mutex);
    if (state_.search->running) {
      return true;
    }
  }
  if (state_.diff) {
    std::lock_guard<std::mutex> lock(state_.diff->mutex);
    if (state_.diff->running) {
      return true;
    }
  }
  if (state_.emulate) {
    std::lock_guard<std::mutex> lock(state_.emulate->mutex);
    if (state_.emulate->running) {
      return true;
    }
  }
  if (state_.script_runner && state_.script_runner->running()) {
    return true;
  }
  if (pending_ui_actions_ && pending_ui_actions_->size() != 0) {
    return true;
  }
  if (state_.patch_export) {
    std::lock_guard<std::mutex> lock(state_.patch_export->mutex);
    if (!state_.patch_export->done) {
      return true;
    }
  }
  if (const auto controller = state_.existing_debug_controller();
      controller && controller->active()) {
    return true;
  }
  return false;
}

void Workspace::drain_pending_ui_actions() {
  if (!pending_ui_actions_) {
    return;
  }
  for (const rpc::PendingUiAction& action : pending_ui_actions_->drain()) {
    switch (action.kind) {
      case rpc::PendingUiAction::Kind::Navigate:
        state_.navigate_to(action.address, session_.document().get());
        break;
      case rpc::PendingUiAction::Kind::Back:
        state_.nav_back(session_.document().get());
        break;
      case rpc::PendingUiAction::Kind::Forward:
        state_.nav_forward(session_.document().get());
        break;
      case rpc::PendingUiAction::Kind::DebugLaunchConsent: {
        // The one path to a launch: the modal the debugger panel already
        // owns. Prefill its argument field, show the panel, raise the modal.
        std::string joined;
        for (const std::string& argument : action.arguments) {
          if (!joined.empty()) {
            joined += " ";
          }
          joined += argument;
        }
        std::snprintf(state_.debug_arguments, sizeof(state_.debug_arguments), "%s", joined.c_str());
        show_debugger_ = true;
        state_.debug_confirm_launch = true;
        break;
      }
      case rpc::PendingUiAction::Kind::DebugCommand: {
        // Enqueue-only controller calls, made here on the render thread;
        // the controller's own worker runs the adapter work.
        debug::DebugController& controller = state_.ensure_debug_controller();
        if (action.debug_command == "continue") {
          controller.resume();
        } else if (action.debug_command == "step_into") {
          controller.step_into();
        } else if (action.debug_command == "step_over") {
          controller.step_over();
        } else if (action.debug_command == "step_out") {
          controller.step_out();
        } else if (action.debug_command == "pause") {
          controller.pause();
        } else if (action.debug_command == "terminate") {
          controller.terminate();
        } else if (action.debug_command == "detach") {
          controller.detach();
        } else if (action.debug_command == "breakpoint") {
          controller.toggle_breakpoint(action.address);
        } else if (action.debug_command == "read_memory") {
          controller.read_memory(action.address, static_cast<std::size_t>(action.size));
        }
        break;
      }
    }
  }
}

void Workspace::focus_address(std::uint64_t address, const std::string& section) {
  state_.selected_address = address;
  state_.selected_section = section;
}

bool Workspace::view_followed(const std::string& view, std::uint64_t& address) const {
  SynchronisedView synchronised = SynchronisedView::None;
  if (!synchronised_view_from_name(view, synchronised)) {
    return false;
  }
  address = state_.followed(synchronised);
  return true;
}

void Workspace::select_in_view(const std::string& view, std::uint64_t address) {
  SynchronisedView synchronised = SynchronisedView::None;
  if (address == 0 || !synchronised_view_from_name(view, synchronised)) {
    return;
  }
  state_.navigate_to(address, session_.document().get());
}

void Workspace::draw(bool& quit) {
  drain_pending_ui_actions();
  draw_menu_bar(quit);

  if (state_.function_edit_requested) {
    state_.function_edit_requested = false;
    session_.set_function_edit(state_.function_edit_address, state_.function_edit_action);
  }
  if (state_.emulate_store_comment_requested) {
    state_.emulate_store_comment_requested = false;
    store_emulate_comment();
  }
  if (state_.emulate_store_data_requested) {
    state_.emulate_store_data_requested = false;
    store_emulate_data();
  }
  if (state_.emulate_from_stop_requested) {
    state_.emulate_from_stop_requested = false;
    run_emulate_from_stop();
  }
  // A boundary edit made while the worker was busy runs once it is free.
  if (!session_.busy() && session_.reanalysis_pending()) {
    session_.reanalyze();
  }

  ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  ImGui::SetNextWindowViewport(viewport->ID);
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
                                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                 ImGuiWindowFlags_NoNavFocus;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::Begin("##donkey_root", nullptr, flags);
  ImGui::PopStyleVar(3);

  // The dockspace ID must be resolved inside this window: DockBuilder and
  // DockSpace look it up in different ID stacks otherwise and the layout
  // silently never applies.
  const ImGuiID dockspace_id = ImGui::GetID("DonkeyDockspace");
  if (!layout_initialized_) {
    build_default_layout(dockspace_id);
    layout_initialized_ = true;
  }
  ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
  ImGui::End();

  draw_panels();

  if (!ImGui::GetIO().WantTextInput) {
    const bool cmd_or_ctrl = (ImGui::GetIO().KeyMods & ImGuiMod_Shortcut) != 0;
    const bool alt = ImGui::GetIO().KeyAlt;
    const bool shift = ImGui::GetIO().KeyShift;
    const auto pressed = [&](KeyAction action, bool repeat = false) {
      return chord_pressed(keymap_.chord(action), repeat);
    };

    if (chord_pressed(kOpenFileChord, false) && open_file_handler_ != nullptr) {
      open_file_handler_();
    } else if (chord_pressed(kSaveProjectChord, false) && session_.has_project() &&
               !session_.busy()) {
      session_.save_project(session_.project_path());
    } else if (chord_pressed(kQuitChord, false)) {
      quit = true;
    } else if (pressed(KeyAction::Redo, true)) {
      session_.redo();
    } else if (pressed(KeyAction::Undo, true)) {
      session_.undo();
    } else if (pressed(KeyAction::ToggleBookmark, false)) {
      if (state_.selected_address != 0) {
        session_.toggle_bookmark(state_.selected_address);
      }
    } else if (pressed(KeyAction::CommandPalette, false)) {
      // Ctrl/Cmd+Shift+P: the command palette (G17-T1).
      palette_request_ = true;
    } else if (pressed(KeyAction::NavigateBack, true)) {
      state_.nav_back(session_.document().get());
    } else if (pressed(KeyAction::NavigateForward, true)) {
      state_.nav_forward(session_.document().get());
    } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      if (session_.busy()) {
        session_.cancel();
      } else if (!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId) && session_.document()) {
        state_.nav_back(session_.document().get());
      }
    } else if ((pressed(KeyAction::GoTo, false) ||
                (cmd_or_ctrl && !alt && !shift && ImGui::IsKeyPressed(ImGuiKey_G, false))) &&
               session_.document()) {
      // G / Ctrl+G: go to an address or name (keyboard-only navigation).
      goto_popup_ = true;
    } else if (pressed(KeyAction::Rename, false) && state_.selected_address != 0 &&
               session_.document()) {
      open_annotation_editor(AnnotationKind::Rename, state_.selected_address);
    } else if (pressed(KeyAction::Comment, false) && state_.selected_address != 0 &&
               session_.document()) {
      open_annotation_editor(AnnotationKind::Comment, state_.selected_address);
    } else if (pressed(KeyAction::MakeCode, false) && state_.selected_address != 0 &&
               session_.document()) {
      session_.set_annotation(AnnotationKind::CodeStart, state_.selected_address, "code");
    } else if (pressed(KeyAction::EditDataRange, false) && state_.selected_address != 0 &&
               session_.document()) {
      open_annotation_editor(AnnotationKind::DataRange, state_.selected_address);
    } else if (pressed(KeyAction::MakeData, false) && state_.selected_address != 0 &&
               session_.document()) {
      session_.set_annotation(AnnotationKind::DataRange, state_.selected_address, "1:1");
    } else if (pressed(KeyAction::DefineString, false) && state_.selected_address != 0 &&
               session_.document()) {
      session_.define_string(state_.selected_address);
    } else if (pressed(KeyAction::DefineString16, false) && state_.selected_address != 0 &&
               session_.document()) {
      session_.define_string16(state_.selected_address);
    } else if (pressed(KeyAction::Undefine, false) && state_.selected_address != 0 &&
               session_.document()) {
      session_.undefine(state_.selected_address);
    } else if (pressed(KeyAction::ShowXrefs, false) && session_.document()) {
      show_xrefs_ = true;
      focus_window_ = kXrefsWindow;
    } else if (pressed(KeyAction::ShowTypes, false) && session_.document()) {
      show_types_ = true;
      focus_window_ = kTypesWindow;
    } else if (pressed(KeyAction::ShowDecompiler, false) && session_.document()) {
      show_decompiler_ = true;
      focus_window_ = kDecompilerWindow;
    } else if (pressed(KeyAction::ToggleGraph, false) && session_.document()) {
      ImGuiWindow* nav = ImGui::GetCurrentContext()->NavWindow;
      const bool in_graph = nav != nullptr && std::strcmp(nav->Name, kGraphWindow) == 0;
      if (in_graph) {
        show_disassembly_ = true;
        focus_window_ = kDisassemblyWindow;
      } else {
        show_graph_ = true;
        focus_window_ = kGraphWindow;
      }
    }
  }

  if (goto_popup_) {
    ImGui::OpenPopup("Go to");
    goto_popup_ = false;
    goto_buffer_[0] = '\0';
    goto_error_.clear();
  }
  if (ImGui::BeginPopupModal("Go to", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted("Address (hex) or function / symbol name");
    ImGui::SetNextItemWidth(420.0f);
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
    }
    const bool submitted = ImGui::InputText("##goto", goto_buffer_, sizeof(goto_buffer_),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
    if (!goto_error_.empty()) {
      ImGui::TextColored(components::status_color("Unsupported"), "%s", goto_error_.c_str());
    }
    if (submitted || ImGui::Button("Go")) {
      const std::uint64_t target = resolve_location(goto_buffer_);
      if (target != 0) {
        state_.navigate_to(target, session_.document().get());
        ImGui::CloseCurrentPopup();
      } else {
        goto_error_ = std::string("Nothing named or at '") + goto_buffer_ + "'";
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (open_path_popup_) {
    ImGui::OpenPopup("Open binary");
    open_path_popup_ = false;
  }
  if (ImGui::BeginPopupModal("Open binary", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted("Path to a binary file");
    ImGui::SetNextItemWidth(520.0f);
    if (ImGui::InputText("##path", path_buffer_, sizeof(path_buffer_),
                         ImGuiInputTextFlags_EnterReturnsTrue)) {
      session_.open(path_buffer_);
      ImGui::CloseCurrentPopup();
    }
    if (ImGui::Button("Open") && path_buffer_[0] != '\0') {
      session_.open(path_buffer_);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (open_project_popup_) {
    ImGui::OpenPopup("Open project");
    open_project_popup_ = false;
  }
  if (ImGui::BeginPopupModal("Open project", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted("Path to a project database");
    ImGui::SetNextItemWidth(520.0f);
    const bool open_busy = session_.busy();
    ImGui::BeginDisabled(open_busy);
    const bool open_submitted =
        ImGui::InputText("##projectpath", project_path_buffer_, sizeof(project_path_buffer_),
                         ImGuiInputTextFlags_EnterReturnsTrue);
    const bool open_clicked = ImGui::Button("Open");
    ImGui::EndDisabled();

    if (!open_busy && (open_submitted || open_clicked) && project_path_buffer_[0] != '\0') {
      session_.open_project(project_path_buffer_);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (save_project_popup_) {
    ImGui::OpenPopup("Save project");
    save_project_popup_ = false;
  }
  if (ImGui::BeginPopupModal("Save project", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted("Database path for this project");
    ImGui::SetNextItemWidth(520.0f);
    const bool save_busy = session_.busy();
    ImGui::BeginDisabled(save_busy);
    const bool save_submitted =
        ImGui::InputText("##saveprojectpath", project_path_buffer_, sizeof(project_path_buffer_),
                         ImGuiInputTextFlags_EnterReturnsTrue);
    const bool save_clicked = ImGui::Button("Save");
    ImGui::EndDisabled();

    if (!save_busy && (save_submitted || save_clicked) && project_path_buffer_[0] != '\0') {
      session_.save_project(project_path_buffer_);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (backup_project_popup_) {
    ImGui::OpenPopup("Backup project");
    backup_project_popup_ = false;
  }
  if (ImGui::BeginPopupModal("Backup project", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted("Destination path for the project backup");
    if (session_.dirty()) {
      ImGui::TextDisabled(
          "Unsaved in-memory annotation edits are not included until you Save Project.");
    }
    ImGui::SetNextItemWidth(520.0f);
    const bool backup_busy = session_.busy();
    ImGui::BeginDisabled(backup_busy);
    const bool backup_submitted =
        ImGui::InputText("##backupprojectpath", backup_path_buffer_, sizeof(backup_path_buffer_),
                         ImGuiInputTextFlags_EnterReturnsTrue);
    const bool backup_clicked = ImGui::Button("Backup");
    ImGui::EndDisabled();

    if (!backup_busy && (backup_submitted || backup_clicked) && backup_path_buffer_[0] != '\0') {
      session_.backup_project(backup_path_buffer_, true);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (restore_project_popup_) {
    ImGui::OpenPopup("Restore project");
    restore_project_popup_ = false;
  }
  if (ImGui::BeginPopupModal("Restore project", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextUnformatted("Backup database path to restore into the current project");
    ImGui::SetNextItemWidth(520.0f);
    const bool restore_busy = session_.busy();
    ImGui::BeginDisabled(restore_busy);
    const bool restore_submitted =
        ImGui::InputText("##restoreprojectpath", backup_path_buffer_, sizeof(backup_path_buffer_),
                         ImGuiInputTextFlags_EnterReturnsTrue);
    const bool restore_clicked = ImGui::Button("Restore");
    ImGui::EndDisabled();

    if (!restore_busy && (restore_submitted || restore_clicked) && backup_path_buffer_[0] != '\0') {
      session_.restore_project(backup_path_buffer_);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (state_.annotation_modal_requested) {
    ImGui::OpenPopup("Annotate");
    state_.annotation_modal_requested = false;
  }
  if (ImGui::BeginPopupModal("Annotate", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    const char* kind_label = "Rename at";
    if (state_.annotation_kind == AnnotationKind::Comment) {
      kind_label = "Comment at";
    } else if (state_.annotation_kind == AnnotationKind::Bookmark) {
      kind_label = "Bookmark at";
    } else if (state_.annotation_kind == AnnotationKind::DataRange) {
      kind_label = "Data at (<size>:<count> or string:<bytes>)";
    }
    ImGui::Text("%s %s", kind_label, components::format_address(state_.annotation_address).c_str());
    ImGui::SetNextItemWidth(520.0f);
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
    }
    const bool submitted =
        ImGui::InputText("##annotation", state_.annotation_buffer, sizeof(state_.annotation_buffer),
                         ImGuiInputTextFlags_EnterReturnsTrue);
    const bool save = (submitted || ImGui::Button("Save")) && !session_.busy();
    if (save) {
      session_.set_annotation(state_.annotation_kind, state_.annotation_address,
                              state_.annotation_buffer);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove")) {
      session_.set_annotation(state_.annotation_kind, state_.annotation_address, "");
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (state_.local_rename_modal_requested) {
    ImGui::OpenPopup("Rename local");
    state_.local_rename_modal_requested = false;
  }
  if (ImGui::BeginPopupModal("Rename local", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Local %s of %s", state_.local_rename_variable.c_str(),
                components::format_address(state_.local_rename_function).c_str());
    ImGui::TextDisabled("A C identifier that is not a keyword; an empty name removes it.");
    ImGui::SetNextItemWidth(420.0f);
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
    }
    const bool submitted =
        ImGui::InputText("##localrename", state_.local_rename_buffer,
                         sizeof(state_.local_rename_buffer), ImGuiInputTextFlags_EnterReturnsTrue);
    const bool usable =
        state_.local_rename_buffer[0] == '\0' || user_local_name_usable(state_.local_rename_buffer);
    if (!usable) {
      ImGui::TextColored(components::status_color("Unsupported"),
                         "Not a C identifier, or a C keyword.");
    }
    if ((submitted || ImGui::Button("Save")) && usable) {
      session_.set_local_name(state_.local_rename_function, state_.local_rename_variable,
                              state_.local_rename_buffer);
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove")) {
      session_.set_local_name(state_.local_rename_function, state_.local_rename_variable, "");
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (state_.local_type_modal_requested) {
    ImGui::OpenPopup("Type local");
    state_.local_type_modal_requested = false;
  }
  if (ImGui::BeginPopupModal("Type local", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Local %s of %s", state_.local_type_variable.c_str(),
                components::format_address(state_.local_type_function).c_str());
    ImGui::TextDisabled("A type-store name or a snippet such as char *; empty removes the type.");
    ImGui::SetNextItemWidth(420.0f);
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
    }
    const bool submitted =
        ImGui::InputText("##localtype", state_.local_type_buffer, sizeof(state_.local_type_buffer),
                         ImGuiInputTextFlags_EnterReturnsTrue);
    if (!state_.local_type_error.empty()) {
      ImGui::TextColored(components::status_color("Unsupported"), "%s",
                         state_.local_type_error.c_str());
    }
    // The session resolves the text against the type store; a refusal keeps the modal open
    // with its message, so a mistyped type is corrected rather than silently dropped. When the
    // Types panel chose the type and the field was not edited, the exact type (by id) is
    // applied, so duplicate names cannot pick another one.
    const auto submit = [this] {
      const bool exact = state_.local_type_id.valid() &&
                         std::string(state_.local_type_buffer) == state_.local_type_initial;
      const bool saved =
          exact ? session_.set_local_type_id(state_.local_type_function, state_.local_type_variable,
                                             state_.local_type_id)
                : session_.set_local_type(state_.local_type_function, state_.local_type_variable,
                                          state_.local_type_buffer);
      if (saved) {
        ImGui::CloseCurrentPopup();
      } else if (auto error = session_.take_error(); error.has_value()) {
        state_.local_type_error = *error;
      }
    };
    if (submitted || ImGui::Button("Save")) {
      submit();
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove")) {
      session_.set_local_type(state_.local_type_function, state_.local_type_variable, "");
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (state_.type_remove_requested) {
    state_.type_remove_requested = false;
    if (session_.remove_type(state_.type_remove_target)) {
      state_.type_panel_error.clear();
      sync_selected_type();
    } else if (auto error = session_.take_error(); error.has_value()) {
      state_.type_panel_error = *error;
    }
  }

  if (state_.type_editor_modal_requested) {
    ImGui::OpenPopup(state_.type_editor_is_edit ? "Edit type" : "Add type");
    state_.type_editor_modal_requested = false;
  }
  const auto draw_type_editor_modal = [this](const char* popup_title, bool is_edit) {
    if (!ImGui::BeginPopupModal(popup_title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
      return;
    }
    ImGui::TextDisabled("Enter C declarations (Ctrl+Enter or Save to commit).");
    if (ImGui::IsWindowAppearing() || state_.type_editor_refocus) {
      ImGui::SetKeyboardFocusHere();
      state_.type_editor_refocus = false;
    }
    ImGui::InputTextMultiline("##typedecl", state_.type_editor_buffer,
                              sizeof(state_.type_editor_buffer), ImVec2(520.0f, 180.0f));
    if (!state_.type_editor_error.empty()) {
      ImGui::PushStyleColor(ImGuiCol_Text, components::status_color("Unsupported"));
      ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 520.0f);
      ImGui::TextUnformatted(state_.type_editor_error.c_str());
      ImGui::PopTextWrapPos();
      ImGui::PopStyleColor();
    }
    const bool shortcut_submit = ImGui::IsKeyPressed(ImGuiKey_Enter, false) &&
                                 (ImGui::GetIO().KeyMods & ImGuiMod_Shortcut) != 0;
    if (shortcut_submit || ImGui::Button("Save")) {
      TypeId keep_selected = state_.type_editor_target;
      const bool saved =
          is_edit ? session_.edit_type(state_.type_editor_target, state_.type_editor_buffer)
                  : session_.add_types(state_.type_editor_buffer, &keep_selected);
      if (saved) {
        state_.type_editor_error.clear();
        state_.type_panel_error.clear();
        state_.type_editor_refocus = false;
        if (const auto doc = session_.document(); doc && doc->types && keep_selected.valid()) {
          state_.selected_type = keep_selected;
          state_.selected_type_store = doc->types.get();
        }
        ImGui::CloseCurrentPopup();
      } else {
        state_.type_editor_refocus = true;
        if (auto error = session_.take_error(); error.has_value()) {
          state_.type_editor_error = *error;
        }
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      state_.type_editor_error.clear();
      state_.type_editor_refocus = false;
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  };
  draw_type_editor_modal("Add type", false);
  draw_type_editor_modal("Edit type", true);

  draw_component_gallery(gallery_);
  draw_theme_editor(theme_editor_, [this](const theme::Theme& candidate, bool persist) {
    commit_theme(candidate, persist);
  });

  draw_command_palette();
  // A window a palette command showed is focused now, after draw_panels has shown it (the command
  // ran at the end of the previous frame). Then the command the palette chose runs.
  if (focus_window_ == nullptr && !startup_focus_.empty() &&
      ImGui::FindWindowByName(startup_focus_.back()) != nullptr) {
    focus_window_ = startup_focus_.back();
    startup_focus_.pop_back();
  }
  if (focus_window_ != nullptr) {
    ImGui::SetWindowFocus(focus_window_);
    focus_window_ = nullptr;
  }
  if (pending_command_) {
    std::function<void()> command = std::move(pending_command_);
    pending_command_ = nullptr;
    command();
  }

  if (show_about_) {
    ImGui::Begin("About Donkey", &show_about_, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::TextUnformatted("Donkey — native binary reverse-engineering suite");
    ImGui::Separator();
    ImGui::TextWrapped(
        "Early implementation. The headless core parses ELF, PE and Mach-O, "
        "decodes x86, x86-64 and AArch64 with Capstone, builds a bounded CFG "
        "with estimated function extents, and lifts x86-64, x86-32 subset and "
        "AArch64 subset functions into verified IR before printing pseudocode. "
        "Projects save, reopen, back up and restore address-keyed renames, "
        "comments, bookmarks and function-boundary edits. The native debugger "
        "runs on Linux (x86-64, AArch64) and Windows (x64); macOS and FreeBSD "
        "debugging and 32-bit ARM lifting are not implemented.");
    ImGui::Spacing();
    ImGui::TextDisabled("Opened files are only read; nothing is executed.");
    ImGui::End();
  }
}

namespace {

/// The words of a palette filter, lowercased. A command matches when each word is part of its
/// label.
std::vector<std::string> palette_words(const char* text) {
  std::vector<std::string> words;
  std::string word;
  for (const char* c = text; *c != '\0'; ++c) {
    if (*c == ' ' || *c == '\t') {
      if (!word.empty()) {
        words.push_back(std::move(word));
        word.clear();
      }
    } else {
      word.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(*c))));
    }
  }
  if (!word.empty()) {
    words.push_back(std::move(word));
  }
  return words;
}

bool palette_matches(const std::string& label, const std::vector<std::string>& words) {
  std::string lower(label);
  for (char& c : lower) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  for (const std::string& word : words) {
    if (lower.find(word) == std::string::npos) {
      return false;
    }
  }
  return true;
}

}  // namespace

bool Workspace::command_palette_open() const {
  return palette_open_;
}

void Workspace::set_theme(theme::Theme initial,
                          std::function<bool(const theme::Theme& theme)> persist) {
  theme::clamp(initial);
  theme_editor_.theme = initial;
  theme_editor_.status.clear();
  theme_persist_ = std::move(persist);
}

void Workspace::commit_theme(const theme::Theme& candidate, bool persist) {
  theme::Theme tokens = candidate;
  theme::clamp(tokens);
  theme_editor_.theme = tokens;
  theme::apply(theme::current_scale(), tokens);
  if (!persist) {
    theme_editor_.unsaved = true;
    return;
  }
  if (theme_persist_ && theme_persist_(tokens)) {
    theme_editor_.status = "Saved to theme.ini in the configuration directory.";
    theme_editor_.unsaved = false;
  } else {
    theme_editor_.status = "Could not save the theme (no writable configuration directory).";
    theme_editor_.unsaved = true;
  }
}

void Workspace::save_theme_if_pending() {
  if (theme_editor_.unsaved) {
    commit_theme(theme_editor_.theme, true);
  }
}

void Workspace::reset_theme() {
  commit_theme(theme::defaults(), true);
}

void Workspace::set_theme_font_scale_for_testing(float scale) {
  theme::Theme tokens = theme_editor_.theme;
  tokens.font_scale = scale;
  commit_theme(tokens, true);
}

void Workspace::sync_selected_type() {
  const auto document = session_.document();
  const void* store = document && document->types ? document->types.get() : nullptr;
  if (store != state_.selected_type_store) {
    state_.selected_type = TypeId{};
    state_.selected_type_store = store;
  }
}

std::vector<Workspace::PaletteEntry> Workspace::palette_entries() {
  sync_selected_type();
  // The commands the menus run, with the same enabling rules, so a command the menus disable is
  // not runnable from the palette either. The views are shown and focused rather than toggled.
  const bool document = session_.document() != nullptr;
  const bool idle = !session_.busy();
  const bool selected = state_.selected_address != 0;
  std::vector<PaletteEntry> entries;
  entries.push_back(PaletteEntry{"Go to…", "G", document, [this] { goto_popup_ = true; }});
  entries.push_back(PaletteEntry{"Rename…", "N", selected && document, [this] {
                                   open_annotation_editor(AnnotationKind::Rename,
                                                          state_.selected_address);
                                 }});
  entries.push_back(PaletteEntry{
      "Rename Local…", "F2", selected && document && state_.local_to_rename() != nullptr, [this] {
        const LocalEntry* target = state_.local_to_rename();
        if (target != nullptr) {
          state_.request_local_rename(state_.pseudocode_address, target->variable, target->name);
        }
      }});
  entries.push_back(PaletteEntry{
      "Type Local…", "", selected && document && state_.local_to_rename() != nullptr, [this] {
        const LocalEntry* target = state_.local_to_rename();
        if (target != nullptr) {
          std::string snippet;
          if (const std::string* stored = state_.annotations != nullptr
                                              ? state_.annotations->local_type_at(
                                                    state_.pseudocode_address, target->variable)
                                              : nullptr) {
            snippet = *stored;
            const std::string declarator(kLocalTypeDeclarator);
            if (const std::size_t at = snippet.find(declarator); at != std::string::npos) {
              snippet.replace(at, declarator.size(), "");
            }
            while (!snippet.empty() && snippet.back() == ' ') {
              snippet.pop_back();
            }
          }
          state_.request_local_type(state_.pseudocode_address, target->variable, snippet);
        }
      }});
  entries.push_back(PaletteEntry{
      "Set Type…", "",
      selected && document && state_.local_to_rename() != nullptr && state_.selected_type.valid(),
      [this] {
        // The Types panel's action (G05-T4): type the selected local with the selected
        // type-store type, by id.
        const LocalEntry* target = state_.local_to_rename();
        const auto doc = session_.document();
        if (target == nullptr || !doc || !doc->types) {
          return;
        }
        const TypeDefinition* type = doc->types->find(state_.selected_type);
        if (type == nullptr) {
          return;
        }
        const std::string text =
            type->name.empty() ? c_declaration(*doc->types, type->id, "") : type->name;
        state_.request_local_type(state_.pseudocode_address, target->variable, text, type->id);
      }});
  const auto palette_doc = session_.document();
  const bool has_type_store = palette_doc != nullptr && palette_doc->types != nullptr;
  const TypeDefinition* palette_type =
      has_type_store ? palette_doc->types->find(state_.selected_type) : nullptr;
  const bool can_edit_selected_type = has_type_store && idle && palette_type != nullptr &&
                                      palette_type->provenance == TypeProvenance::User;
  entries.push_back(PaletteEntry{"Add Type…", "", has_type_store && idle, [this] {
                                   show_types_ = true;
                                   state_.request_add_type();
                                 }});
  entries.push_back(PaletteEntry{
      "Edit Type…", "", can_edit_selected_type, [this] {
        const auto doc = session_.document();
        if (!doc || !doc->types) {
          return;
        }
        const TypeDefinition* type = doc->types->find(state_.selected_type);
        if (type == nullptr || type->provenance != TypeProvenance::User) {
          return;
        }
        show_types_ = true;
        state_.request_edit_type(type->id, views::type_definition_text(*doc->types, *type));
      }});
  entries.push_back(PaletteEntry{"Remove Type", "", can_edit_selected_type, [this] {
                                   state_.type_remove_target = state_.selected_type;
                                   state_.type_remove_requested = true;
                                 }});
  entries.push_back(PaletteEntry{"Comment…", ";", selected && document, [this] {
                                   open_annotation_editor(AnnotationKind::Comment,
                                                          state_.selected_address);
                                 }});
  entries.push_back(PaletteEntry{"Emulate selected function", "",
                                 document && selected && session_.document() != nullptr &&
                                     !session_.document()->analysis.functions.empty(),
                                 [this] {
                                   show_decompiler_ = true;
                                   focus_window_ = kDecompilerWindow;
                                   run_emulate_selected();
                                 }});
  // G27-T4b: like the Debugger panel's button, only runnable while the
  // target is stopped (a disabled palette entry cannot be chosen).
  const bool stopped = state_.debug_controller != nullptr &&
                       state_.debug_controller->snapshot().state == debug::SessionState::Stopped;
  entries.push_back(PaletteEntry{"Emulate from stop", "", document && stopped, [this] {
                                   show_debugger_ = true;
                                   focus_window_ = kDebuggerWindow;
                                   run_emulate_from_stop();
                                 }});
  const bool bookmarked =
      state_.annotations != nullptr && state_.annotations->has_bookmark(state_.selected_address);
  entries.push_back(PaletteEntry{bookmarked ? "Remove Bookmark" : "Toggle Bookmark",
                                 menu_shortcut(keymap_.chord(KeyAction::ToggleBookmark)), selected,
                                 [this] { session_.toggle_bookmark(state_.selected_address); }});
  entries.push_back(PaletteEntry{"Back", menu_shortcut(keymap_.chord(KeyAction::NavigateBack)),
                                 state_.can_nav_back(),
                                 [this] { state_.nav_back(session_.document().get()); }});
  entries.push_back(PaletteEntry{
      "Forward", menu_shortcut(keymap_.chord(KeyAction::NavigateForward)), state_.can_nav_forward(),
      [this] { state_.nav_forward(session_.document().get()); }});
  entries.push_back(PaletteEntry{"Undo", menu_shortcut(keymap_.chord(KeyAction::Undo)),
                                 session_.can_undo(), [this] { session_.undo(); }});
  entries.push_back(PaletteEntry{"Redo", menu_shortcut(keymap_.chord(KeyAction::Redo)),
                                 session_.can_redo(), [this] { session_.redo(); }});
  entries.push_back(PaletteEntry{"Save Project", menu_shortcut(kSaveProjectChord),
                                 session_.has_project() && idle,
                                 [this] { session_.save_project(session_.project_path()); }});
  entries.push_back(PaletteEntry{"Reload", "", !session_.path().empty() && idle,
                                 [this] { session_.open(session_.path()); }});
  entries.push_back(PaletteEntry{"Reset Layout", "", true, [this] { reset_layout(); }});
  entries.push_back(PaletteEntry{"Component Gallery", "", true, [this] { gallery_.open = true; }});
  entries.push_back(PaletteEntry{"Theme…", "", true, [this] { theme_editor_.open = true; }});
  entries.push_back(PaletteEntry{"About Donkey", "", true, [this] { show_about_ = true; }});

  const auto show = [&entries, this](const char* title, bool* flag) {
    entries.push_back(PaletteEntry{std::string("Show ") + title, "", true, [this, flag, title] {
                                     *flag = true;
                                     focus_window_ = title;
                                   }});
  };
  show(kOverviewWindow, &show_overview_);
  show(kSectionsWindow, &show_sections_);
  show(kFunctionsWindow, &show_functions_);
  show(kDisassemblyWindow, &show_disassembly_);
  show(kDecompilerWindow, &show_decompiler_);
  show(kGraphWindow, &show_graph_);
  show(kHexWindow, &show_hex_);
  show(kStringsWindow, &show_strings_);
  show(kXrefsWindow, &show_xrefs_);
  show(kBookmarksWindow, &show_bookmarks_);
  show(kDataWindow, &show_data_);
  show(kDebuggerWindow, &show_debugger_);
  show(kDiagnosticsWindow, &show_diagnostics_);
  show(kClassesWindow, &show_classes_);
  show(kTypesWindow, &show_types_);
  show(kSearchWindow, &show_search_);
  show(kDiffWindow, &show_diff_);
  show(kScriptConsoleWindow, &show_script_console_);
  show(kSymbolsWindow, &show_symbols_);
  show(kXrefGraphWindow, &show_xref_graph_);
  return entries;
}

void Workspace::draw_command_palette() {
  if (palette_request_) {
    palette_request_ = false;
    palette_buffer_[0] = '\0';
    palette_selected_ = 0;
    palette_focus_input_ = true;
    palette_open_ = true;
    ImGui::OpenPopup(kCommandPalette);
  }
  ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_Appearing);
  if (!ImGui::BeginPopupModal(kCommandPalette, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    palette_open_ = false;
    return;
  }
  if (palette_focus_input_) {
    ImGui::SetKeyboardFocusHere();
    palette_focus_input_ = false;
  }
  ImGui::SetNextItemWidth(520.0f);
  if (ImGui::InputText("##palette_filter", palette_buffer_, sizeof(palette_buffer_))) {
    palette_selected_ = 0;
  }
  const std::vector<PaletteEntry> entries = palette_entries();
  const std::vector<std::string> words = palette_words(palette_buffer_);
  std::vector<std::size_t> matches;
  for (std::size_t i = 0; i < entries.size(); ++i) {
    if (palette_matches(entries[i].label, words)) {
      matches.push_back(i);
    }
  }
  if (matches.empty()) {
    palette_selected_ = 0;
  } else if (palette_selected_ >= matches.size()) {
    palette_selected_ = matches.size() - 1;
  }
  if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) && palette_selected_ + 1 < matches.size()) {
    ++palette_selected_;
  }
  if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && palette_selected_ > 0) {
    --palette_selected_;
  }

  std::optional<std::size_t> chosen;
  if (matches.empty()) {
    ImGui::TextDisabled("No command matches.");
  } else {
    // Every BeginChild is matched by an EndChild, whether or not it returned true.
    if (ImGui::BeginChild("##palette_results", ImVec2(520.0f, 260.0f))) {
      for (std::size_t row = 0; row < matches.size(); ++row) {
        const PaletteEntry& entry = entries[matches[row]];
        if (!entry.enabled) {
          ImGui::BeginDisabled();
        }
        const bool clicked = ImGui::Selectable(entry.label.c_str(), row == palette_selected_);
        if (!entry.shortcut.empty()) {
          ImGui::SameLine();
          ImGui::TextDisabled("%s", entry.shortcut.c_str());
        }
        if (!entry.enabled) {
          ImGui::EndDisabled();
        }
        if (clicked && entry.enabled) {
          chosen = row;
        }
      }
    }
    ImGui::EndChild();
  }

  if (!matches.empty() && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                           ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))) {
    chosen = palette_selected_;
  }
  if (chosen && entries[matches[*chosen]].enabled) {
    // The command runs after the popup is closed and the frame's popups are drawn.
    pending_command_ = entries[matches[*chosen]].run;
    palette_open_ = false;
    ImGui::CloseCurrentPopup();
  } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
    palette_open_ = false;
    ImGui::CloseCurrentPopup();
  }
  ImGui::EndPopup();
}

void Workspace::draw_menu_bar(bool& quit) {
  if (!ImGui::BeginMainMenuBar()) {
    return;
  }
  if (ImGui::BeginMenu("File")) {
    if (ImGui::MenuItem("Open File…", menu_shortcut(kOpenFileChord).c_str(), false,
                        open_file_handler_ != nullptr)) {
      open_file_handler_();
    }
    if (ImGui::MenuItem("Open path…")) {
      open_path_popup_ = true;
    }
    if (ImGui::MenuItem("Open Project…", nullptr, false, !session_.busy())) {
      open_project_popup_ = true;
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Save Project", menu_shortcut(kSaveProjectChord).c_str(), false,
                        session_.has_project() && !session_.busy())) {
      session_.save_project(session_.project_path());
    }
    if (ImGui::MenuItem("Save Project As…", nullptr, false,
                        session_.document() != nullptr && !session_.busy())) {
      const std::string existing = session_.project_path();
      std::snprintf(project_path_buffer_, sizeof(project_path_buffer_), "%s", existing.c_str());
      save_project_popup_ = true;
    }
    if (ImGui::MenuItem("Backup Project…", nullptr, false,
                        session_.has_project() && !session_.busy())) {
      if (backup_path_buffer_[0] == '\0') {
        const std::string suggested = session_.project_path() + ".bak";
        std::snprintf(backup_path_buffer_, sizeof(backup_path_buffer_), "%s", suggested.c_str());
      }
      backup_project_popup_ = true;
    }
    if (ImGui::MenuItem("Restore Project…", nullptr, false,
                        session_.has_project() && !session_.busy())) {
      if (backup_path_buffer_[0] == '\0') {
        const std::string suggested = session_.project_path() + ".bak";
        std::snprintf(backup_path_buffer_, sizeof(backup_path_buffer_), "%s", suggested.c_str());
      }
      restore_project_popup_ = true;
    }
    if (ImGui::MenuItem("Reload", nullptr, false, !session_.path().empty() && !session_.busy())) {
      session_.open(session_.path());
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Quit", menu_shortcut(kQuitChord).c_str())) {
      quit = true;
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Edit")) {
    if (ImGui::MenuItem("Undo", menu_shortcut(keymap_.chord(KeyAction::Undo)).c_str(), false,
                        session_.can_undo())) {
      session_.undo();
    }
    if (ImGui::MenuItem("Redo", menu_shortcut(keymap_.chord(KeyAction::Redo)).c_str(), false,
                        session_.can_redo())) {
      session_.redo();
    }
    ImGui::Separator();
    const bool bookmarked =
        state_.annotations != nullptr && state_.annotations->has_bookmark(state_.selected_address);
    if (ImGui::MenuItem(bookmarked ? "Remove Bookmark" : "Toggle Bookmark",
                        menu_shortcut(keymap_.chord(KeyAction::ToggleBookmark)).c_str(), false,
                        state_.selected_address != 0)) {
      session_.toggle_bookmark(state_.selected_address);
    }
    if (session_.busy()) {
      ImGui::Separator();
      if (ImGui::MenuItem("Cancel Task", "Esc")) {
        session_.cancel();
      }
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Navigate")) {
    if (ImGui::MenuItem("Back", "Alt+Left", false, state_.can_nav_back())) {
      state_.nav_back(session_.document().get());
    }
    if (ImGui::MenuItem("Forward", "Alt+Right", false, state_.can_nav_forward())) {
      state_.nav_forward(session_.document().get());
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Go to…", menu_shortcut(keymap_.chord(KeyAction::GoTo)).c_str(), false,
                        session_.document() != nullptr)) {
      goto_popup_ = true;
    }
    if (ImGui::MenuItem("Rename…", menu_shortcut(keymap_.chord(KeyAction::Rename)).c_str(), false,
                        state_.selected_address != 0 && session_.document() != nullptr)) {
      open_annotation_editor(AnnotationKind::Rename, state_.selected_address);
    }
    if (ImGui::MenuItem("Comment…", menu_shortcut(keymap_.chord(KeyAction::Comment)).c_str(), false,
                        state_.selected_address != 0 && session_.document() != nullptr)) {
      open_annotation_editor(AnnotationKind::Comment, state_.selected_address);
    }
    {
      const auto menu_document = session_.document();
      const bool can_emulate = menu_document != nullptr && state_.selected_address != 0 &&
                               !menu_document->analysis.functions.empty();
      if (ImGui::MenuItem("Emulate selected function", nullptr, false, can_emulate)) {
        show_decompiler_ = true;
        focus_window_ = kDecompilerWindow;
        run_emulate_selected();
      }
      // G27-T4b: the same stopped-only rule as the Debugger panel's button.
      const bool stopped =
          menu_document != nullptr && state_.debug_controller != nullptr &&
          state_.debug_controller->snapshot().state == debug::SessionState::Stopped;
      if (ImGui::MenuItem("Emulate from stop", nullptr, false, stopped)) {
        show_debugger_ = true;
        focus_window_ = kDebuggerWindow;
        run_emulate_from_stop();
      }
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("View")) {
    ImGui::MenuItem(kOverviewWindow, nullptr, &show_overview_);
    ImGui::MenuItem(kSectionsWindow, nullptr, &show_sections_);
    ImGui::MenuItem(kFunctionsWindow, nullptr, &show_functions_);
    ImGui::MenuItem(kDisassemblyWindow, nullptr, &show_disassembly_);
    ImGui::MenuItem(kDecompilerWindow, nullptr, &show_decompiler_);
    ImGui::MenuItem(kGraphWindow, nullptr, &show_graph_);
    ImGui::MenuItem(kHexWindow, nullptr, &show_hex_);
    ImGui::MenuItem(kStringsWindow, nullptr, &show_strings_);
    ImGui::MenuItem(kXrefsWindow, nullptr, &show_xrefs_);
    ImGui::MenuItem(kBookmarksWindow, nullptr, &show_bookmarks_);
    ImGui::MenuItem(kDataWindow, nullptr, &show_data_);
    ImGui::MenuItem(kDebuggerWindow, nullptr, &show_debugger_);
    ImGui::MenuItem(kDiagnosticsWindow, nullptr, &show_diagnostics_);
    ImGui::MenuItem(kClassesWindow, nullptr, &show_classes_);
    ImGui::MenuItem(kTypesWindow, nullptr, &show_types_);
    ImGui::MenuItem(kSearchWindow, nullptr, &show_search_);
    ImGui::MenuItem(kDiffWindow, nullptr, &show_diff_);
    ImGui::MenuItem(kScriptConsoleWindow, nullptr, &show_script_console_);
    ImGui::MenuItem(kSymbolsWindow, nullptr, &show_symbols_);
    ImGui::MenuItem(kXrefGraphWindow, nullptr, &show_xref_graph_);
    ImGui::Separator();
    ImGui::MenuItem("Follow Selection", nullptr, &state_.follow_selection);
    if (ImGui::IsItemHovered()) {
      ImGui::SetTooltip(
          "Scroll the disassembly, hex dump, decompiler and graph to the shared selection");
    }
    ImGui::Separator();
    ImGui::MenuItem("Theme…", nullptr, &theme_editor_.open);
    if (ImGui::MenuItem("Reset Layout")) {
      reset_layout();
    }
    ImGui::EndMenu();
  }
  if (ImGui::BeginMenu("Help")) {
    ImGui::MenuItem("Component Gallery", nullptr, &gallery_.open);
    ImGui::MenuItem("About Donkey", nullptr, &show_about_);
    ImGui::EndMenu();
  }

  const std::string status = session_.status();
  const std::string document_name =
      session_.path().empty() ? std::string("No file") : session_.path();
  // Right-aligned document name and status. The window title already shows the
  // path, so cap the width here instead of letting it push badges off-screen.
  const float badge_width = session_.busy() ? 190.0f : 110.0f;
  const float max_name_width = ImGui::GetWindowWidth() - badge_width - 320.0f;
  ImGui::SameLine(max_name_width > 140.0f ? max_name_width : 140.0f);
  char short_name[96];
  const char* base = std::strrchr(document_name.c_str(), '/');
  std::snprintf(short_name, sizeof(short_name), "%s",
                base != nullptr ? base + 1 : document_name.c_str());
  ImGui::TextDisabled("%s", short_name);
  if (session_.has_project()) {
    const std::string project = session_.project_path();
    const char* project_base = std::strrchr(project.c_str(), '/');
    ImGui::SameLine();
    ImGui::TextDisabled("· project %s%s",
                        project_base != nullptr ? project_base + 1 : project.c_str(),
                        session_.dirty() ? " *" : "");
  }
  ImGui::SameLine();
  if (session_.busy()) {
    components::badge("Loading", components::status_color("Partial"));
    ImGui::SameLine();
  }
  const auto document = session_.document();
  if (document) {
    const char* status_text = document->analysis.partial ? "Partial" : "Complete";
    components::badge(status_text, components::status_color(status_text));
  }
  ImGui::EndMainMenuBar();
}

bool Workspace::debug_supported_for_testing() {
  return state_.ensure_debug_controller().snapshot().capabilities.can_launch;
}

void Workspace::debug_launch_for_testing(std::uint64_t break_static_address) {
  const auto document = session_.document();
  if (!document || !debug_supported_for_testing()) {
    return;
  }
  show_debugger_ = true;
  debug::DebugController& controller = state_.ensure_debug_controller();
  controller.toggle_breakpoint(break_static_address);
  debug::LaunchConfig config;
  config.binary_path = document->loaded.image.path;
  config.stop_at_entry = true;
  controller.launch(std::move(config));
}

void Workspace::debug_continue_for_testing() {
  if (const auto controller = state_.existing_debug_controller()) {
    controller->resume();
  }
}

void Workspace::debug_terminate_for_testing() {
  if (const auto controller = state_.existing_debug_controller()) {
    controller->terminate();
  }
}

bool Workspace::debug_stopped_for_testing() const {
  const auto controller = state_.existing_debug_controller();
  return controller != nullptr && controller->snapshot().state == debug::SessionState::Stopped;
}

void Workspace::run_search(SearchKind kind, const std::string& query) {
  state_.search_document_owner = session_.document();
  if (!state_.search_document_owner) {
    return;
  }
  state_.search->kind_input = static_cast<int>(kind);
  std::snprintf(state_.search->query_input, sizeof(state_.search->query_input), "%s",
                query.c_str());
  state_.search->start(state_.search_document_owner, kind, query);
}

bool Workspace::xref_graph_snapshot(std::size_t& nodes, std::size_t& edges,
                                    std::vector<std::string>& names) {
  const auto document = session_.document();
  if (!document) {
    return false;
  }
  const views::XrefNeighbourhood graph =
      views::xref_neighbourhood(*document, state_, state_.selected_address, state_.xref_depth, 64);
  if (graph.nodes.empty()) {
    return false;
  }
  nodes = graph.nodes.size();
  edges = graph.edges.size();
  names.clear();
  for (const views::XrefNode& node : graph.nodes) {
    names.push_back(node.shown);
  }
  return true;
}

std::size_t Workspace::symbol_row_count() {
  const auto document = session_.document();
  return document ? views::symbol_listing(*document, state_).size() : 0;
}

std::string Workspace::local_key_at(std::size_t row) const {
  return row < state_.pseudocode_locals.size() ? state_.pseudocode_locals[row].variable
                                               : std::string();
}

bool Workspace::select_local(const std::string& selector) {
  if (selector.empty()) {
    return false;
  }
  const bool digits = selector.find_first_not_of("0123456789") == std::string::npos;
  if (digits) {
    if (selector.size() > 9) {
      return false;
    }
    const std::size_t row = static_cast<std::size_t>(std::stoul(selector));
    if (row >= state_.pseudocode_locals.size()) {
      return false;
    }
    state_.selected_local = state_.pseudocode_locals[row].variable;
    return true;
  }
  for (const LocalEntry& local : state_.pseudocode_locals) {
    if (local.variable.rfind(selector, 0) == 0) {
      state_.selected_local = local.variable;
      return true;
    }
  }
  return false;
}

std::size_t Workspace::type_row_count() const {
  const auto document = session_.document();
  if (!document || !document->types) {
    return 0;
  }
  return views::type_listing(*document->types, state_.type_filter).size();
}

bool Workspace::select_type(const std::string& selector) {
  sync_selected_type();
  const auto document = session_.document();
  if (!document || !document->types) {
    return false;
  }
  if (selector.empty() || selector == "-") {
    state_.selected_type = TypeId{};
    return true;
  }
  for (const TypeDefinition& type : document->types->list()) {
    if (type.name == selector) {
      state_.selected_type = type.id;
      return true;
    }
  }
  return false;
}

std::string Workspace::selected_type_name() const {
  const auto document = session_.document();
  if (!document || !document->types) {
    return std::string();
  }
  const TypeDefinition* type = document->types->find(state_.selected_type);
  return type != nullptr ? type->name : std::string();
}

std::string Workspace::selected_type_summary() const {
  const auto document = session_.document();
  if (!document || !document->types) {
    return std::string();
  }
  const TypeDefinition* type = document->types->find(state_.selected_type);
  return type != nullptr ? views::type_summary(*document->types, *type) : std::string();
}

bool Workspace::has_type_named(const std::string& name) const {
  const auto document = session_.document();
  if (!document || !document->types) {
    return false;
  }
  for (const TypeDefinition& type : document->types->list()) {
    if (type.name == name) {
      return true;
    }
  }
  return false;
}

std::string Workspace::type_editor_error() const {
  return state_.type_editor_error;
}

bool Workspace::symbol_shown(const std::string& raw, std::string& shown) {
  const auto document = session_.document();
  if (!document) {
    return false;
  }
  for (const Symbol& symbol : document->loaded.image.symbols) {
    if (symbol.name == raw) {
      shown = views::symbol_shown_name(state_, symbol);
      return true;
    }
  }
  return false;
}

bool Workspace::symbol_kind(const std::string& raw, std::string& kind) {
  const auto document = session_.document();
  if (!document) {
    return false;
  }
  for (const Symbol& symbol : document->loaded.image.symbols) {
    if (symbol.name == raw) {
      kind = symbol_kind_name(symbol.kind);
      return true;
    }
  }
  return false;
}

bool Workspace::disasm_data_summary(std::uint64_t address, std::string& summary) const {
  const auto document = session_.document();
  if (!document) {
    return false;
  }
  return views::disasm_data_row_summary(*document, state_, address, summary);
}

bool Workspace::function_containing_name(std::uint64_t address, std::string& shown) {
  const auto document = session_.document();
  if (!document) {
    return false;
  }
  const Function* function = views::function_containing_address(*document, address);
  if (function == nullptr) {
    return false;
  }
  shown = views::shown_function_name(state_, *function);
  return true;
}

void Workspace::set_xref_depth(int depth) {
  state_.xref_depth = depth < 1 ? 1 : (depth > 2 ? 2 : depth);
}

void Workspace::set_symbol_filter(const std::string& filter) {
  state_.symbol_filter = filter;
}

void Workspace::wait_search() {
  state_.search->wait();
}

bool Workspace::pseudocode_ready_for_selection() const {
  const auto document = session_.document();
  if (!document || state_.pseudocode_in_progress) {
    return false;
  }
  const Function* function = views::function_containing_address(*document, state_.selected_address);
  return function != nullptr && state_.pseudocode_address == function->address;
}

std::size_t Workspace::search_hit_count() {
  std::lock_guard<std::mutex> lock(state_.search->mutex);
  return state_.search->rows.size();
}

bool Workspace::search_has_hit(std::uint64_t address) {
  std::lock_guard<std::mutex> lock(state_.search->mutex);
  for (const SearchRow& row : state_.search->rows) {
    if (row.address == address) {
      return true;
    }
  }
  return false;
}

bool Workspace::search_preview(std::uint64_t address, std::string& preview) {
  std::lock_guard<std::mutex> lock(state_.search->mutex);
  for (const SearchRow& row : state_.search->rows) {
    if (row.address == address) {
      preview = row.preview;
      return true;
    }
  }
  return false;
}

std::string Workspace::search_error() {
  std::lock_guard<std::mutex> lock(state_.search->mutex);
  return state_.search->error;
}

std::string Workspace::search_status() {
  std::lock_guard<std::mutex> lock(state_.search->mutex);
  return state_.search->status;
}

void Workspace::run_emulate_selected() {
  const auto document = session_.document();
  if (!document || document->analysis.functions.empty()) {
    return;
  }
  if (!state_.emulate) {
    state_.emulate = std::make_shared<AsyncEmulateState>();
  }
  // The same resolution the pseudocode uses (`selected_function` in the
  // Decompiler view): the exact function, else the one whose estimated
  // extent contains the selection, else the first; a selection inside a
  // function emulates from its entry.
  const Function* function = nullptr;
  for (const Function& candidate : document->analysis.functions) {
    if (candidate.address == state_.selected_address) {
      function = &candidate;
      break;
    }
  }
  if (function == nullptr) {
    for (const Function& candidate : document->analysis.functions) {
      if (candidate.has_extent && state_.selected_address >= candidate.address &&
          state_.selected_address < candidate.end_address) {
        function = &candidate;
        break;
      }
    }
  }
  if (function == nullptr) {
    function = &document->analysis.functions.front();
  }
  Function target = *function;
  if (const auto annotations = session_.annotations()) {
    if (const std::string* rename = annotations->rename_at(target.address)) {
      target.name = *rename;
    }
  }
  EmulateRequest request;
  request.function = std::move(target);
  request.registers_text = state_.emulate_registers;
  request.max_steps_text = state_.emulate_max_steps;
  request.heap_size_text = state_.emulate_stub_heap ? state_.emulate_heap_size : "0";
  request.writable_image = state_.emulate_writable_image;
  state_.emulate->start(document, std::move(request));
}

void Workspace::run_emulate_from_stop() {
  const auto document = session_.document();
  if (!document) {
    return;
  }
  if (!state_.emulate) {
    state_.emulate = std::make_shared<AsyncEmulateState>();
  }
  debug::DebugController& controller = state_.ensure_debug_controller();
  // The function containing the stop's static PC -- the CLI's containment
  // rule (`--emulate-at-stop`): the greatest function start at or below the
  // PC whose extent, when known, reaches it. None means the worker refuses
  // with `emulation.start_not_at_statement_boundary`; the gesture never
  // substitutes another function (a statement-boundary PC inside it is
  // T4a's to refuse or run, verbatim).
  const debug::DebugSnapshot snap = controller.snapshot();
  Function target;
  if (snap.state == debug::SessionState::Stopped && snap.static_pc != 0) {
    const Function* containing = nullptr;
    for (const Function& candidate : document->analysis.functions) {
      if (candidate.address <= snap.static_pc && candidate.address != 0 &&
          (containing == nullptr || candidate.address >= containing->address) &&
          !(candidate.has_extent && snap.static_pc >= candidate.end_address)) {
        containing = &candidate;
      }
    }
    if (containing != nullptr) {
      target = *containing;
      if (const auto annotations = session_.annotations()) {
        if (const std::string* rename = annotations->rename_at(target.address)) {
          target.name = *rename;
        }
      }
    }
  }
  EmulateRequest request;
  request.function = std::move(target);
  request.max_steps_text = state_.emulate_max_steps;
  request.heap_size_text = state_.emulate_stub_heap ? state_.emulate_heap_size : "0";
  request.writable_image = state_.emulate_writable_image;
  request.from_stop = true;
  request.debug_controller = state_.existing_debug_controller();
  state_.emulate->start(document, std::move(request));
}

std::uint64_t Workspace::emulate_from_stop_static_pc() {
  if (!state_.emulate) {
    return 0;
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  return state_.emulate->from_stop ? state_.emulate->from_stop_static_pc : 0;
}

bool Workspace::emulate_from_stop_ran() {
  if (!state_.emulate) {
    return false;
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  if (!state_.emulate->from_stop || state_.emulate->running) {
    return false;
  }
  if (state_.emulate->outcome.has_value()) {
    return true;
  }
  // At a stop under a non-zero ASLR delta, T4a refuses a function with an
  // absolute in-image operand by name instead of running it; that refusal
  // is the core outcome at such a stop, not a desktop failure.
  return state_.emulate->error.rfind("emulation.address_space:", 0) == 0;
}

void Workspace::wait_emulate() {
  if (state_.emulate) {
    state_.emulate->wait();
  }
}

void Workspace::set_emulate_inputs(const std::string& registers, bool writable_image,
                                   const std::string& heap_size, const std::string& max_steps) {
  std::snprintf(state_.emulate_registers, sizeof(state_.emulate_registers), "%s",
                registers.c_str());
  state_.emulate_writable_image = writable_image;
  std::snprintf(state_.emulate_heap_size, sizeof(state_.emulate_heap_size), "%s",
                heap_size.c_str());
  state_.emulate_stub_heap = heap_size != "0";
  std::snprintf(state_.emulate_max_steps, sizeof(state_.emulate_max_steps), "%s",
                max_steps.c_str());
}

std::string Workspace::emulate_status() {
  if (!state_.emulate) {
    return {};
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  return state_.emulate->status;
}

std::string Workspace::emulate_error() {
  if (!state_.emulate) {
    return {};
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  return state_.emulate->error;
}

std::string Workspace::emulate_stop_code() {
  if (!state_.emulate) {
    return {};
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  if (!state_.emulate->outcome || state_.emulate->outcome->return_value.has_value()) {
    return {};
  }
  return state_.emulate->outcome->code;
}

bool Workspace::emulate_return_value(std::uint64_t& value) {
  if (!state_.emulate) {
    return false;
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  if (!state_.emulate->outcome || !state_.emulate->outcome->return_value.has_value()) {
    return false;
  }
  value = *state_.emulate->outcome->return_value;
  return true;
}

bool Workspace::emulate_register_value(const std::string& name, std::uint64_t& value) {
  if (!state_.emulate) {
    return false;
  }
  std::lock_guard<std::mutex> lock(state_.emulate->mutex);
  if (!state_.emulate->outcome) {
    return false;
  }
  for (const IrRegisterValue& reg : state_.emulate->outcome->registers) {
    if (reg.name == name) {
      value = reg.value;
      return true;
    }
  }
  return false;
}

bool Workspace::store_emulate_comment() {
  if (!state_.emulate) {
    return false;
  }
  std::string text;
  std::uint64_t address = 0;
  std::string document_key;
  {
    std::lock_guard<std::mutex> lock(state_.emulate->mutex);
    if (!state_.emulate->outcome || state_.emulate->comment_text.empty()) {
      return false;
    }
    text = state_.emulate->comment_text;
    address = state_.emulate->function_address;
    document_key = state_.emulate->document_key;
  }
  if (!document_key.empty()) {
    const auto document = session_.document();
    if (!document ||
        document_key != document->loaded.image.sha256 + "|" + document->loaded.image.path) {
      return false;  // the run was over another document; never store it here
    }
  }
  session_.set_annotation(AnnotationKind::Comment, address, text);
  return true;
}

bool Workspace::store_emulate_data() {
  if (!state_.emulate) {
    return false;
  }
  std::optional<std::pair<std::uint64_t, std::size_t>> range;
  std::string document_key;
  {
    std::lock_guard<std::mutex> lock(state_.emulate->mutex);
    range = state_.emulate->data_range;
    document_key = state_.emulate->document_key;
  }
  if (!range.has_value()) {
    return false;
  }
  if (!document_key.empty()) {
    const auto document = session_.document();
    if (!document ||
        document_key != document->loaded.image.sha256 + "|" + document->loaded.image.path) {
      return false;  // the run was over another document; never store it here
    }
  }
  session_.set_annotation(AnnotationKind::DataRange, range->first,
                          "1:" + std::to_string(range->second));
  return true;
}

std::string Workspace::function_name_shown(std::uint64_t address) {
  const auto document = session_.document();
  if (!document) {
    return {};
  }
  for (const Function& function : document->analysis.functions) {
    if (function.address == address) {
      return views::shown_function_name(state_, function);
    }
  }
  return {};
}

std::uint64_t Workspace::resolve_location(const std::string& query) const {
  std::string text = query;
  while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) {
    text.pop_back();
  }
  while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) {
    text.erase(text.begin());
  }
  const auto document = session_.document();
  if (text.empty() || !document) {
    return 0;
  }
  const auto annotations = session_.annotations();
  // Names first: "add" is both a hex number and a plausible name. Mach-O and
  // 32-bit Windows prefix C names with '_', so "main" also finds "_main".
  const std::string underscored = "_" + text;
  for (const std::string* name : {static_cast<const std::string*>(&text), &underscored}) {
    for (const Function& function : document->analysis.functions) {
      const std::string* rename = annotations ? annotations->rename_at(function.address) : nullptr;
      if ((rename != nullptr && *rename == *name) || function.name == *name) {
        return function.address;
      }
    }
    for (const Symbol& symbol : document->loaded.image.symbols) {
      if (!symbol.imported && symbol.address != 0 && symbol.name == *name) {
        return symbol.address;
      }
    }
  }
  std::string digits = text;
  if (digits.size() > 2 && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X')) {
    digits = digits.substr(2);
  }
  if (digits.empty() || digits.size() > 16 ||
      digits.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) {
    return 0;
  }
  const std::uint64_t address = std::stoull(digits, nullptr, 16);
  // Only addresses inside the image are navigable.
  return document->loaded.image.section_for_va(address) != nullptr ? address : 0;
}

void Workspace::open_annotation_editor(AnnotationKind kind, std::uint64_t address) {
  const auto annotations = session_.annotations();
  const std::string* existing = nullptr;
  if (annotations) {
    existing = kind == AnnotationKind::Comment ? annotations->comment_at(address)
                                               : annotations->rename_at(address);
  }
  if (kind == AnnotationKind::DataRange && annotations) {
    existing = annotations->data_range_at(address);
  }
  state_.request_annotation(kind, address, existing != nullptr ? *existing : std::string());
}

void Workspace::build_default_layout(ImGuiID dockspace_id) {
  ImGui::DockBuilderRemoveNode(dockspace_id);
  ImGuiID root = ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(root, ImGui::GetMainViewport()->WorkSize);

  ImGuiID center = root;
  ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.18f, nullptr, &center);
  ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.15f, nullptr, &center);
  ImGuiID decompiler = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.5f, nullptr, &center);

  ImGui::DockBuilderDockWindow(kDisassemblyWindow, center);
  ImGui::DockBuilderDockWindow(kGraphWindow, center);
  ImGui::DockBuilderDockWindow(kDecompilerWindow, decompiler);
  ImGui::DockBuilderDockWindow(kHexWindow, bottom);
  ImGui::DockBuilderDockWindow(kStringsWindow, bottom);
  ImGui::DockBuilderDockWindow(kXrefsWindow, bottom);
  ImGui::DockBuilderDockWindow(kBookmarksWindow, bottom);
  ImGui::DockBuilderDockWindow(kDataWindow, bottom);
  ImGui::DockBuilderDockWindow(kDebuggerWindow, bottom);
  ImGui::DockBuilderDockWindow(kScriptConsoleWindow, bottom);
  ImGui::DockBuilderDockWindow(kSearchWindow, bottom);
  ImGui::DockBuilderDockWindow(kFunctionsWindow, left);
  ImGui::DockBuilderDockWindow(kSectionsWindow, left);
  ImGui::DockBuilderDockWindow(kOverviewWindow, left);
  ImGui::DockBuilderDockWindow(kDiagnosticsWindow, left);
  ImGui::DockBuilderDockWindow(kTypesWindow, left);
  ImGui::DockBuilderDockWindow(kClassesWindow, left);
  ImGui::DockBuilderDockWindow(kSymbolsWindow, left);
  ImGui::DockBuilderDockWindow(kXrefGraphWindow, center);
  ImGui::DockBuilderDockWindow(kDiffWindow, center);
  // The tab each group opens on, brought forward one per frame once the windows exist.
  startup_focus_ = {kDisassemblyWindow, kXrefsWindow, kFunctionsWindow};
  ImGui::DockBuilderFinish(root);
}

void Workspace::draw_panels() {
  sync_selected_type();
  const auto document = session_.document();
  state_.pseudocode_document_owner = document;
  // Keep the annotation snapshot alive for the whole frame; views only keep
  // the raw pointer in UiState.
  const auto annotations = session_.annotations();
  state_.annotations = annotations.get();
  state_.annotations_owner = annotations;

  if (document && document.get() != last_document_) {
    const BinaryImage& image = document->loaded.image;
    // A re-analysis after an edit publishes a new document of the same file. Keep the
    // selection then, so the next key press still acts on the address the user chose.
    const bool same_file = !last_image_path_.empty() && last_image_path_ == image.path;
    last_document_ = document.get();
    last_image_path_ = image.path;
    const bool keep_selection =
        same_file && image.section_for_va(state_.selected_address) != nullptr;
    if (!keep_selection) {
      std::uint64_t initial = 0;
      if (image.has_entry_point() && image.va_to_file_offset(image.entry_point)) {
        initial = image.entry_point;
      } else {
        for (const Section& section : image.sections) {
          if (section.address != 0 && section.has_file_data &&
              image.va_to_file_offset(section.address)) {
            initial = section.address;
            break;
          }
        }
      }
      state_.selected_address = initial;
      state_.selected_section.clear();
      if (const Section* section = image.section_for_va(initial); section != nullptr) {
        state_.selected_section = section->name;
      }
    }
  }

  if (show_overview_) {
    ImGui::Begin(kOverviewWindow, &show_overview_, panel_flags());
    if (document) {
      views::overview(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_sections_) {
    ImGui::Begin(kSectionsWindow, &show_sections_, panel_flags());
    if (document) {
      views::sections(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_functions_) {
    ImGui::Begin(kFunctionsWindow, &show_functions_, panel_flags());
    if (document) {
      views::functions(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_disassembly_) {
    ImGui::Begin(kDisassemblyWindow, &show_disassembly_, panel_flags());
    if (document) {
      views::disassembly(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_decompiler_) {
    ImGui::Begin(kDecompilerWindow, &show_decompiler_, panel_flags());
    if (document) {
      views::decompiler(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_graph_) {
    ImGui::Begin(kGraphWindow, &show_graph_, panel_flags());
    if (document) {
      views::cfg_graph(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_hex_) {
    ImGui::Begin(kHexWindow, &show_hex_, panel_flags());
    if (document) {
      views::hex(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_strings_) {
    ImGui::Begin(kStringsWindow, &show_strings_, panel_flags());
    if (document) {
      views::strings(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_xrefs_) {
    ImGui::Begin(kXrefsWindow, &show_xrefs_, panel_flags());
    if (document) {
      views::xrefs(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_bookmarks_) {
    ImGui::Begin(kBookmarksWindow, &show_bookmarks_, panel_flags());
    if (document) {
      views::bookmarks(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_data_) {
    ImGui::Begin(kDataWindow, &show_data_, panel_flags());
    if (document) {
      views::data_ranges(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_debugger_) {
    ImGui::Begin(kDebuggerWindow, &show_debugger_, panel_flags());
    if (document) {
      views::debugger(document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_diagnostics_) {
    ImGui::Begin(kDiagnosticsWindow, &show_diagnostics_, panel_flags());
    if (document) {
      views::diagnostics(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_xref_graph_) {
    ImGui::Begin(kXrefGraphWindow, &show_xref_graph_, panel_flags());
    if (document) {
      views::xref_graph(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_symbols_) {
    ImGui::Begin(kSymbolsWindow, &show_symbols_, panel_flags());
    if (document) {
      views::symbols(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_search_) {
    ImGui::Begin(kSearchWindow, &show_search_, panel_flags());
    if (document) {
      state_.search_document_owner = document;
      views::search(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_diff_) {
    ImGui::Begin(kDiffWindow, &show_diff_, panel_flags());
    if (document) {
      state_.diff_document_owner = document;
      views::diff(*document, state_);
    } else {
      state_.diff_document_owner.reset();
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_classes_) {
    ImGui::Begin(kClassesWindow, &show_classes_, panel_flags());
    if (document) {
      views::classes(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  if (show_types_) {
    ImGui::Begin(kTypesWindow, &show_types_, panel_flags());
    if (document) {
      views::types(*document, state_);
    } else {
      ImGui::TextDisabled("No document.");
    }
    ImGui::End();
  }
  // The script console talks to the live session even with no document
  // open (`hello`, `open` work there), so it is not gated on one.
  if (show_script_console_) {
    ImGui::Begin(kScriptConsoleWindow, &show_script_console_, panel_flags());
    views::script_console(state_);
    ImGui::End();
  }
}

}  // namespace donkey::ui
