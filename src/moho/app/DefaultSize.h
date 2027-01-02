// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <string_view>

namespace moho
{
  /**
   * @brief Width and height of a display, a window's client area or a picture; `0` where not known.
   */
  struct ScreenExtent
  {
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr bool Known() const noexcept
    {
      return width > 0 && height > 0;
    }

    friend constexpr bool operator==(const ScreenExtent&, const ScreenExtent&) noexcept = default;
  };

  /**
   * @brief The size the game takes where neither the player nor the display gives one, in pixels.
   */
  inline constexpr ScreenExtent kDefaultScreen{1920, 1080};

  /**
   * @brief The smallest size `/fullscreen` and `/dualhead` take and Resolution lists, in pixels: the interface has
   * no layout for less.
   * @note Not the default: 1280x800 stays a valid choice.
   */
  inline constexpr ScreenExtent kSmallestScreen{1024, 768};

  /**
   * @brief What a new window leaves free on each axis for its border, its title bar and some of the desktop, in window
   * units.
   */
  inline constexpr int kWindowFrameRoom = 80;

  /**
   * @brief The height of a window's title bar on macOS, in window units; a window there has no other border.
   */
  inline constexpr int kTitleBarHeight = 28;

  /**
   * @brief The size of a full screen nobody chose one for.
   * @param display The display's own size in pixels, or unknown.
   * @return The display's own size; kDefaultScreen where no display is known.
   */
  [[nodiscard]] constexpr ScreenExtent DefaultFullscreenSize(
    const ScreenExtent display
  ) noexcept
  {
    return display.Known() ? display : kDefaultScreen;
  }

  /**
   * @brief The client size of a window nobody chose one for, so that the whole frame fits on the display.
   * @param wanted The size to take where it fits, in window units (`wnd_DefaultCreateWidth`,
   * `wnd_DefaultCreateHeight`).
   * @param usable The display without its task bar, Dock and menu bar, in window units, or unknown.
   * @param pixelsPerUnit Pixels in a window unit: 2 on a Retina display, where macOS measures windows in points, 1 on
   * Windows. The window so covers as much of a Retina display as of another one of its size.
   * @return The size in pixels, the unit of every size the engine keeps; at least kSmallestScreen.
   */
  [[nodiscard]] inline ScreenExtent DefaultWindowSize(
    const ScreenExtent wanted,
    const ScreenExtent usable,
    const float pixelsPerUnit
  ) noexcept
  {
    const float density = pixelsPerUnit > 0.0f ? pixelsPerUnit : 1.0f;
    const auto side = [&](const int wantedSide, const int usableSide, const int smallest) {
      const int units = usable.Known() ? std::min(wantedSide, usableSide - kWindowFrameRoom) : wantedSide;
      return std::max(smallest, static_cast<int>(std::lround(static_cast<float>(units) * density)));
    };
    return {
      side(wanted.width, usable.width, kSmallestScreen.width),
      side(wanted.height, usable.height, kSmallestScreen.height),
    };
  }

  /**
   * @brief A saved window's client size on the display it opens on: as saved, or on an axis where it is larger than
   * the display has free, that with room for its frame.
   * @param saved,usable,pixelsPerUnit As DefaultWindowSize has them.
   */
  [[nodiscard]] inline ScreenExtent CutToDisplay(
    const ScreenExtent saved,
    const ScreenExtent usable,
    const float pixelsPerUnit
  ) noexcept
  {
    if (!usable.Known()) {
      return saved;
    }
    const float density = pixelsPerUnit > 0.0f ? pixelsPerUnit : 1.0f;
    const auto side = [density](const int savedSide, const int usableSide, const int frame, const int smallest) {
      const auto inPixels = [density](const int units) {
        return static_cast<int>(static_cast<float>(units) * density);
      };
      return savedSide <= inPixels(usableSide - frame) ? savedSide
                                                       : std::max(smallest, inPixels(usableSide - kWindowFrameRoom));
    };
    return {
      side(saved.width, usable.width, 0, kSmallestScreen.width),
      side(saved.height, usable.height, kTitleBarHeight, kSmallestScreen.height),
    };
  }

  /**
   * @brief Whether the heads this start made are one head: the live count.
   */
  [[nodiscard]] constexpr bool OneHeadMade(
    const int headsMade
  ) noexcept
  {
    return headsMade == 1;
  }

  /**
   * @brief Where one side of a window starts, so that it is in the middle of a display.
   * @param start,length The display on this axis, in window units.
   * @param pixels The window's side in pixels.
   * @param pixelsPerUnit Pixels in a window unit of that display.
   */
  [[nodiscard]] inline int CentredStart(
    const int start,
    const int length,
    const int pixels,
    const float pixelsPerUnit
  ) noexcept
  {
    const float density = pixelsPerUnit > 0.0f ? pixelsPerUnit : 1.0f;
    return start + (length - static_cast<int>(std::lround(static_cast<float>(pixels) / density))) / 2;
  }
} // namespace moho
