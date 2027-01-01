#include "keymap.h"

#include <cctype>
#include <string>
#include <string_view>

namespace donkey::ui {
namespace {

struct ActionName {
  KeyAction action;
  const char* id;
};

constexpr std::array<ActionName, kKeyActionCount> kActionNames = {{
    {KeyAction::Undo, "undo"},
    {KeyAction::Redo, "redo"},
    {KeyAction::ToggleBookmark, "toggle_bookmark"},
    {KeyAction::CommandPalette, "command_palette"},
    {KeyAction::NavigateBack, "navigate_back"},
    {KeyAction::NavigateForward, "navigate_forward"},
    {KeyAction::GoTo, "go_to"},
    {KeyAction::Rename, "rename"},
    {KeyAction::Comment, "comment"},
    {KeyAction::MakeCode, "make_code"},
    {KeyAction::MakeData, "make_data"},
    {KeyAction::EditDataRange, "edit_data_range"},
    {KeyAction::DefineString, "define_string"},
    {KeyAction::DefineString16, "define_string16"},
    {KeyAction::Undefine, "undefine"},
    {KeyAction::ShowXrefs, "show_xrefs"},
    {KeyAction::ShowTypes, "show_types"},
    {KeyAction::ShowDecompiler, "show_decompiler"},
    {KeyAction::ToggleGraph, "toggle_graph"},
}};

struct CodeName {
  KeyCode code;
  const char* name;
};

constexpr std::array<CodeName, 46> kCodeNames = {{
    {KeyCode::A, "A"},         {KeyCode::B, "B"},           {KeyCode::C, "C"},
    {KeyCode::D, "D"},         {KeyCode::E, "E"},           {KeyCode::F, "F"},
    {KeyCode::G, "G"},         {KeyCode::H, "H"},           {KeyCode::I, "I"},
    {KeyCode::J, "J"},         {KeyCode::K, "K"},           {KeyCode::L, "L"},
    {KeyCode::M, "M"},         {KeyCode::N, "N"},           {KeyCode::O, "O"},
    {KeyCode::P, "P"},         {KeyCode::Q, "Q"},           {KeyCode::R, "R"},
    {KeyCode::S, "S"},         {KeyCode::T, "T"},           {KeyCode::U, "U"},
    {KeyCode::V, "V"},         {KeyCode::W, "W"},           {KeyCode::X, "X"},
    {KeyCode::Y, "Y"},         {KeyCode::Z, "Z"},           {KeyCode::F1, "F1"},
    {KeyCode::F2, "F2"},       {KeyCode::F3, "F3"},         {KeyCode::F4, "F4"},
    {KeyCode::F5, "F5"},       {KeyCode::F6, "F6"},         {KeyCode::F7, "F7"},
    {KeyCode::F8, "F8"},       {KeyCode::F9, "F9"},         {KeyCode::F10, "F10"},
    {KeyCode::F11, "F11"},     {KeyCode::F12, "F12"},       {KeyCode::Semicolon, ";"},
    {KeyCode::Space, "Space"}, {KeyCode::Escape, "Escape"}, {KeyCode::Tab, "Tab"},
    {KeyCode::Left, "Left"},   {KeyCode::Right, "Right"},   {KeyCode::Up, "Up"},
    {KeyCode::Down, "Down"},
}};

std::string trim(std::string_view text) {
  std::size_t start = 0;
  while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
    ++start;
  }
  std::size_t end = text.size();
  while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
    --end;
  }
  return std::string(text.substr(start, end - start));
}

std::string lowercase(std::string_view text) {
  std::string out(text);
  for (char& ch : out) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return out;
}

}  // namespace

const char* key_action_id(KeyAction action) noexcept {
  for (const ActionName& entry : kActionNames) {
    if (entry.action == action) {
      return entry.id;
    }
  }
  return "";
}

bool parse_key_action(std::string_view text, KeyAction& out) noexcept {
  const std::string lower = lowercase(trim(text));
  for (const ActionName& entry : kActionNames) {
    if (lower == entry.id) {
      out = entry.action;
      return true;
    }
  }
  return false;
}

const char* key_code_name(KeyCode code) noexcept {
  for (const CodeName& entry : kCodeNames) {
    if (entry.code == code) {
      return entry.name;
    }
  }
  return "";
}

bool parse_key_code(std::string_view text, KeyCode& out) noexcept {
  const std::string lower = lowercase(trim(text));
  if (lower == "semicolon") {
    out = KeyCode::Semicolon;
    return true;
  }
  if (lower == "esc") {
    out = KeyCode::Escape;
    return true;
  }
  for (const CodeName& entry : kCodeNames) {
    if (lower == lowercase(entry.name)) {
      out = entry.code;
      return true;
    }
  }
  return false;
}

