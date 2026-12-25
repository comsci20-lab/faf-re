// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace platform::tools
{
  /**
   * Added in our engine implementation (issue #593): the owner a developer window has now. On macOS SDL attaches an
   * owned window as an AppKit child window, and AppKit puts a child window on screen as it is attached, hidden or not.
   * `givenMinimizesOnFocusLoss`: the owner is one that is minimized as soon as another window takes the keyboard (full
   * screen in a display mode of its own). The system hides an owned window with its owner, so opening the log window
   * made it and the game go away; it stands alone until the owner stays up again.
   */
  template <class Window>
  [[nodiscard]] constexpr Window* OwnerNow(
    const bool shown,
    Window* const given,
    Window* const current,
    const bool givenMinimizesOnFocusLoss = false
  ) noexcept
  {
    if (givenMinimizesOnFocusLoss) {
      return nullptr;
    }
    if (shown) {
      return given;
    }
    return current == given ? current : nullptr;
  }
} // namespace platform::tools
