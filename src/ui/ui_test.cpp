#include "ui_test.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

#include "donkey/analysis/analysis.h"
#include "donkey/core/thread_priority.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "session.h"
#include "theme.h"
#include "workspace.h"

namespace donkey::ui {
namespace {

std::vector<std::string> split_words(const std::string& text) {
  std::vector<std::string> words;
  std::istringstream in(text);
  std::string word;
  while (in >> word) {
    words.push_back(word);
  }
  return words;
}

std::string lower(std::string text) {
  for (char& c : text) {
    if (c >= 'A' && c <= 'Z') {
      c = static_cast<char>(c - 'A' + 'a');
    }
  }
  return text;
}

double percentile(std::vector<double> values, double p) {
  if (values.empty()) {
    return 0.0;
  }
  std::sort(values.begin(), values.end());
  // Nearest-rank: the smallest value with at least p% of samples at or below.
  const double rank = std::ceil(p / 100.0 * static_cast<double>(values.size()));
  const std::size_t index =
      static_cast<std::size_t>(std::clamp(rank, 1.0, static_cast<double>(values.size()))) - 1;
  return values[index];
}

SDL_Scancode scancode_for(const std::string& key) {
  if (key.size() == 1 && key[0] >= 'a' && key[0] <= 'z') {
    return static_cast<SDL_Scancode>(SDL_SCANCODE_A + (key[0] - 'a'));
  }
  if (key.size() == 1 && key[0] >= '1' && key[0] <= '9') {
    return static_cast<SDL_Scancode>(SDL_SCANCODE_1 + (key[0] - '1'));
  }
  static const struct {
    const char* name;
    SDL_Scancode code;
  } kNamed[] = {
      {"0", SDL_SCANCODE_0},
      {"enter", SDL_SCANCODE_RETURN},
      {"return", SDL_SCANCODE_RETURN},
      {"escape", SDL_SCANCODE_ESCAPE},
      {"tab", SDL_SCANCODE_TAB},
      {"space", SDL_SCANCODE_SPACE},
      {"backspace", SDL_SCANCODE_BACKSPACE},
      {"delete", SDL_SCANCODE_DELETE},
      {"up", SDL_SCANCODE_UP},
      {"down", SDL_SCANCODE_DOWN},
      {"left", SDL_SCANCODE_LEFT},
      {"right", SDL_SCANCODE_RIGHT},
      {"home", SDL_SCANCODE_HOME},
      {"end", SDL_SCANCODE_END},
      {"pageup", SDL_SCANCODE_PAGEUP},
      {"pagedown", SDL_SCANCODE_PAGEDOWN},
      {"semicolon", SDL_SCANCODE_SEMICOLON},
      {"f2", SDL_SCANCODE_F2},
      {"f6", SDL_SCANCODE_F6},
  };
  for (const auto& entry : kNamed) {
    if (key == entry.name) {
      return entry.code;
    }
  }
  return SDL_SCANCODE_UNKNOWN;
}

/// Entries ImGui keeps alive between frames. Rows of a clipped table must not
/// add to this; widgets that were interacted with may.
std::size_t imgui_storage_entries() {
  ImGuiContext& g = *GImGui;
  std::size_t total = static_cast<std::size_t>(g.WindowsById.Data.Size);
  for (ImGuiWindow* window : g.Windows) {
    total += static_cast<std::size_t>(window->StateStorage.Data.Size);
  }
  total += static_cast<std::size_t>(g.Tables.GetAliveCount());
  return total;
}

bool name_matches(const char* window_name, const std::string& wanted) {
  if (window_name == nullptr) {
    return false;
  }
  const std::string name(window_name);
  // "Functions", "Functions##x", popups "Go to" ...
  return name == wanted || name.rfind(wanted + "##", 0) == 0;
}

bool rect_intersects_a_display(SDL_Window* window) {
  int x = 0;
  int y = 0;
  int w = 0;
  int h = 0;
  SDL_GetWindowPosition(window, &x, &y);
  SDL_GetWindowSize(window, &w, &h);
  int count = 0;
  SDL_DisplayID* displays = SDL_GetDisplays(&count);
  bool visible = false;
  for (int i = 0; displays != nullptr && i < count; ++i) {
    SDL_Rect bounds{};
    if (!SDL_GetDisplayBounds(displays[i], &bounds)) {
      continue;
    }
    // Most of the title bar area must be on the display, not a sliver.
    const int overlap_w = std::min(x + w, bounds.x + bounds.w) - std::max(x, bounds.x);
    const int overlap_h = std::min(y + h, bounds.y + bounds.h) - std::max(y, bounds.y);
    if (overlap_w >= std::min(w, 200) && overlap_h >= std::min(h, 100)) {
      visible = true;
    }
  }
  SDL_free(displays);
  return visible;
}

}  // namespace

UiScriptRunner::~UiScriptRunner() {
  stop_background_load();
}

bool UiScriptRunner::load(const std::string& path, std::string& error) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    error = "cannot read UI script " + path;
    return false;
  }
  std::string line;
  int number = 0;
  while (std::getline(in, line)) {
    ++number;
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    const std::size_t start = line.find_first_not_of(" \t");
    if (start == std::string::npos || line[start] == '#') {
      continue;
    }
    line = line.substr(start);
    Command command;
    command.line = number;
    const std::size_t space = line.find(' ');
    command.name = line.substr(0, space);
    if (space != std::string::npos) {
      command.rest = line.substr(space + 1);
    }
    command.args = split_words(command.rest);
    commands_.push_back(std::move(command));
  }
  if (commands_.empty()) {
    error = "UI script " + path + " has no commands";
    return false;
  }
  return true;
}

void UiScriptRunner::fail(const Command& command, const std::string& message) {
  const std::string text =
      "line " + std::to_string(command.line) + " (" + command.name + "): " + message;
  std::fprintf(stderr, "donkey ui-test: FAIL %s\n", text.c_str());
  failures_.push_back(text);
}

void UiScriptRunner::note_input() {
  pending_inputs_.push_back(std::chrono::steady_clock::now());
}

void UiScriptRunner::push_key(const std::string& spec, UiTestHost& host, const Command& command) {
  SDL_Keymod mod = SDL_KMOD_NONE;
  std::string key;
  std::size_t begin = 0;
  const std::string lowered = lower(spec);
  while (begin <= lowered.size()) {
    std::size_t plus = lowered.find('+', begin);
    if (plus == begin) {  // "+" itself is not a supported key name
      plus = std::string::npos;
    }
    const std::string part =
        lowered.substr(begin, plus == std::string::npos ? std::string::npos : plus - begin);
    if (plus == std::string::npos) {
      key = part;
      break;
    }
    if (part == "ctrl") {
      mod = static_cast<SDL_Keymod>(mod | SDL_KMOD_LCTRL);
    } else if (part == "shift") {
      mod = static_cast<SDL_Keymod>(mod | SDL_KMOD_LSHIFT);
    } else if (part == "alt") {
      mod = static_cast<SDL_Keymod>(mod | SDL_KMOD_LALT);
    } else if (part == "gui" || part == "cmd") {
      mod = static_cast<SDL_Keymod>(mod | SDL_KMOD_LGUI);
    } else if (part == "shortcut") {
      // The platform's shortcut key: Command on macOS (Dear ImGui maps it to
      // ImGuiMod_Ctrl there), Control elsewhere.
#if defined(__APPLE__)
      mod = static_cast<SDL_Keymod>(mod | SDL_KMOD_LGUI);
#else
      mod = static_cast<SDL_Keymod>(mod | SDL_KMOD_LCTRL);
#endif
    } else {
      fail(command, "unknown modifier '" + part + "'");
      return;
    }
    begin = plus + 1;
  }
  const SDL_Scancode scancode = scancode_for(key);
  if (scancode == SDL_SCANCODE_UNKNOWN) {
    fail(command, "unknown key '" + key + "'");
    return;
  }
  const SDL_WindowID id = SDL_GetWindowID(host.window);
  auto send = [&](SDL_EventType type, SDL_Scancode code, SDL_Keymod state) {
    SDL_Event event{};
    event.type = type;
    event.key.windowID = id;
    event.key.scancode = code;
    // Like a real key event: the unshifted keycode, modifiers in `mod`.
    event.key.key = SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, true);
    event.key.mod = state;
    event.key.down = type == SDL_EVENT_KEY_DOWN;
    SDL_PushEvent(&event);
  };
  struct Modifier {
    SDL_Keymod flag;
    SDL_Scancode code;
  };
  const Modifier modifiers[] = {{SDL_KMOD_LCTRL, SDL_SCANCODE_LCTRL},
                                {SDL_KMOD_LSHIFT, SDL_SCANCODE_LSHIFT},
                                {SDL_KMOD_LALT, SDL_SCANCODE_LALT},
                                {SDL_KMOD_LGUI, SDL_SCANCODE_LGUI}};
  for (const Modifier& m : modifiers) {
    if ((mod & m.flag) != 0) {
      send(SDL_EVENT_KEY_DOWN, m.code, mod);
    }
  }
  send(SDL_EVENT_KEY_DOWN, scancode, mod);
  send(SDL_EVENT_KEY_UP, scancode, mod);
  for (const Modifier& m : modifiers) {
    if ((mod & m.flag) != 0) {
      send(SDL_EVENT_KEY_UP, m.code, SDL_KMOD_NONE);
    }
  }
  note_input();
}