std::string format_key_chord(const KeyChord& chord) {
  if (chord.key == KeyCode::None) {
    return "";
  }
  std::string out;
  if (chord.shortcut) {
    out += "Ctrl+";
  }
  if (chord.alt) {
    out += "Alt+";
  }
  if (chord.shift) {
    out += "Shift+";
  }
  out += key_code_name(chord.key);
  return out;
}

std::string shortcut_label(const KeyChord& chord, bool apple) {
  std::string out = format_key_chord(chord);
  if (apple && chord.shortcut) {
    out.replace(0, 4, "Cmd");
  }
  return out;
}

Result<KeyChord> parse_key_chord(std::string_view text) {
  const std::string cleaned = trim(text);
  if (cleaned.empty()) {
    return Diagnostic::make(Status::InvalidInput, "keymap.invalid_chord", "key chord is empty");
  }
  KeyChord chord;
  std::size_t pos = 0;
  while (pos <= cleaned.size()) {
    const std::size_t plus = cleaned.find('+', pos);
    const std::string part =
        trim(plus == std::string::npos ? std::string_view(cleaned).substr(pos)
                                       : std::string_view(cleaned).substr(pos, plus - pos));
    if (part.empty()) {
      return Diagnostic::make(Status::InvalidInput, "keymap.invalid_chord",
                              "key chord contains an empty token: " + cleaned);
    }
    const std::string lower = lowercase(part);
    if (lower == "ctrl" || lower == "cmd" || lower == "shortcut") {
      chord.shortcut = true;
    } else if (lower == "alt") {
      chord.alt = true;
    } else if (lower == "shift") {
      chord.shift = true;
    } else {
      KeyCode code = KeyCode::None;
      if (chord.key != KeyCode::None || !parse_key_code(part, code)) {
        return Diagnostic::make(Status::InvalidInput, "keymap.invalid_chord",
                                "unknown or duplicate key token '" + part + "' in " + cleaned);
      }
      chord.key = code;
    }
    if (plus == std::string::npos) {
      break;
    }
    pos = plus + 1;
  }
  if (chord.key == KeyCode::None) {
    return Diagnostic::make(Status::InvalidInput, "keymap.invalid_chord",
                            "key chord is missing a key: " + cleaned);
  }
  return chord;
}

Keymap Keymap::defaults() noexcept {
  Keymap map;
  map.bindings_[static_cast<std::size_t>(KeyAction::Undo)] = {KeyCode::Z, true, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::Redo)] = {KeyCode::Z, true, false, true};
  map.bindings_[static_cast<std::size_t>(KeyAction::ToggleBookmark)] = {KeyCode::B, true, false,
                                                                        false};
  map.bindings_[static_cast<std::size_t>(KeyAction::CommandPalette)] = {KeyCode::P, true, false,
                                                                        true};
  map.bindings_[static_cast<std::size_t>(KeyAction::NavigateBack)] = {KeyCode::Left, false, true,
                                                                      false};
  map.bindings_[static_cast<std::size_t>(KeyAction::NavigateForward)] = {KeyCode::Right, false,
                                                                         true, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::GoTo)] = {KeyCode::G, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::Rename)] = {KeyCode::N, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::Comment)] = {KeyCode::Semicolon, false, false,
                                                                 false};
  map.bindings_[static_cast<std::size_t>(KeyAction::MakeCode)] = {KeyCode::C, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::MakeData)] = {KeyCode::D, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::EditDataRange)] = {KeyCode::D, false, false,
                                                                       true};
  map.bindings_[static_cast<std::size_t>(KeyAction::DefineString)] = {KeyCode::A, false, false,
                                                                      false};
  map.bindings_[static_cast<std::size_t>(KeyAction::DefineString16)] = {KeyCode::W, false, false,
                                                                        false};
  map.bindings_[static_cast<std::size_t>(KeyAction::Undefine)] = {KeyCode::U, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::ShowXrefs)] = {KeyCode::X, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::ShowTypes)] = {KeyCode::Y, false, false, false};
  map.bindings_[static_cast<std::size_t>(KeyAction::ShowDecompiler)] = {KeyCode::F5, false, false,
                                                                        false};
  map.bindings_[static_cast<std::size_t>(KeyAction::ToggleGraph)] = {KeyCode::Space, false, false,
                                                                     false};
  return map;
}

