#pragma once

// Configurable keyboard map for the desktop workbench (#125).
// Pure and ImGui-free (lives in `donkey_session`) so chord parsing, conflict
// rejection, serialization, and default RE bindings are unit-tested headless.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "donkey/core/result.h"

namespace donkey::ui {

enum class KeyCode : std::uint16_t {
  None = 0,
  A,
  B,
  C,
  D,
  E,
  F,
  G,
  H,
  I,
  J,
  K,
  L,
  M,
  N,
  O,
  P,
  Q,
  R,
  S,
  T,
  U,
  V,
  W,
  X,
  Y,
  Z,
  F1,
  F2,
  F3,
  F4,
  F5,
  F6,
  F7,
  F8,
  F9,
  F10,
  F11,
  F12,
  Semicolon,
  Space,
  Escape,
  Tab,
  Left,
  Right,
  Up,
  Down,
};

struct KeyChord {
  KeyCode key = KeyCode::None;
  bool shortcut = false;  ///< Ctrl on Windows/Linux, Cmd on macOS (`ImGuiMod_Shortcut`).
  bool alt = false;
  bool shift = false;

  bool operator==(const KeyChord&) const noexcept = default;
};

enum class KeyAction : std::uint8_t {
  Undo = 0,
  Redo,
  ToggleBookmark,
  CommandPalette,
  NavigateBack,
  NavigateForward,
  GoTo,
  Rename,
  Comment,
  MakeCode,
  MakeData,
  EditDataRange,
  DefineString,
  DefineString16,
  Undefine,
  ShowXrefs,
  ShowTypes,
  ShowDecompiler,
  ToggleGraph,
  Count,
};

inline constexpr std::size_t kKeyActionCount = static_cast<std::size_t>(KeyAction::Count);

[[nodiscard]] const char* key_action_id(KeyAction action) noexcept;
[[nodiscard]] bool parse_key_action(std::string_view text, KeyAction& out) noexcept;
[[nodiscard]] const char* key_code_name(KeyCode code) noexcept;
[[nodiscard]] bool parse_key_code(std::string_view text, KeyCode& out) noexcept;

[[nodiscard]] std::string format_key_chord(const KeyChord& chord);
[[nodiscard]] Result<KeyChord> parse_key_chord(std::string_view text);

/// The chord as a menu shows it: `format_key_chord`, with "Cmd" for "Ctrl" on Apple systems.
[[nodiscard]] std::string shortcut_label(const KeyChord& chord, bool apple);

/// The File menu's chords. They are fixed: the configurable map holds the analysis actions.
inline constexpr KeyChord kOpenFileChord{KeyCode::O, true, false, false};
inline constexpr KeyChord kSaveProjectChord{KeyCode::S, true, false, false};
inline constexpr KeyChord kQuitChord{KeyCode::Q, true, false, false};

class Keymap {
 public:
  [[nodiscard]] static Keymap defaults() noexcept;

  [[nodiscard]] KeyChord chord(KeyAction action) const noexcept {
    const auto index = static_cast<std::size_t>(action);
    return index < kKeyActionCount ? bindings_[index] : KeyChord{};
  }

  /// Rebind `action` to `chord`, rejecting `KeyCode::None` (`keymap.invalid_chord`)
  /// and chords already bound to another action (`keymap.conflict`).
  [[nodiscard]] VoidResult rebind(KeyAction action, KeyChord chord);

 private:
  friend Result<Keymap> parse_keymap(std::string_view text);
  std::array<KeyChord, kKeyActionCount> bindings_{};
};

[[nodiscard]] std::string serialize_keymap(const Keymap& keymap);
[[nodiscard]] Result<Keymap> parse_keymap(std::string_view text);

}  // namespace donkey::ui