void UiScriptRunner::push_text(const std::string& text, UiTestHost& host, bool composing) {
  event_text_.push_back(text);
  SDL_Event event{};
  if (composing) {
    event.type = SDL_EVENT_TEXT_EDITING;
    event.edit.windowID = SDL_GetWindowID(host.window);
    event.edit.text = event_text_.back().c_str();
    event.edit.start = 0;
    event.edit.length = static_cast<Sint32>(text.size());
  } else {
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.windowID = SDL_GetWindowID(host.window);
    event.text.text = event_text_.back().c_str();
  }
  SDL_PushEvent(&event);
  note_input();
}

void UiScriptRunner::push_window_event(SDL_EventType type, UiTestHost& host) {
  SDL_Event event{};
  event.type = type;
  event.window.windowID = SDL_GetWindowID(host.window);
  if (type == SDL_EVENT_WINDOW_FOCUS_LOST || type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
    event.window.data1 = kScriptedFocusMarker;
  }
  SDL_PushEvent(&event);
}

void UiScriptRunner::stop_background_load() {
  if (load_stop_) {
    load_stop_->store(true);
  }
  for (std::thread& thread : load_threads_) {
    if (thread.joinable()) {
      thread.join();
    }
  }
  load_threads_.clear();
}

bool UiScriptRunner::execute(const Command& c, UiTestHost& host) {
  Workspace& workspace = *host.workspace;
  Session& session = *host.session;
  const auto arg = [&](std::size_t i) -> std::string {
    return i < c.args.size() ? c.args[i] : std::string();
  };
  const auto number = [&](std::size_t i, double fallback) {
    return i < c.args.size() ? std::atof(c.args[i].c_str()) : fallback;
  };
  // ImGui spreads a chord's key events over several frames (input trickling).
  constexpr int kSettleFrames = 6;

  if (c.name == "frames") {
    wait_frames_ = std::max(1, static_cast<int>(number(0, 1)));
    return false;
  }
  if (c.name == "wait_idle") {
    waiting_idle_ = true;
    waiting_command_ = &c;
    wait_deadline_ = std::chrono::steady_clock::now() +
                     std::chrono::milliseconds(static_cast<int>(number(0, 30000)));
    return false;
  }
  if (c.name == "wait_pseudocode") {
    // wait_pseudocode [MS]: wait until the decompiler has finished the function containing the
    // selection (default 30 s).
    waiting_pseudocode_ = true;
    pseudocode_command_ = &c;
    pseudocode_deadline_ = std::chrono::steady_clock::now() +
                           std::chrono::milliseconds(static_cast<int>(number(0, 30000)));
    return false;
  }
  if (c.name == "key") {
    push_key(arg(0), host, c);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "text" || c.name == "ime_compose") {
    push_text(c.rest, host, c.name == "ime_compose");
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "os_focus_lost") {
    // An unmarked focus loss, as when another window takes the OS focus. No
    // frames pass, so the next input lands in the same frame; a scripted run
    // must ignore it (is_foreign_focus_event).
    SDL_Event event{};
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    event.window.windowID = SDL_GetWindowID(host.window);
    SDL_PushEvent(&event);
    return true;
  }
  if (c.name == "focus_lost" || c.name == "focus_gained") {
    push_window_event(
        c.name == "focus_lost" ? SDL_EVENT_WINDOW_FOCUS_LOST : SDL_EVENT_WINDOW_FOCUS_GAINED, host);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "scale") {
    const float scale = static_cast<float>(number(0, 1.0));
    if (host.set_scale_override) {
      host.set_scale_override(scale);
    }
    push_window_event(SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED, host);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "move_window") {
    SDL_SetWindowPosition(host.window, static_cast<int>(number(0, 0)),
                          static_cast<int>(number(1, 0)));
    SDL_SyncWindow(host.window);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "display_removed") {
    SDL_Event event{};
    event.type = SDL_EVENT_DISPLAY_REMOVED;
    event.display.displayID = 0x7fff;  // a display that no longer exists
    SDL_PushEvent(&event);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "device_lost") {
    SDL_Event event{};
    event.type = SDL_EVENT_RENDER_DEVICE_LOST;
    SDL_PushEvent(&event);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "undock") {
    ImGuiWindow* window = ImGui::FindWindowByName(c.rest.c_str());
    if (window == nullptr) {
      fail(c, "no window named '" + c.rest + "'");
      return true;
    }
    ImGui::DockContextQueueUndockWindow(GImGui, window);
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "gallery_open") {
    workspace.gallery().open = true;
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "gallery_close") {
    workspace.gallery().open = false;
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "theme_open") {
    workspace.open_theme_editor();
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "theme_close") {
    workspace.close_theme_editor();
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "theme_set_font_scale") {
    // The same apply-and-save path as the Theme window's font scale slider (G17).
    workspace.set_theme_font_scale_for_testing(static_cast<float>(number(0, 1.0)));
    return true;
  }
  if (c.name == "theme_reset") {
    workspace.reset_theme();
    return true;
  }
  if (c.name == "focus_window") {
    ImGui::SetWindowFocus(c.rest.c_str());
    wait_frames_ = kSettleFrames;
    return false;
  }
  if (c.name == "follow_selection") {
    // follow_selection 0|1: the code views do or do not scroll to the shared selection (G17-T5).
    workspace.set_follow_selection(number(0, 1) != 0.0);
    wait_frames_ = 2;
    return false;
  }
  if (c.name == "measure") {
    measuring_label_ = arg(0);
    measuring_frames_ = std::max(1, static_cast<int>(number(1, 60)));
    return false;
  }
  if (c.name == "hover_sweep") {
    // hover_sweep XSTEP YSTEP WINDOW: move the mouse over the window WINDOW on a grid (XSTEP
    // pixels across, YSTEP down) and fail if Dear ImGui reports items with conflicting IDs
    // under it.
    if (c.args.size() < 3) {
      fail(c, "usage: hover_sweep XSTEP YSTEP WINDOW");
      return true;
    }
    hover_command_ = &c;
    hover_xstep_ = std::max(1, static_cast<int>(number(0, 200)));
    hover_ystep_ = std::max(1, static_cast<int>(number(1, 8)));
    // The window name is what follows the two numeric tokens; searching for the second token
    // alone would match inside the first ("80 8").
    const std::size_t first_end = c.rest.find(c.args[0]) + c.args[0].size();
    hover_window_ = c.rest.substr(c.rest.find(c.args[1], first_end) + c.args[1].size());
    while (!hover_window_.empty() && hover_window_.front() == ' ') {
      hover_window_.erase(0, 1);
    }
    hover_x_ = 0;
    hover_y_ = 0;
    hover_stops_ = 0;
    hover_conflicts_ = 0;
    hover_finishing_ = 0;
    hover_frames_ = 0;
    return false;
  }
  if (c.name == "sweep") {
    measuring_label_ = arg(0);
    sweep_frames_ = std::max(1, static_cast<int>(number(1, 120)));
    measuring_frames_ = sweep_frames_;
    sweep_index_ = 0;
    sweep_max_rows_ = 0;
    return false;
  }
  if (c.name == "background_load") {
    const auto document = session.document();
    if (!document) {
      fail(c, "background_load needs an open document");
      return true;
    }
    stop_background_load();
    load_stop_ = std::make_shared<std::atomic<bool>>(false);
    load_runs_ = std::make_shared<std::atomic<std::uint64_t>>(0);
    const int threads = std::max(1, static_cast<int>(number(0, 8)));
    for (int i = 0; i < threads; ++i) {
      load_threads_.emplace_back([document, stop = load_stop_, runs = load_runs_]() {
        // The same priority Donkey's own analysis workers use.
        make_current_thread_background();
        while (!stop->load()) {
          AnalysisOptions options;
          auto result = analyze(document->loaded.image, document->loaded.data, options);
          (void)result;
          runs->fetch_add(1);
        }
      });
    }
    log_.push_back("background analysis load: " + std::to_string(threads) + " threads");
    return true;
  }
  if (c.name == "stop_background_load") {
    const std::uint64_t runs = load_runs_ ? load_runs_->load() : 0;
    stop_background_load();
    log_.push_back("background analyses completed: " + std::to_string(runs));
    if (runs == 0) {
      fail(c, "the background load never completed an analysis");
    }
    return true;
  }
  if (c.name == "storage_baseline") {
    storage_baseline_ = imgui_storage_entries();
    return true;
  }
  if (c.name == "dump_nav") {
    // Script-writing aid: what has keyboard focus right now.
    ImGuiContext& g = *GImGui;
    std::fprintf(stderr,
                 "donkey ui-test: line %d nav window '%s' nav id %08x active id %08x "
                 "want text %d gallery search id %08x\n",
                 c.line, g.NavWindow != nullptr ? g.NavWindow->Name : "<none>", g.NavId, g.ActiveId,
                 ImGui::GetIO().WantTextInput ? 1 : 0, workspace.gallery().search_id);
    return true;
  }
  if (c.name == "screenshot") {
    // screenshot NAME: saved as $DONKEY_SCREENSHOT_DIR/NAME.bmp (default:
    // the current directory) from the next rendered frame.
    const char* dir = std::getenv("DONKEY_SCREENSHOT_DIR");
    std::string path = (dir != nullptr && dir[0] != '\0') ? std::string(dir) + "/" : "";
    path += arg(0) + ".bmp";
    host.pending_screenshot = path;
    host.screenshot_error.clear();
    screenshot_expected_ = host.screenshots_saved + 1;
    screenshot_command_ = &c;
    wait_frames_ = 2;
    return false;
  }
  if (c.name == "select_function") {
    // Navigation without keyboard, for screenshot setup.
    const std::uint64_t address = workspace.resolve_location(c.rest);
    if (address == 0) {
      fail(c, "no function named '" + c.rest + "'");
      return true;
    }
    workspace.go_to(address);
    wait_frames_ = 3;
    return false;
  }
  if (c.name == "select_local") {
    // select_local ROW|KEY-PREFIX: select the local F2 renames, by row of the Decompiler's
    // Locals list or by the start of its key ("arg", "frame", "frame:rbp").
    if (!workspace.select_local(arg(0))) {
      fail(c, "the Decompiler lists no local matching '" + arg(0) + "'");
    }
    return true;
  }
  if (c.name == "select_type") {
    // select_type NAME|-: select a type of the Types panel by exact name ("-" clears it), as a
    // click on its row does (G05-T4).
    if (!workspace.select_type(arg(0))) {
      fail(c, "the type store has no type named '" + arg(0) + "'");
    }
    return true;
  }
  if (c.name == "select_in_view") {
    // select_in_view VIEW ADDRESS-OR-NAME: select as a click in that view does (G17-T5). The
    // shared selection reaches the other views on the next frames.
    const std::size_t space = c.rest.find(' ');
    const std::string view = c.rest.substr(0, space);
    const std::string location =
        space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    std::uint64_t ignored = 0;
    if (!workspace.view_followed(view, ignored)) {
      fail(c, "unknown view '" + view + "'");
      return true;
    }
    const std::uint64_t address = workspace.resolve_location(location);
    if (address == 0) {
      fail(c, "no function, symbol or address named '" + location + "'");
      return true;
    }
    workspace.select_in_view(view, address);
    wait_frames_ = 3;
    return false;
  }
  if (c.name == "quit") {
    done_ = true;
    return false;
  }

  // ---- assertions (never yield) ----
  if (c.name == "assert_selected") {
    const std::uint64_t want = workspace.resolve_location(c.rest);
    const std::uint64_t got = workspace.state().selected_address;
    if (want == 0 || got != want) {
      char buffer[96];
      std::snprintf(buffer, sizeof(buffer), "selected 0x%llx, wanted 0x%llx",
                    static_cast<unsigned long long>(got), static_cast<unsigned long long>(want));
      fail(c, buffer);
    }
    return true;
  }
  if (c.name == "assert_view_followed") {
    // assert_view_followed VIEW ADDRESS-OR-NAME: the view last brought that address into view
    // (G17-T5).
    const std::string view = arg(0);
    const std::uint64_t want = workspace.resolve_location(arg(1));
    std::uint64_t got = 0;
    if (want == 0) {
      fail(c, "no function, symbol or address named '" + arg(1) + "'");
    } else if (!workspace.view_followed(view, got)) {
      fail(c, "unknown view '" + view + "'");
    } else if (got != want) {
      char buffer[160];
      std::snprintf(buffer, sizeof(buffer), "%s followed 0x%llx, wanted 0x%llx", view.c_str(),
                    static_cast<unsigned long long>(got), static_cast<unsigned long long>(want));
      fail(c, buffer);
    }
    return true;
  }
  if (c.name == "assert_annotation") {
    // assert_annotation rename|comment|code|data <address-or-name> <text...>|-  ("-" means absent)
    const std::string kind = arg(0);
    const std::uint64_t address = workspace.resolve_location(arg(1));
    const std::size_t text_at = c.rest.find(arg(1)) + arg(1).size() + 1;
    const std::string want = text_at <= c.rest.size() ? c.rest.substr(text_at) : std::string();
    const auto annotations = session.annotations();
    const std::string* got = nullptr;
    if (annotations && kind == "rename") {
      got = annotations->rename_at(address);
    } else if (annotations && kind == "comment") {
      got = annotations->comment_at(address);
    } else if (annotations && kind == "code") {
      got = annotations->code_start_at(address);
    } else if (annotations && kind == "data") {
      got = annotations->data_range_at(address);
    }
    if (want == "-" ? got != nullptr : (got == nullptr || *got != want)) {
      fail(c, "annotation is '" + (got != nullptr ? *got : std::string("<none>")) + "', wanted '" +
                  want + "'");
    }
    return true;
  }
  if (c.name == "assert_annotation_contains") {
    // assert_annotation_contains rename|comment|code|data <address-or-name> <text...>: the
    // stored annotation contains TEXT (the rest of the line). For an emulation comment the
    // step count is compiler-specific, so scripts assert the provenance prefix, not the
    // whole text.
    const std::string kind = arg(0);
    const std::uint64_t address = workspace.resolve_location(arg(1));
    const std::size_t text_at = c.rest.find(arg(1)) + arg(1).size() + 1;
    const std::string want = text_at <= c.rest.size() ? c.rest.substr(text_at) : std::string();
    const auto annotations = session.annotations();
    const std::string* got = nullptr;
    if (annotations && kind == "rename") {
      got = annotations->rename_at(address);
    } else if (annotations && kind == "comment") {
      got = annotations->comment_at(address);
    } else if (annotations && kind == "code") {
      got = annotations->code_start_at(address);
    } else if (annotations && kind == "data") {
      got = annotations->data_range_at(address);
    }
    if (got == nullptr || want.empty() || got->find(want) == std::string::npos) {
      fail(c, "annotation is '" + (got != nullptr ? *got : std::string("<none>")) +
                  "', wanted it to contain '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_local_rows_min") {
    // assert_local_rows_min N: the Decompiler's Locals list has at least N rows (G12-T3).
    const auto want = static_cast<std::size_t>(number(0, 1.0));
    const std::size_t got = workspace.state().pseudocode_locals.size();
    if (got < want) {
      fail(c, "the Decompiler lists " + std::to_string(got) + " locals, wanted at least " +
                  std::to_string(want));
    }
    return true;
  }
  if (c.name == "assert_local_key") {
    // assert_local_key ROW KEY: the local at that row is stored under KEY (G12-T3).
    const std::size_t row = static_cast<std::size_t>(number(0, -1.0));
    const std::string got = workspace.local_key_at(row);
    if (got != arg(1)) {
      fail(c, "the local at row " + arg(0) + " is '" + got + "', wanted '" + arg(1) + "'");
    }
    return true;
  }
  if (c.name == "assert_local_kind") {
    // assert_local_kind ROW arg|frame|reg: the local at that row is a parameter, a stack slot
    // or a register-resident local.
    const std::size_t row = static_cast<std::size_t>(number(0, -1.0));
    const std::string got = workspace.local_key_at(row);
    const std::string want = arg(1);
    const bool matches = want == "arg"     ? got.rfind("arg:", 0) == 0
                         : want == "frame" ? got.rfind("frame:", 0) == 0
                         : want == "reg"   ? got.rfind("reg:", 0) == 0
                                           : false;
    if (!matches) {
      fail(c, "the local at row " + arg(0) + " is '" + got + "', wanted a " + want);
    }
    return true;
  }
  if (c.name == "assert_local_shown") {
    // assert_local_shown ROW NAME: the Decompiler's Locals list shows NAME for that row
    // (the name the pseudocode prints; "-" means no name).
    const std::size_t row = static_cast<std::size_t>(number(0, -1.0));
    std::string got;
    const auto& locals = workspace.state().pseudocode_locals;
    if (row < locals.size()) {
      got = locals[row].name;
    }
    const std::string want = arg(1) == "-" ? std::string() : arg(1);
    if (row >= locals.size() || got != want) {
      fail(c, "the local at row " + arg(0) + " is shown as '" + got + "', wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_pseudocode_absent") {
    // assert_pseudocode_absent TEXT: the decompiler's current text does not contain TEXT.
    const std::string& shown = workspace.state().pseudocode_text;
    if (c.rest.empty() || shown.find(c.rest) != std::string::npos) {
      fail(c, "the pseudocode still contains '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_local_name") {
    // assert_local_name FUNCTION ROW NAME|-: the local at that row has that user name (G12-T3).
    const std::uint64_t address = workspace.resolve_location(arg(0));
    const std::size_t row = static_cast<std::size_t>(number(1, -1.0));
    const std::string key = workspace.local_key_at(row);
    const auto annotations = session.annotations();
    const std::string* got = annotations != nullptr && !key.empty() && address != 0
                                 ? annotations->local_name_at(address, key)
                                 : nullptr;
    const std::string want = arg(2);
    if (want == "-" ? got != nullptr : (got == nullptr || *got != want)) {
      fail(c, "the local at row " + arg(1) + " (" + key + ") is '" +
                  (got != nullptr ? *got : std::string("<none>")) + "', wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_local_name_selected") {
    // assert_local_name_selected FUNCTION NAME|-: the selected local has that user name.
    const std::uint64_t address = workspace.resolve_location(arg(0));
    const std::string& key = workspace.state().selected_local;
    const auto annotations = session.annotations();
    const std::string* got = annotations != nullptr && !key.empty() && address != 0
                                 ? annotations->local_name_at(address, key)
                                 : nullptr;
    const std::string want = arg(1);
    if (want == "-" ? got != nullptr : (got == nullptr || *got != want)) {
      fail(c, "the selected local (" + key + ") is '" +
                  (got != nullptr ? *got : std::string("<none>")) + "', wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_local_type" || c.name == "assert_local_type_selected") {
    // assert_local_type FUNCTION ROW TEXT...|- and assert_local_type_selected FUNCTION
    // TEXT...|-: the stored type template the session holds for that local (G12-T3); "-"
    // means absent. The text is the rest of the line, so a template with spaces is one text.
    const std::uint64_t address = workspace.resolve_location(arg(0));
    std::string key;
    std::string want;
    if (c.name == "assert_local_type") {
      key = workspace.local_key_at(static_cast<std::size_t>(number(1, -1.0)));
      // The text follows the row token.
      std::size_t pos = 0;
      for (int token = 0; token < 2; ++token) {
        pos = c.rest.find(' ', pos);
        if (pos == std::string::npos) {
          break;
        }
        ++pos;
      }
      want = pos == std::string::npos || pos > c.rest.size() ? std::string() : c.rest.substr(pos);
    } else {
      key = workspace.state().selected_local;
      const std::string& rest = c.rest;
      const std::size_t space = rest.find(' ');
      want = space == std::string::npos ? std::string() : rest.substr(space + 1);
    }
    const auto annotations = session.annotations();
    const std::string* got = annotations != nullptr && !key.empty() && address != 0
                                 ? annotations->local_type_at(address, key)
                                 : nullptr;
    if (want == "-" ? got != nullptr : (got == nullptr || *got != want)) {
      fail(c, "the local (" + key + ") is typed '" +
                  (got != nullptr ? *got : std::string("<none>")) + "', wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_local_type_shown") {
    // assert_local_type_shown ROW TEXT...|-: the Locals list shows TEXT, the declaration the
    // pseudocode prints for that row (G12-T3); "-" means untyped.
    const std::size_t row = static_cast<std::size_t>(number(0, -1.0));
    const std::size_t space = c.rest.find(' ');
    const std::string want = space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    std::string got;
    const auto& locals = workspace.state().pseudocode_locals;
    if (row < locals.size()) {
      got = locals[row].type;
    }
    const std::string expected = want == "-" ? std::string() : want;
    if (row >= locals.size() || got != expected) {
      fail(c, "row " + arg(0) + " is typed '" + got + "', wanted '" + expected + "'");
    }
    return true;
  }
  if (c.name == "assert_type_rows") {
    // assert_type_rows N: the Types panel lists N types under its filter (G05-T4).
    const std::size_t want = static_cast<std::size_t>(number(0, static_cast<double>(-1)));
    const std::size_t got = workspace.type_row_count();
    if (got != want) {
      fail(c, "the Types panel lists " + std::to_string(got) + " types, wanted " +
                  std::to_string(want));
    }
    return true;
  }
  if (c.name == "assert_type_rows_min") {
    // assert_type_rows_min N: the Types panel lists at least N types under its filter. A project
    // saved from a debuggee also holds the DWARF types attached on save (G05-T1), so a script
    // that checks what a header added names the type it expects instead of an exact count.
    const auto want = static_cast<std::size_t>(number(0, 1.0));
    const std::size_t got = workspace.type_row_count();
    if (got < want) {
      fail(c, "the Types panel lists " + std::to_string(got) + " types, wanted at least " +
                  std::to_string(want));
    }
    return true;
  }
  if (c.name == "assert_type_selected") {
    // assert_type_selected NAME|-: the selected type of the Types panel (G05-T4).
    const std::string got = workspace.selected_type_name();
    const std::string want = arg(0);
    if (want == "-" ? !got.empty() : got != want) {
      fail(c, "the selected type is '" + (got.empty() ? std::string("<none>") : got) +
                  "', wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_type_detail") {
    // assert_type_detail TEXT...: the summary the Types panel shows for the selected type
    // (kind, provenance, declaration, ABI size and alignment) contains TEXT.
    const std::string summary = workspace.selected_type_summary();
    if (summary.find(c.rest) == std::string::npos) {
      fail(c, "the type summary '" + summary + "' does not contain '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_type_absent") {
    // assert_type_absent NAME: no type in the Types panel's store has exact name NAME (G05-T4).
    const std::string name = arg(0);
    if (workspace.has_type_named(name)) {
      fail(c, "the type store still has a type named '" + name + "'");
    }
    return true;
  }
  if (c.name == "assert_type_editor_error") {
    // assert_type_editor_error TEXT...: the Add/Edit type modal displays an error containing TEXT.
    const std::string err = workspace.type_editor_error();
    if (err.find(c.rest) == std::string::npos) {
      fail(c, "the type editor error '" + err + "' does not contain '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_disasm_data_row") {
    // assert_disasm_data_row ADDRESS TEXT...: the Disassembly listing shows an inline data row at
    // ADDRESS whose summary contains TEXT (G12-T2).
    const std::size_t space = c.rest.find(' ');
    const std::string addr_text = c.rest.substr(0, space);
    const std::string expected =
        space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    const std::uint64_t address = workspace.resolve_location(addr_text);
    std::string summary;
    if (address == 0 || !workspace.disasm_data_summary(address, summary)) {
      fail(c, "no inline data row at '" + addr_text + "'");
      return true;
    }
    if (!expected.empty() && summary.find(expected) == std::string::npos) {
      fail(c, "inline data row at '" + addr_text + "' is '" + summary + "', expected '" + expected +
                  "'");
    }
    return true;
  }
  if (c.name == "assert_disasm_data_absent") {
    // assert_disasm_data_absent ADDRESS: no inline data row is defined at ADDRESS (G12-T2).
    const std::string addr_text = arg(0);
    const std::uint64_t address = workspace.resolve_location(addr_text);
    if (address == 0) {
      fail(c, "cannot resolve address '" + addr_text + "'");
      return true;
    }
    std::string summary;
    if (workspace.disasm_data_summary(address, summary)) {
      fail(c, "unexpected inline data row at '" + addr_text + "': '" + summary + "'");
    }
    return true;
  }
  if (c.name == "assert_rtti_class" || c.name == "assert_rtti_bases") {
    // assert_rtti_class NAME: the Classes panel lists the class. assert_rtti_bases NAME LIST:
    // its direct bases by name, in order, joined with commas; "-" when it has none (G10-T4).
    const auto document = session.document();
    if (!document || !document->rtti) {
      fail(c,
           "no RTTI is loaded: " + (document ? document->rtti_note : std::string("no document")));
      return true;
    }
    const std::string name = arg(0);
    const RttiClass* found = nullptr;
    for (const RttiClass& cls : document->rtti->classes) {
      if (cls.name == name) {
        found = &cls;
        break;
      }
    }
    if (found == nullptr) {
      fail(c, "no class named '" + name + "'");
      return true;
    }
    if (c.name == "assert_rtti_bases") {
      std::string got;
      for (const std::uint64_t base : rtti_direct_bases(*found)) {
        const RttiClass* resolved = find_rtti_class(*document->rtti, base);
        if (!got.empty()) {
          got += ",";
        }
        got += resolved != nullptr ? resolved->name : std::string("<unnamed>");
      }
      if (got.empty()) {
        got = "-";
      }
      if (got != arg(1)) {
        fail(c, "bases of " + name + " are '" + got + "', wanted '" + arg(1) + "'");
      }
    }
    return true;
  }
  if (c.name == "search_run") {
    // search_run BYTES|IMMEDIATE|TEXT QUERY: runs a search as the Search window's button does.
    // QUERY is the rest of the line, so it may contain spaces (G17).
    const std::size_t space = c.rest.find(' ');
    const std::string kind_name = c.rest.substr(0, space);
    const std::string query = space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    SearchKind kind = SearchKind::Bytes;
    if (kind_name == "BYTES") {
      kind = SearchKind::Bytes;
    } else if (kind_name == "IMMEDIATE") {
      kind = SearchKind::Immediate;
    } else if (kind_name == "TEXT") {
      kind = SearchKind::Text;
    } else {
      fail(c, "search_run takes BYTES, IMMEDIATE or TEXT, not '" + kind_name + "'");
      return true;
    }
    workspace.run_search(kind, query);
    return true;
  }
  if (c.name == "symbols_filter") {
    // symbols_filter TEXT: the Symbols window lists the symbols that match every word of TEXT
    // (G17).
    workspace.set_symbol_filter(c.rest);
    return true;
  }
  if (c.name == "assert_symbol_rows") {
    // assert_symbol_rows N: the Symbols window lists N symbols under the current filter.
    const auto want = static_cast<std::size_t>(number(0, -1.0));
    const std::size_t got = workspace.symbol_row_count();
    if (got != want) {
      fail(c, "the Symbols window lists " + std::to_string(got) + " symbols, wanted " +
                  std::to_string(want));
    }
    return true;
  }
  if (c.name == "assert_symbol") {
    // assert_symbol RAW KIND: the image has a symbol with that raw name, of that kind.
    std::string kind;
    if (!workspace.symbol_kind(arg(0), kind) || kind != arg(1)) {
      fail(c, "symbol " + arg(0) + " is not a " + arg(1) + " (it is '" + kind + "')");
    }
    return true;
  }
  if (c.name == "assert_symbol_shown") {
    // assert_symbol_shown RAW TEXT: the Symbols window shows TEXT for that raw symbol (G10-T4).
    const std::size_t space = c.rest.find(' ');
    const std::string raw = c.rest.substr(0, space);
    const std::string want = space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    std::string got;
    if (!workspace.symbol_shown(raw, got) || got != want) {
      fail(c, "the Symbols window shows '" + got + "' for " + raw + ", wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_function_containing") {
    // assert_function_containing ADDRESS-OR-NAME TEXT: the function containing that address is
    // shown as TEXT (G10-T4). TEXT is the rest of the line, so it may contain spaces.
    const std::size_t space = c.rest.find(' ');
    const std::string location = c.rest.substr(0, space);
    const std::string want = space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    const std::uint64_t address = workspace.resolve_location(location);
    std::string got;
    if (address == 0 || !workspace.function_containing_name(address, got) || got != want) {
      fail(c, "the function containing " + location + " is shown as '" + got + "', wanted '" +
                  want + "'");
    }
    return true;
  }
  if (c.name == "xref_depth") {
    // xref_depth 1|2: the cross-reference graph shows that many calls out (G17).
    workspace.set_xref_depth(static_cast<int>(number(0, 1.0)));
    return true;
  }
  if (c.name == "assert_xref_graph") {
    // assert_xref_graph NODES EDGES: the cross-reference graph of the selected function has those
    // counts (G17).
    std::size_t nodes = 0;
    std::size_t edges = 0;
    std::vector<std::string> names;
    if (!workspace.xref_graph_snapshot(nodes, edges, names)) {
      fail(c, "no function is selected for the cross-reference graph");
      return true;
    }
    const auto want_nodes = static_cast<std::size_t>(number(0, -1.0));
    const auto want_edges = static_cast<std::size_t>(number(1, -1.0));
    if (nodes != want_nodes || edges != want_edges) {
      fail(c, "the graph has " + std::to_string(nodes) + " functions and " + std::to_string(edges) +
                  " calls, wanted " + std::to_string(want_nodes) + " and " +
                  std::to_string(want_edges));
    }
    return true;
  }
  if (c.name == "assert_xref_graph_has") {
    // assert_xref_graph_has NAME: the graph has a function shown as NAME.
    std::size_t nodes = 0;
    std::size_t edges = 0;
    std::vector<std::string> names;
    if (!workspace.xref_graph_snapshot(nodes, edges, names)) {
      fail(c, "no function is selected for the cross-reference graph");
      return true;
    }
    if (std::find(names.begin(), names.end(), arg(0)) == names.end()) {
      fail(c, "the cross-reference graph has no function " + arg(0));
    }
    return true;
  }
  if (c.name == "wait_search") {
    workspace.wait_search();
    return true;
  }
  if (c.name == "assert_search_hits") {
    // assert_search_hits N: the search found exactly N hits.
    const auto want = static_cast<std::size_t>(number(0, -1.0));
    const std::size_t got = workspace.search_hit_count();
    if (got != want) {
      fail(c, "the search found " + std::to_string(got) + " hits, wanted " + std::to_string(want) +
                  " (" + workspace.search_status() + ")");
    }
    return true;
  }
  if (c.name == "assert_search_some") {
    if (workspace.search_hit_count() == 0) {
      fail(c, "the search found no hits (" + workspace.search_status() + ")");
    }
    return true;
  }
  if (c.name == "assert_search_hit") {
    // assert_search_hit ADDRESS-OR-NAME: the search found a hit at that address.
    const std::uint64_t address = workspace.resolve_location(arg(0));
    if (address == 0 || !workspace.search_has_hit(address)) {
      fail(c, "the search has no hit at " + arg(0));
    }
    return true;
  }
  if (c.name == "assert_search_preview") {
    // assert_search_preview ADDRESS-OR-NAME TEXT: the hit at that address shows TEXT (the rest of
    // the line).
    const std::size_t space = c.rest.find(' ');
    const std::string location = c.rest.substr(0, space);
    const std::string want = space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    const std::uint64_t address = workspace.resolve_location(location);
    std::string got;
    if (address == 0 || !workspace.search_preview(address, got) || got != want) {
      fail(c, "the hit at " + location + " shows '" + got + "', wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_search_error") {
    // assert_search_error CODE: the search was refused with that diagnostic code.
    const std::string error = workspace.search_error();
    if (error.rfind(arg(0) + ":", 0) != 0) {
      fail(c, "the search error is '" + error + "', wanted code " + arg(0));
    }
    return true;
  }
  if (c.name == "emulate_run") {
    // emulate_run [--writable] [--heap BYTES] [--max-steps N] [name=value ...]: run an
    // emulation of the selected function with the panel's inputs (G27-T3). Registers are
    // preset lines; unlisted registers are zero and no arguments are placed.
    bool writable = false;
    std::string heap = "1048576";
    std::string max_steps = "1000000";
    std::string registers;
    bool bad = false;
    for (std::size_t i = 0; i < c.args.size(); ++i) {
      const std::string& token = c.args[i];
      if (token == "--writable") {
        writable = true;
      } else if (token == "--heap" && i + 1 < c.args.size()) {
        heap = c.args[++i];
      } else if (token == "--max-steps" && i + 1 < c.args.size()) {
        max_steps = c.args[++i];
      } else if (token.rfind("--", 0) == 0) {
        fail(c, "emulate_run option '" + token + "' needs its value");
        bad = true;
        break;
      } else {
        if (!registers.empty()) {
          registers += "\n";
        }
        registers += token;
      }
    }
    if (!bad) {
      workspace.set_emulate_inputs(registers, writable, heap, max_steps);
      workspace.run_emulate_selected();
    }
    return true;
  }
  if (c.name == "wait_emulate") {
    workspace.wait_emulate();
    return true;
  }
  if (c.name == "emulate_store_comment") {
    if (!workspace.store_emulate_comment()) {
      fail(c, "no emulation result to store as a comment (" + workspace.emulate_status() + ")");
    }
    return true;
  }
  if (c.name == "emulate_store_data") {
    if (!workspace.store_emulate_data()) {
      fail(c, "the emulation writes form no single file-backed range to define");
    }
    return true;
  }
  if (c.name == "assert_emulate_returned") {
    // assert_emulate_returned [VALUE]: the run returned, with VALUE (decimal or 0x) if given.
    std::uint64_t got = 0;
    if (!workspace.emulate_return_value(got)) {
      fail(c, "the emulation did not return (" + workspace.emulate_status() + "; " +
                  workspace.emulate_error() + ")");
      return true;
    }
    if (!arg(0).empty()) {
      char* end = nullptr;
      const unsigned long long want = std::strtoull(arg(0).c_str(), &end, 0);
      if (end == arg(0).c_str() || *end != '\0' || got != want) {
        char buffer[96];
        std::snprintf(buffer, sizeof(buffer), "returned 0x%llx, wanted %s",
                      static_cast<unsigned long long>(got), arg(0).c_str());
        fail(c, buffer);
      }
    }
    return true;
  }
  if (c.name == "assert_emulate_stopped") {
    // assert_emulate_stopped CODE: the run stopped with that ir.eval_* code.
    const std::string got = workspace.emulate_stop_code();
    if (got != arg(0)) {
      fail(c, "the emulation stopped with '" + got + "', wanted '" + arg(0) + "'");
    }
    return true;
  }
  if (c.name == "assert_emulate_register") {
    // assert_emulate_register NAME VALUE: the outcome's register NAME is VALUE.
    std::uint64_t got = 0;
    char* end = nullptr;
    const unsigned long long want = arg(1).empty() ? 0ULL : std::strtoull(arg(1).c_str(), &end, 0);
    if (!workspace.emulate_register_value(arg(0), got) || end == arg(1).c_str() ||
        (end != nullptr && *end != '\0') || got != want) {
      fail(c, "register " + arg(0) + " is not " + arg(1));
    }
    return true;
  }
  if (c.name == "assert_emulate_error") {
    // assert_emulate_error CODE: the run was refused with that diagnostic code.
    const std::string error = workspace.emulate_error();
    if (error.rfind(arg(0) + ":", 0) != 0) {
      fail(c, "the emulation error is '" + error + "', wanted code " + arg(0));
    }
    return true;
  }
  if (c.name == "emulate_from_stop") {
    // emulate_from_stop: run the Debugger panel gesture (G27-T4b) off the
    // render thread. While no target is stopped the run is refused with
    // emulation.target_not_stopped, which assert_emulate_error checks.
    workspace.run_emulate_from_stop();
    return true;
  }
  if (c.name == "assert_emulate_from_stop_ran") {
    // The from-stop run reached a core outcome (an outcome, or T4a's
    // emulation.address_space refusal at an ASLR stop).
    if (!workspace.emulate_from_stop_ran()) {
      fail(c, "the emulate-from-stop run reached no outcome (status " + workspace.emulate_status() +
                  "; error " + workspace.emulate_error() + ")");
    }
    return true;
  }
  if (c.name == "assert_emulate_from_stop_pc") {
    // assert_emulate_from_stop_pc ADDRESS|NAME: the stop the run captured
    // from is that static address.
    const std::uint64_t want = workspace.resolve_location(arg(0));
    const std::uint64_t got = workspace.emulate_from_stop_static_pc();
    if (want == 0 || got != want) {
      char buffer[32];
      std::snprintf(buffer, sizeof(buffer), "%llx", static_cast<unsigned long long>(got));
      fail(c, std::string("the emulate-from-stop static PC is 0x") + buffer + ", wanted " + arg(0));
    }
    return true;
  }
  if (c.name == "assert_debug_stopped") {
    // The target is (still) stopped: an emulation from its stop reads it
    // without resuming or writing it (G27-T4b).
    if (!workspace.debug_stopped_for_testing()) {
      fail(c, "the debug target is not stopped");
    }
    return true;
  }
  if (c.name == "assert_command_palette") {
    // assert_command_palette 0|1: the command palette is closed (0) or open (1) (G17-T1).
    const bool want = number(0, 1) != 0.0;
    if (workspace.command_palette_open() != want) {
      fail(c, std::string("the command palette is ") + (want ? "closed" : "open"));
    }
    return true;
  }
  if (c.name == "assert_function_name") {
    // assert_function_name ADDRESS|NAME TEXT: the views show TEXT for that function (G10-T4).
    // TEXT is the rest of the line, so it may contain spaces.
    const std::size_t space = c.rest.find(' ');
    const std::string location = c.rest.substr(0, space);
    const std::string want = space == std::string::npos ? std::string() : c.rest.substr(space + 1);
    const std::uint64_t address = workspace.resolve_location(location);
    const std::string got = address != 0 ? workspace.function_name_shown(address) : std::string();
    if (address == 0 || got != want) {
      fail(c, "the views show '" + got + "' for " + location + ", wanted '" + want + "'");
    }
    return true;
  }
  if (c.name == "assert_pseudocode") {
    // assert_pseudocode TEXT: the decompiler's current text contains TEXT (G12-T2 literals).
    const std::string& shown = workspace.state().pseudocode_text;
    if (c.rest.empty() || shown.find(c.rest) == std::string::npos) {
      fail(c, "the pseudocode does not contain '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_pseudocode_code_starts_within") {
    // assert_pseudocode_code_starts_within N: first non-comment C line starts at 1-based line <= N
    // (#402).
    const int limit = static_cast<int>(number(0, 3));
    const auto& lines = workspace.state().pseudocode_lines;
    int first_code_line = -1;
    for (std::size_t i = 0; i < lines.size(); ++i) {
      const std::string& text = lines[i].text;
      if (text.empty() || text.rfind("//", 0) == 0) {
        continue;
      }
      first_code_line = static_cast<int>(i) + 1;
      break;
    }
    if (first_code_line < 1 || first_code_line > limit) {
      fail(c, "pseudocode C code starts at line " + std::to_string(first_code_line) +
                  ", expected <= " + std::to_string(limit));
    }
    return true;
  }
  if (c.name == "assert_pseudocode_line_note") {
    // assert_pseudocode_line_note SUBSTR: at least one address-bearing pseudocode line carries a
    // structured note whose code or text contains SUBSTR (#402).
    if (c.rest.empty()) {
      fail(c, "assert_pseudocode_line_note needs a substring");
      return true;
    }
    bool found = false;
    for (const PseudocodeLine& line : workspace.state().pseudocode_lines) {
      if (!line.has_source_address) {
        continue;
      }
      for (const IrNote& note : line.notes) {
        if (note.code.find(c.rest) != std::string::npos ||
            note.text.find(c.rest) != std::string::npos) {
          found = true;
          break;
        }
      }
      if (found) {
        break;
      }
    }
    if (!found) {
      fail(c, "no address-bearing pseudocode line carries note matching '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_pseudocode_function_note") {
    // assert_pseudocode_function_note SUBSTR: the status row's whole-function notes contain a note
    // whose code or text matches SUBSTR (#402).
    if (c.rest.empty()) {
      fail(c, "assert_pseudocode_function_note needs a substring");
      return true;
    }
    bool found = false;
    for (const IrNote& note : workspace.state().pseudocode_function_notes) {
      if (note.code.find(c.rest) != std::string::npos ||
          note.text.find(c.rest) != std::string::npos) {
        found = true;
        break;
      }
    }
    if (!found) {
      fail(c, "no whole-function pseudocode note matches '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_focus") {
    ImGuiWindow* nav = GImGui->NavWindow;
    if (!name_matches(nav != nullptr ? nav->Name : nullptr, c.rest)) {
      fail(c, std::string("focused window is '") + (nav != nullptr ? nav->Name : "<none>") + "'");
    }
    return true;
  }
  if (c.name == "assert_text_input") {
    const bool want = number(0, 1) != 0.0;
    const bool imgui = ImGui::GetIO().WantTextInput;
    // SDL only starts text input (and so the IME) for the window that has
    // keyboard focus; report both so a headless display without focus is
    // visible in the log rather than silently passing.
    const bool focused = SDL_GetKeyboardFocus() == host.window;
    const bool sdl = SDL_TextInputActive(host.window);
    if (imgui != want || (focused && sdl != want)) {
      fail(c, std::string("WantTextInput=") + (imgui ? "1" : "0") + " SDL_TextInputActive=" +
                  (sdl ? "1" : "0") + " keyboard focus=" + (focused ? "1" : "0"));
    }
    if (!focused) {
      log_.push_back("line " + std::to_string(c.line) +
                     ": window has no keyboard focus; SDL text input state not checked");
    }
    return true;
  }
  if (c.name == "assert_ime_rect") {
    const ImGuiPlatformImeData& ime = GImGui->PlatformImeData;
    ImGuiWindow* nav = GImGui->NavWindow;
    if (!ime.WantVisible || nav == nullptr || !nav->Rect().Contains(ime.InputPos)) {
      fail(c, "IME candidate position is not inside the focused text field's window");
    }
    return true;
  }
  if (c.name == "assert_scale") {
    const float want = static_cast<float>(number(0, 1.0));
    const ImGuiStyle& style = ImGui::GetStyle();
    if (std::fabs(style.FontScaleDpi - want) > 0.01f ||
        std::fabs(style.ScrollbarSize - 12.0f * want) > 0.5f) {
      char buffer[96];
      std::snprintf(buffer, sizeof(buffer), "FontScaleDpi %.2f ScrollbarSize %.1f",
                    static_cast<double>(style.FontScaleDpi),
                    static_cast<double>(style.ScrollbarSize));
      fail(c, buffer);
    }
    return true;
  }
  if (c.name == "assert_theme_open") {
    // assert_theme_open 0|1: the Theme window is closed (0) or open (1) (G17).
    const bool want = number(0, 1) != 0.0;
    if (workspace.theme_editor_open() != want) {
      fail(c, std::string("the Theme window is ") + (want ? "closed" : "open"));
    }
    return true;
  }
  if (c.name == "assert_theme_font_scale") {
    // assert_theme_font_scale F: the applied font scale token is F, and the
    // live style's FontScaleDpi is the display scale times F (G17).
    const float want = static_cast<float>(number(0, 1.0));
    const float got = workspace.theme().font_scale;
    const float live = ImGui::GetStyle().FontScaleDpi;
    const float expected_live = theme::current_scale() * want;
    if (std::fabs(got - want) > 0.01f || std::fabs(live - expected_live) > 0.02f) {
      char buffer[128];
      std::snprintf(buffer, sizeof(buffer), "font scale token %.3f FontScaleDpi %.3f wanted %.3f",
                    static_cast<double>(got), static_cast<double>(live), static_cast<double>(want));
      fail(c, buffer);
    }
    return true;
  }
  if (c.name == "assert_theme_accent") {
    // assert_theme_accent R G B A: the accent token, as applied to the live
    // style's check mark colour, is that colour (G17).
    const ImVec4 want(static_cast<float>(number(0, 0.0)), static_cast<float>(number(1, 0.0)),
                      static_cast<float>(number(2, 0.0)), static_cast<float>(number(3, 1.0)));
    const ImVec4 got = workspace.theme().accent;
    const ImVec4 live = ImGui::GetStyle().Colors[ImGuiCol_CheckMark];
    const auto close = [](float a, float b) { return std::fabs(a - b) <= 0.01f; };
    if (!close(got.x, want.x) || !close(got.y, want.y) || !close(got.z, want.z) ||
        !close(got.w, want.w) || !close(live.x, want.x) || !close(live.y, want.y) ||
        !close(live.z, want.z) || !close(live.w, want.w)) {
      char buffer[192];
      std::snprintf(
          buffer, sizeof(buffer), "accent token %.2f %.2f %.2f %.2f live %.2f %.2f %.2f %.2f",
          static_cast<double>(got.x), static_cast<double>(got.y), static_cast<double>(got.z),
          static_cast<double>(got.w), static_cast<double>(live.x), static_cast<double>(live.y),
          static_cast<double>(live.z), static_cast<double>(live.w));
      fail(c, buffer);
    }
    return true;
  }
  if (c.name == "assert_window_on_display") {
    if (!rect_intersects_a_display(host.window)) {
      int x = 0;
      int y = 0;
      SDL_GetWindowPosition(host.window, &x, &y);
      fail(c,
           "window at " + std::to_string(x) + "," + std::to_string(y) + " is not on any display");
    }
    return true;
  }
  if (c.name == "require_window_off_display") {
    // Some window managers (macOS) keep windows on screen whatever the app
    // asks; then the display-removal recovery below cannot be exercised and
    // the rest of the script up to `end_require` is skipped, with a note.
    if (rect_intersects_a_display(host.window)) {
      log_.push_back("line " + std::to_string(c.line) +
                     ": the window manager kept the window on screen; display-removal "
                     "recovery NOT exercised on this host");
      std::fprintf(stderr, "donkey ui-test: NOTE display-removal recovery not exercised\n");
      while (next_ < commands_.size() && commands_[next_].name != "end_require") {
        ++next_;
      }
    }
    return true;
  }
  if (c.name == "require_native_debugger") {
    if (!workspace.debug_supported_for_testing()) {
      log_.push_back("line " + std::to_string(c.line) +
                     ": no native debugger on this host; debugger steps skipped");
      std::fprintf(stderr, "donkey ui-test: NOTE no native debugger; debugger steps skipped\n");
      while (next_ < commands_.size() && commands_[next_].name != "end_require") {
        ++next_;
      }
    }
    return true;
  }
  if (c.name == "require_window_size") {
    // require_window_size MIN_W MIN_H: skip up to end_require when the host display or UI scale
    // leaves fewer than MIN_W x MIN_H effective unscaled points (e.g. a smaller CI runner or a
    // high-DPI display where SDL_GetDisplayContentScale enlarges the ImGui theme inside the
    // point-sized window).
    const int min_w = static_cast<int>(number(0, 0));
    const int min_h = static_cast<int>(number(1, 0));
    int w = 0;
    int h = 0;
    SDL_GetWindowSize(host.window, &w, &h);
    const float display_scale = theme::current_scale() > 0.0f ? theme::current_scale() : 1.0f;
    const float font_scale =
        ImGui::GetStyle().FontScaleDpi > 0.0f ? ImGui::GetStyle().FontScaleDpi : display_scale;
    const float effective_scale = std::max(display_scale, font_scale);
    const int effective_w = static_cast<int>(std::floor(static_cast<float>(w) / effective_scale));
    const int effective_h = static_cast<int>(std::floor(static_cast<float>(h) / effective_scale));
    if (effective_w < min_w || effective_h < min_h) {
      log_.push_back("line " + std::to_string(c.line) + ": window size " + std::to_string(w) + "x" +
                     std::to_string(h) + " at scale " + std::to_string(effective_scale) +
                     " (effective " + std::to_string(effective_w) + "x" +
                     std::to_string(effective_h) + ") is smaller than " + std::to_string(min_w) +
                     "x" + std::to_string(min_h) +
                     "; size-gated assertions skipped on this display");
      std::fprintf(
          stderr,
          "donkey ui-test: NOTE window size %dx%d at scale %.2f (effective %dx%d) < %dx%d; "
          "size-gated steps skipped\n",
          w, h, static_cast<double>(effective_scale), effective_w, effective_h, min_w, min_h);
      while (next_ < commands_.size() && commands_[next_].name != "end_require") {
        ++next_;
      }
    }
    return true;
  }
  if (c.name == "assert_visible_rows") {
    // assert_visible_rows Disassembly|Decompiler MIN_ROWS: the code viewport can display at least
    // MIN_ROWS lines without scrolling or resizing (#403).
    const std::string panel = arg(0);
    const int want = static_cast<int>(number(1, 1));
    int got = -1;
    if (panel == "Disassembly") {
      got = workspace.state().disasm_visible_rows;
    } else if (panel == "Decompiler") {
      got = workspace.state().decompiler_visible_rows;
    } else {
      fail(c, "unknown panel '" + panel + "' (expected Disassembly or Decompiler)");
      return true;
    }
    int w = 0;
    int h = 0;
    SDL_GetWindowSize(host.window, &w, &h);
    const float display_scale = theme::current_scale() > 0.0f ? theme::current_scale() : 1.0f;
    const float font_scale =
        ImGui::GetStyle().FontScaleDpi > 0.0f ? ImGui::GetStyle().FontScaleDpi : display_scale;
    const float effective_scale = std::max(display_scale, font_scale);
    log_.push_back(panel + " visible rows at " + std::to_string(w) + "x" + std::to_string(h) +
                   " (scale " + std::to_string(effective_scale) + "): " + std::to_string(got));
    if (got < want) {
      fail(c, panel + " shows " + std::to_string(got) + " visible rows at " + std::to_string(w) +
                  "x" + std::to_string(h) + " (scale " + std::to_string(effective_scale) +
                  "), wanted at least " + std::to_string(want));
    }
    return true;
  }
  if (c.name == "debug_run_to") {
    // Launch the open program under the native debugger and continue to a
    // breakpoint on the named function (static address).
    const std::uint64_t address = workspace.resolve_location(c.rest);
    if (address == 0) {
      fail(c, "no function named '" + c.rest + "'");
      return true;
    }
    workspace.debug_launch_for_testing(address);
    debug_continue_pending_ = true;
    debug_deadline_ = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    debug_command_ = &c;
    return false;
  }
  if (c.name == "debug_terminate") {
    workspace.debug_terminate_for_testing();
    wait_frames_ = 10;
    return false;
  }
  if (c.name == "end_require") {
    return true;
  }
  if (c.name == "assert_graphics_resets") {
    if (host.graphics_resets < static_cast<int>(number(0, 1))) {
      fail(c, "graphics were recreated " + std::to_string(host.graphics_resets) + " times");
    }
    return true;
  }
  if (c.name == "assert_floating" || c.name == "assert_docked") {
    ImGuiWindow* window = ImGui::FindWindowByName(c.rest.c_str());
    if (window == nullptr) {
      fail(c, "no window named '" + c.rest + "'");
      return true;
    }
    const bool docked = window->DockIsActive;
    if (docked != (c.name == "assert_docked")) {
      fail(c, std::string("window is ") + (docked ? "docked" : "floating"));
    }
    return true;
  }
  if (c.name == "assert_gallery_rows_max") {
    const int rows = workspace.gallery().rows_submitted_last_frame;
    const int limit = std::max(sweep_max_rows_, rows);
    if (rows <= 0 || limit > static_cast<int>(number(0, 200))) {
      fail(c, "rows submitted per frame: " + std::to_string(limit));
    }
    return true;
  }
  if (c.name == "assert_gallery_selected") {
    if (workspace.gallery().selected_row != static_cast<long long>(number(0, -1))) {
      fail(c, "selected row " + std::to_string(workspace.gallery().selected_row));
    }
    return true;
  }
  if (c.name == "assert_gallery_scrolled_past") {
    const float row_height = ImGui::GetTextLineHeightWithSpacing();
    if (workspace.gallery().scroll_y < static_cast<float>(number(0, 0)) * row_height) {
      fail(c, "gallery scroll position " + std::to_string(workspace.gallery().scroll_y));
    }
    return true;
  }
  if (c.name == "assert_storage_growth_max") {
    const std::size_t now = imgui_storage_entries();
    const std::size_t growth = now > storage_baseline_ ? now - storage_baseline_ : 0;
    if (growth > static_cast<std::size_t>(number(0, 0))) {
      fail(c, "ImGui persistent storage grew by " + std::to_string(growth) + " entries");
    }
    return true;
  }
  if (c.name == "assert_p95" || c.name == "assert_p99") {
    const auto it = samples_.find(arg(0));
    if (it == samples_.end() || it->second.empty()) {
      fail(c, "no samples recorded for '" + arg(0) + "'");
      return true;
    }
    const double p = c.name == "assert_p95" ? 95.0 : 99.0;
    const double value = percentile(it->second, p);
    // On an emulated machine (the FreeBSD aarch64 CI VM) frame times say
    // nothing about Donkey; the job sets DONKEY_UI_NO_TIMING and the
    // functional assertions still run. The measured value is still printed.
    if (const char* skip = std::getenv("DONKEY_UI_NO_TIMING"); skip != nullptr && *skip != '\0') {
      std::fprintf(stderr,
                   "donkey ui-test: NOTE line %d: timing not checked (DONKEY_UI_NO_TIMING); "
                   "p%.0f %.2f ms, limit %.2f ms\n",
                   c.line, p, value, number(1, 0));
      return true;
    }
    if (value > number(1, 0)) {
      char buffer[96];
      std::snprintf(buffer, sizeof(buffer), "p%.0f %.2f ms exceeds %.2f ms", p, value,
                    number(1, 0));
      fail(c, buffer);
    }
    return true;
  }
  if (c.name == "script_line") {
    // script_line JSON: submit one JSON-RPC request line to the in-app
    // script runner (G31-T2). The rest of the line is the request verbatim.
    const auto runner = workspace.script_runner();
    if (!runner) {
      fail(c, "there is no script runner");
    } else if (c.rest.empty()) {
      fail(c, "script_line needs a JSON-RPC request");
    } else {
      runner->submit_line(c.rest);
    }
    return true;
  }
  if (c.name == "script_file") {
    const auto runner = workspace.script_runner();
    if (!runner) {
      fail(c, "there is no script runner");
    } else {
      runner->submit_file(c.rest);
    }
    return true;
  }
  if (c.name == "script_stop") {
    if (const auto runner = workspace.script_runner()) {
      runner->stop();
    }
    return true;
  }
  if (c.name == "wait_script") {
    // Yield frames until the runner is idle (its worker runs freely while
    // frames pass, which is also what applies any queued ui.* actions).
    waiting_script_ = true;
    waiting_script_command_ = &c;
    script_wait_deadline_ = std::chrono::steady_clock::now() +
                            std::chrono::milliseconds(static_cast<int>(number(0, 30000)));
    return false;
  }
  if (c.name == "assert_script_output") {
    // assert_script_output TEXT: some console line contains TEXT.
    const auto runner = workspace.script_runner();
    std::string joined;
    if (runner) {
      for (const std::string& line : runner->output()) {
        joined += line;
        joined += '\n';
      }
    }
    if (c.rest.empty() || joined.find(c.rest) == std::string::npos) {
      fail(c, "the script console output does not contain '" + c.rest + "'");
    }
    return true;
  }
  if (c.name == "assert_script_idle") {
    const auto runner = workspace.script_runner();
    if (!runner || runner->running()) {
      fail(c, "the script runner is still running");
    }
    return true;
  }
  if (c.name == "assert_no_error") {
    if (auto error = session.take_error(); error.has_value()) {
      fail(c, "session error: " + *error);
    }
    return true;
  }
  fail(c, "unknown command");
  return true;
}

void UiScriptRunner::hover_step(UiTestHost& host) {
  ImGuiWindow* window = ImGui::FindWindowByName(hover_window_.c_str());
  if (window == nullptr) {
    fail(*hover_command_, "no window named " + hover_window_);
    hover_command_ = nullptr;
    return;
  }
  const float left = window->Pos.x;
  const float top = window->Pos.y + window->TitleBarHeight;
  const float width = window->Size.x;
  const float height = window->Size.y - window->TitleBarHeight;
  // One stop per frame: Dear ImGui counts the items sharing the hovered ID in that frame and
  // reports them at the start of the next.
  SDL_Event event{};
  event.type = SDL_EVENT_MOUSE_MOTION;
  event.motion.windowID = SDL_GetWindowID(host.window);
  event.motion.x = left + 4.0f + static_cast<float>(hover_x_);
  event.motion.y = top + 2.0f + static_cast<float>(hover_y_);
  SDL_PushEvent(&event);
  ++hover_stops_;
  hover_x_ += hover_xstep_;
  if (static_cast<float>(hover_x_) >= width - 8.0f) {
    hover_x_ = 0;
    hover_y_ += hover_ystep_;
  }
  if (static_cast<float>(hover_y_) >= height - 4.0f) {
    hover_finishing_ = 3;  // Dear ImGui reports a conflict two frames after the hover
  }
}

void UiScriptRunner::before_frame(UiTestHost& host) {
  if (done_) {
    return;
  }
  if (hover_command_ != nullptr) {
    if (hover_finishing_ == 0) {
      hover_step(host);
      return;
    }
    if (--hover_finishing_ > 0) {
      return;  // let the frames that report the last stops run, with no further motion
    }
    if (hover_conflicts_ > 0) {
      fail(*hover_command_,
           std::to_string(hover_conflicts_) + " of " + std::to_string(hover_stops_) +
               " mouse positions had items with conflicting Dear ImGui IDs in " + hover_window_);
    }
    hover_command_ = nullptr;
  }
  if (measuring_frames_ > 0) {
    if (sweep_frames_ > 0) {
      // Jump across the whole 1M-row table in large, irregular strides.
      GalleryState& gallery = host.workspace->gallery();
      const long long rows = gallery.row_count;
      gallery.scroll_to_row = static_cast<long long>(
          (static_cast<unsigned long long>(sweep_index_) * 7919ULL * 127ULL) %
          static_cast<unsigned long long>(rows));
      if (sweep_index_ == sweep_frames_ - 1) {
        gallery.scroll_to_row = rows - 1;  // and the very end
      }
      ++sweep_index_;
    }
    return;
  }
  if (wait_frames_ > 0) {
    return;
  }
  if (debug_command_ != nullptr) {
    // First stop: the entry point; continue once to reach the breakpoint.
    if (std::chrono::steady_clock::now() > debug_deadline_) {
      fail(*debug_command_, "the debuggee did not stop at the breakpoint in time");
      debug_command_ = nullptr;
    } else if (!host.workspace->debug_stopped_for_testing()) {
      return;
    } else if (debug_continue_pending_) {
      debug_continue_pending_ = false;
      host.workspace->debug_continue_for_testing();
      wait_frames_ = 5;
      return;
    } else {
      debug_command_ = nullptr;
      wait_frames_ = 10;
      return;
    }
  }
  if (screenshot_command_ != nullptr) {
    if (host.screenshots_saved < screenshot_expected_ || !host.screenshot_error.empty()) {
      fail(*screenshot_command_,
           host.screenshot_error.empty() ? "no frame was captured" : host.screenshot_error);
    } else {
      log_.push_back("screenshot saved: " + host.pending_screenshot);
    }
    host.pending_screenshot.clear();
    screenshot_command_ = nullptr;
  }
  if (waiting_pseudocode_) {
    if (host.workspace->pseudocode_ready_for_selection()) {
      waiting_pseudocode_ = false;
    } else if (std::chrono::steady_clock::now() > pseudocode_deadline_) {
      fail(*pseudocode_command_, "the pseudocode did not finish at the deadline");
      waiting_pseudocode_ = false;
    } else {
      return;
    }
  }
  if (waiting_script_) {
    const auto runner = host.workspace->script_runner();
    if (!runner || !runner->running()) {
      waiting_script_ = false;
    } else if (std::chrono::steady_clock::now() > script_wait_deadline_) {
      fail(*waiting_script_command_, "the script runner is still running at the deadline");
      waiting_script_ = false;
    } else {
      return;
    }
  }
  if (waiting_idle_) {
    if (host.session->busy()) {
      if (std::chrono::steady_clock::now() > wait_deadline_) {
        fail(*waiting_command_, "session still busy at the deadline");
        waiting_idle_ = false;
      }
      return;
    }
    waiting_idle_ = false;
  }
  while (next_ < commands_.size() && !done_) {
    const Command& command = commands_[next_++];
    if (!execute(command, host)) {
      return;
    }
  }
  if (next_ >= commands_.size()) {
    done_ = true;
  }
}

void UiScriptRunner::after_frame(UiTestHost& host, double cpu_ms,
                                 std::chrono::steady_clock::time_point submitted) {
  ++frames_;
  if (hover_command_ != nullptr && hover_stops_ > 0) {
    // Dear ImGui reports a conflict two frames after the hover, so a report in the first two
    // frames after the first motion belongs to a position before the sweep. Frames are counted
    // from the first motion, not stops: a sweep of one or two stops is still checked at its drain
    // frames.
    ++hover_frames_;
    if (hover_frames_ >= 3 && ImGui::GetCurrentContext() != nullptr &&
        ImGui::GetCurrentContext()->DebugDrawIdConflictsId != 0) {
      ++hover_conflicts_;
    }
  }
  samples_["frame"].push_back(cpu_ms);
  const auto now = std::chrono::steady_clock::now();
  if (frames_ > 1) {
    // Includes present / vsync / display-server time: environment-dependent.
    samples_["frame_interval"].push_back(
        std::chrono::duration<double, std::milli>(now - last_frame_end_).count());
  }
  last_frame_end_ = now;
  for (const auto& pushed : pending_inputs_) {
    const double latency = std::chrono::duration<double, std::milli>(submitted - pushed).count();
    samples_["input"].push_back(latency);
    if (load_stop_ && !load_stop_->load()) {
      samples_["input_under_load"].push_back(latency);
    }
  }
  pending_inputs_.clear();
  if (measuring_frames_ > 0) {
    samples_[measuring_label_].push_back(cpu_ms);
    if (sweep_frames_ > 0) {
      sweep_max_rows_ =
          std::max(sweep_max_rows_, host.workspace->gallery().rows_submitted_last_frame);
    }
    if (--measuring_frames_ == 0) {
      sweep_frames_ = 0;
    }
  }
  if (wait_frames_ > 0) {
    --wait_frames_;
  }
}

bool UiScriptRunner::write_report(const std::string& path, const UiTestHost& host) const {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) {
    return false;
  }
  out << "{\n  \"schema\": \"donkey.ui_report.v1\",\n";
  out << "  \"renderer\": \"" << host.renderer_name << "\",\n";
  out << "  \"frames\": " << frames_ << ",\n";
  out << "  \"graphics_resets\": " << host.graphics_resets << ",\n";
  out << "  \"note\": \"frame = ms from NewFrame to draw submission; input = ms from "
         "SDL_PushEvent to submission of the frame that consumed it; frame_interval = ms "
         "between frames including present, vsync and the display server "
         "(environment-dependent)\",\n";
  out << "  \"measurements\": {";
  bool first = true;
  char buffer[256];
  for (const auto& [label, values] : samples_) {
    if (values.empty()) {
      continue;
    }
    std::snprintf(buffer, sizeof(buffer),
                  "%s\n    \"%s\": {\"count\": %zu, \"p50\": %.3f, \"p95\": %.3f, \"p99\": %.3f, "
                  "\"max\": %.3f}",
                  first ? "" : ",", label.c_str(), values.size(), percentile(values, 50),
                  percentile(values, 95), percentile(values, 99),
                  *std::max_element(values.begin(), values.end()));
    out << buffer;
    first = false;
  }
  out << "\n  },\n  \"log\": [";
  for (std::size_t i = 0; i < log_.size(); ++i) {
    out << (i == 0 ? "\n" : ",\n") << "    \"" << log_[i] << "\"";
  }
  out << "\n  ],\n  \"failures\": [";
  for (std::size_t i = 0; i < failures_.size(); ++i) {
    std::string escaped;
    for (char ch : failures_[i]) {
      if (ch == '"' || ch == '\\') {
        escaped.push_back('\\');
      }
      escaped.push_back(ch);
    }
    out << (i == 0 ? "\n" : ",\n") << "    \"" << escaped << "\"";
  }
  out << "\n  ]\n}\n";
  return static_cast<bool>(out);
}

}  // namespace donkey::ui
