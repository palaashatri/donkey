#pragma once

// When the desktop main loop may sleep for input instead of drawing the next frame.

namespace donkey::ui {

/// Frames drawn after the last input before the loop waits, so hover and layout settle.
inline constexpr int kQuietFramesBeforeWait = 3;
/// The longest wait. A frame is drawn when it ends, so background results (decompile, debugger
/// stops, script output) appear without any input.
inline constexpr int kIdleWaitMs = 250;

/// Milliseconds to wait for an event before the next frame; 0 draws at once.
[[nodiscard]] constexpr int frame_wait_ms(int quiet_frames, bool busy, bool scripted) noexcept {
  return !scripted && !busy && quiet_frames > kQuietFramesBeforeWait ? kIdleWaitMs : 0;
}

}  // namespace donkey::ui
