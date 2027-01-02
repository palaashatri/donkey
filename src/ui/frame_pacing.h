#pragma once

// When the desktop main loop may sleep for input instead of drawing the next frame.

namespace donkey::ui {

/// Frames drawn after the last input before the loop waits, so hover and layout settle.
inline constexpr int kQuietFramesBeforeWait = 3;
/// Short poll wait while asynchronous UI work (decompile, search, diff, emulate, script runner,
/// patch export, or live debugger) is active so results appear promptly without mouse input while
/// keeping draw-fingerprint skipping enabled.
inline constexpr int kBackgroundWaitMs = 50;
/// The longest wait when completely idle. A frame is still built when it ends so background
/// results and blinking cursors cannot go stale.
inline constexpr int kIdleWaitMs = 250;

/// Milliseconds to wait for an event before the next frame; 0 draws at once.
[[nodiscard]] constexpr int frame_wait_ms(int quiet_frames, bool busy, bool scripted,
                                          bool background_active = false) noexcept {
  if (scripted || busy || quiet_frames <= kQuietFramesBeforeWait) {
    return 0;
  }
  return background_active ? kBackgroundWaitMs : kIdleWaitMs;
}

}  // namespace donkey::ui
