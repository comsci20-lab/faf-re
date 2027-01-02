// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>

#include "platform/Window.h"

namespace platform::window
{
  /**
   * @brief The rate in the key of a picture size (`1920,1080,60`), which the display's own does not have to match.
   *
   * A key is saved with the profile, so it stays the same when the display gets another rate. 60 is what the game's own
   * default has. Only for a display that is never switched: elsewhere a key may still be asked for as a mode.
   */
  inline constexpr int kPictureSizeRate = 60;

  /**
   * @brief The sizes to choose the picture from where the game leaves the display's mode alone: the 3D picture on macOS
   * (ChangesDisplayMode), the whole one where the device fits it into the window (moho::APP_FitsResolution).
   * @param modes The display's modes.
   * @param chosen The size the profile holds, with its rate, or none (0, 0). It is listed under its own key, also when
   * the display has no such mode: the options show a choice only when its key is in the list.
   * @param mayBeSwitchedTo Direct3D 9, `wnd_SwitchDisplayMode` or an older build of the game may switch the display to
   * a saved size after all. Its key then has the rate of the display's first mode of that size.
   * @return Each size once, in pixels, widest first, then highest, the others at kPictureSizeRate or at that rate.
   */
  [[nodiscard]] inline std::vector<DisplayMode> PictureSizes(
    const std::vector<DisplayMode>& modes,
    const DisplayMode& chosen,
    const bool mayBeSwitchedTo = false
  )
  {
    std::vector<DisplayMode> sizes;
    if (chosen.width > 0 && chosen.height > 0) {
      sizes.push_back(DisplayMode{chosen.width, chosen.height, chosen.refreshHz});
    }
    for (const DisplayMode& mode : modes) {
      const int width = static_cast<int>(std::lround(static_cast<float>(mode.width) * mode.pixelsPerUnit));
      const int height = static_cast<int>(std::lround(static_cast<float>(mode.height) * mode.pixelsPerUnit));
      const bool listed = std::any_of(sizes.begin(), sizes.end(), [&](const DisplayMode& size) {
        return size.width == width && size.height == height;
      });
      if (!listed) {
        sizes.push_back(DisplayMode{width, height, mayBeSwitchedTo ? mode.refreshHz : kPictureSizeRate});
      }
    }
    std::ranges::stable_sort(sizes, std::ranges::greater{}, [](const DisplayMode& size) {
      return std::pair(size.width, size.height);
    });
    return sizes;
  }

  /**
   * @brief The list with one size's row at another rate, where it is at kPictureSizeRate: for a size whose key at that
   * rate means something else.
   * @param sizes `PictureSizes`' list.
   */
  [[nodiscard]] inline std::vector<DisplayMode> WithSizeRowRate(
    std::vector<DisplayMode> sizes,
    const int width,
    const int height,
    const int rate
  )
  {
    for (DisplayMode& size : sizes) {
      if (size.width == width && size.height == height && size.refreshHz == kPictureSizeRate) {
        size.refreshHz = rate;
      }
    }
    return sizes;
  }
} // namespace platform::window
