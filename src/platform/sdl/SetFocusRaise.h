// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace platform::window::sdl
{
  /**
   * Engine addition (issue #594): whether the Win32 shim's SetFocus raises `window`. Win32's SetFocus moves the
   * keyboard focus among the process's own windows and never brings a background application forward; SDL_RaiseWindow
   * activates the whole application on macOS. So it raises a window only while one of the process's windows holds the
   * keyboard focus (`keyboardFocus`, SDL_GetKeyboardFocus), and leaves the player's other application in front; the
   * shim records the focus only when it raises.
   */
  [[nodiscard]] constexpr bool SetFocusRaises(
    const void* const window,
    const void* const keyboardFocus
  ) noexcept
  {
    return window != nullptr && keyboardFocus != nullptr;
  }

  /**
   * Engine addition (issue #594): the Win32 shim's focus hook. It asks the window system to raise `window` (`raise`,
   * SDL_RaiseWindow) only when SetFocusRaises allows it, and returns whether it did, so SetFocus records the window
   * only then.
   */
  template <class Raise>
  bool FocusWindow(
    void* const window,
    const void* const keyboardFocus,
    Raise&& raise
  )
  {
    const bool raises = SetFocusRaises(window, keyboardFocus);
    if (raises) {
      raise(window);
    }
    return raises;
  }
} // namespace platform::window::sdl
