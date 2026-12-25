// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  /**
   * Added in our engine implementation: whether a window size from the profile (Windows.Main.width and height) can be
   * one the player made: it has an area, and it is no larger than all displays together (a window may span them). A
   * profile was seen to hold one more than twice as high as its only display.
   */
  [[nodiscard]] constexpr bool IsWindowSizeOnDesktop(
    const int width,
    const int height,
    const int desktopWidth,
    const int desktopHeight
  ) noexcept
  {
    return width > 0 && height > 0 && width <= desktopWidth && height <= desktopHeight;
  }
} // namespace moho
