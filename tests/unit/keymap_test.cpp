#include "keymap.h"
#include "frame_pacing.h"

#include <gtest/gtest.h>

#include <set>
#include <string>

namespace donkey::ui {
namespace {

TEST(Keymap, DefaultsCoverAllActionsWithoutConflictsAndRoundTrip) {
  const Keymap map = Keymap::defaults();
  std::set<std::string> seen;
  for (std::size_t i = 0; i < kKeyActionCount; ++i) {
    const auto action = static_cast<KeyAction>(i);
    const KeyChord chord = map.chord(action);
    EXPECT_NE(chord.key, KeyCode::None) << key_action_id(action);
    const std::string text = format_key_chord(chord);
    EXPECT_FALSE(text.empty()) << key_action_id(action);
    EXPECT_TRUE(seen.insert(text).second) << "duplicate default chord " << text;
    auto parsed = parse_key_chord(text);
    ASSERT_TRUE(parsed.has_value()) << text;
    EXPECT_EQ(parsed.value(), chord);
  }
  EXPECT_EQ(format_key_chord(map.chord(KeyAction::ShowXrefs)), "X");
  EXPECT_EQ(format_key_chord(map.chord(KeyAction::ShowTypes)), "Y");
  EXPECT_EQ(format_key_chord(map.chord(KeyAction::ShowDecompiler)), "F5");
  EXPECT_EQ(format_key_chord(map.chord(KeyAction::ToggleGraph)), "Space");

  const std::string text = "# comment\n\n" + serialize_keymap(map);
  auto reloaded = parse_keymap(text);
  ASSERT_TRUE(reloaded.has_value()) << reloaded.diagnostic().message;
  for (std::size_t i = 0; i < kKeyActionCount; ++i) {
    const auto action = static_cast<KeyAction>(i);
    EXPECT_EQ(reloaded.value().chord(action), map.chord(action));
  }
}

TEST(Keymap, RejectsConflictsUnknownActionsAndBadChords) {
  Keymap map = Keymap::defaults();
  auto conflict = map.rebind(KeyAction::ShowXrefs, map.chord(KeyAction::Rename));
  ASSERT_FALSE(conflict.has_value());
  EXPECT_EQ(conflict.diagnostic().code, "keymap.conflict");

  auto empty = map.rebind(KeyAction::ShowXrefs, KeyChord{});
  ASSERT_FALSE(empty.has_value());
  EXPECT_EQ(empty.diagnostic().code, "keymap.invalid_chord");

  auto ok_rebind = parse_keymap("show_xrefs = Ctrl+Alt+X\n");
  ASSERT_TRUE(ok_rebind.has_value()) << ok_rebind.diagnostic().message;
  EXPECT_EQ(format_key_chord(ok_rebind.value().chord(KeyAction::ShowXrefs)), "Ctrl+Alt+X");

  EXPECT_EQ(parse_keymap("no_such_action = Q\n").diagnostic().code, "keymap.unknown_action");
  EXPECT_EQ(parse_keymap("rename = Ctrl+\n").diagnostic().code, "keymap.invalid_chord");
  EXPECT_EQ(parse_keymap("rename = N\nshow_xrefs = N\n").diagnostic().code, "keymap.conflict");
  EXPECT_EQ(parse_keymap("malformed line\n").diagnostic().code, "keymap.parse_error");
  EXPECT_EQ(parse_keymap("rename = Ctrl+O\n").diagnostic().code, "keymap.conflict");
  EXPECT_EQ(parse_keymap("rename = Escape\n").diagnostic().code, "keymap.conflict");
  auto swapped = parse_keymap("rename = C\nmake_code = N\n");
  ASSERT_TRUE(swapped.has_value()) << swapped.diagnostic().message;
  EXPECT_EQ(format_key_chord(swapped.value().chord(KeyAction::Rename)), "C");
  EXPECT_EQ(format_key_chord(swapped.value().chord(KeyAction::MakeCode)), "N");
}

TEST(Keymap, ShortcutLabelsFollowThePlatform) {
  const Keymap map = Keymap::defaults();
  EXPECT_EQ(shortcut_label(kOpenFileChord, false), "Ctrl+O");
  EXPECT_EQ(shortcut_label(kOpenFileChord, true), "Cmd+O");
  EXPECT_EQ(shortcut_label(map.chord(KeyAction::Redo), false), "Ctrl+Shift+Z");
  EXPECT_EQ(shortcut_label(map.chord(KeyAction::Redo), true), "Cmd+Shift+Z");
  EXPECT_EQ(shortcut_label(map.chord(KeyAction::NavigateBack), true), "Alt+Left");
}

TEST(FramePacing, TheLoopWaitsOnlyWhenNothingIsHappening) {
  EXPECT_EQ(frame_wait_ms(0, false, false), 0);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait, false, false), 0);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, false, false), kIdleWaitMs);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, false, false, false), kIdleWaitMs);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, false, false, true), kBackgroundWaitMs);
  EXPECT_GT(kBackgroundWaitMs, 0);
  EXPECT_LT(kBackgroundWaitMs, kIdleWaitMs);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, true, false), 0);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, true, false, true), 0);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, false, true), 0);
  EXPECT_EQ(frame_wait_ms(kQuietFramesBeforeWait + 1, false, true, true), 0);
}

}  // namespace
}  // namespace donkey::ui