namespace {

constexpr KeyChord kReservedChords[] = {
    kOpenFileChord,
    kSaveProjectChord,
    kQuitChord,
    KeyChord{KeyCode::G, true, false, false},
    KeyChord{KeyCode::Escape, false, false, false},
};

bool is_reserved_chord(const KeyChord& chord) noexcept {
  for (const KeyChord& reserved : kReservedChords) {
    if (reserved == chord) {
      return true;
    }
  }
  return false;
}

}  // namespace

VoidResult Keymap::rebind(KeyAction action, KeyChord chord) {
  const auto index = static_cast<std::size_t>(action);
  if (index >= kKeyActionCount || chord.key == KeyCode::None) {
    return Diagnostic::make(Status::InvalidInput, "keymap.invalid_chord",
                            "cannot bind invalid action or empty key chord");
  }
  if (is_reserved_chord(chord)) {
    return Diagnostic::make(Status::InvalidInput, "keymap.conflict",
                            "chord " + format_key_chord(chord) + " is reserved");
  }
  for (std::size_t i = 0; i < kKeyActionCount; ++i) {
    if (i != index && bindings_[i] == chord) {
      return Diagnostic::make(Status::InvalidInput, "keymap.conflict",
                              "chord " + format_key_chord(chord) + " is already bound to " +
                                  key_action_id(static_cast<KeyAction>(i)));
    }
  }
  bindings_[index] = chord;
  return {};
}

std::string serialize_keymap(const Keymap& keymap) {
  std::string out;
  for (const ActionName& entry : kActionNames) {
    out += entry.id;
    out += " = ";
    out += format_key_chord(keymap.chord(entry.action));
    out.push_back('\n');
  }
  return out;
}

Result<Keymap> parse_keymap(std::string_view text) {
  Keymap map = Keymap::defaults();
  std::array<std::size_t, kKeyActionCount> line_for{};
  std::array<bool, kKeyActionCount> overridden{};
  std::size_t pos = 0;
  std::size_t line_no = 0;
  while (pos <= text.size()) {
    ++line_no;
    const std::size_t nl = text.find('\n', pos);
    const std::string line =
        trim(nl == std::string_view::npos ? text.substr(pos) : text.substr(pos, nl - pos));
    if (!line.empty() && line.front() != '#') {
      const std::size_t eq = line.find('=');
      if (eq == std::string::npos) {
        return Diagnostic::make(Status::InvalidInput, "keymap.parse_error",
                                "line " + std::to_string(line_no) + ": expected action = chord");
      }
      KeyAction action = KeyAction::Undo;
      if (!parse_key_action(std::string_view(line).substr(0, eq), action)) {
        return Diagnostic::make(Status::InvalidInput, "keymap.unknown_action",
                                "line " + std::to_string(line_no) + ": unknown action '" +
                                    trim(std::string_view(line).substr(0, eq)) + "'");
      }
      auto chord = parse_key_chord(std::string_view(line).substr(eq + 1));
      if (!chord) {
        return Diagnostic::make(
            chord.diagnostic().status, chord.diagnostic().code,
            "line " + std::to_string(line_no) + ": " + chord.diagnostic().message);
      }
      if (is_reserved_chord(chord.value())) {
        return Diagnostic::make(Status::InvalidInput, "keymap.conflict",
                                "line " + std::to_string(line_no) + ": chord " +
                                    format_key_chord(chord.value()) + " is reserved");
      }
      const auto index = static_cast<std::size_t>(action);
      if (overridden[index]) {
        return Diagnostic::make(
            Status::InvalidInput, "keymap.conflict",
            "line " + std::to_string(line_no) + ": duplicate binding for " + key_action_id(action));
      }
      overridden[index] = true;
      line_for[index] = line_no;
      map.bindings_[index] = chord.value();
    }
    if (nl == std::string_view::npos) {
      break;
    }
    pos = nl + 1;
  }
  for (std::size_t i = 0; i < kKeyActionCount; ++i) {
    for (std::size_t j = i + 1; j < kKeyActionCount; ++j) {
      if (map.bindings_[i] == map.bindings_[j]) {
        const std::size_t blame = std::max(line_for[i], line_for[j]);
        return Diagnostic::make(
            Status::InvalidInput, "keymap.conflict",
            (blame > 0 ? "line " + std::to_string(blame) + ": " : std::string()) + "chord " +
                format_key_chord(map.bindings_[i]) + " is bound to both " +
                key_action_id(static_cast<KeyAction>(i)) + " and " +
                key_action_id(static_cast<KeyAction>(j)));
      }
    }
  }
  return map;
}

}  // namespace donkey::ui
