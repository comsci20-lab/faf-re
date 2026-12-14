// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace platform::tools
{
  /**
   * Engine addition (issue #593): the owner a developer window has now. On macOS SDL attaches an owned window as an
   * AppKit child window, and AppKit puts a child window on screen as it is attached, hidden or not. So a shown window
   * has the owner it was given (`given`, none when that window is gone), and a hidden one keeps the owner it has
   * (`current`) only when that is still the one given: it takes a new owner when it is shown.
   */
  template <class Window>
  [[nodiscard]] constexpr Window* OwnerNow(
    const bool shown,
    Window* const given,
    Window* const current
  ) noexcept
  {
    if (shown) {
      return given;
    }
    return current == given ? current : nullptr;
  }
} // namespace platform::tools
