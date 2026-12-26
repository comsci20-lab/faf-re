// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <vector>

#include "platform/Window.h"

namespace platform::window
{
  /**
   * @brief A display's modes with the one it is in now among them.
   *
   * A system does not have to list the mode a display is in: a tool such as BetterDisplay makes modes of its own, a
   * virtual display has one nobody listed, and the window library reads the list once and keeps it. The player already
   * uses that mode, so it is always there to choose.
   * @param modes The modes the window system lists.
   * @param inUse The mode the display is in; a size of 0 where it is not known.
   * @return `modes`, with `inUse` first where it was missing. A rate of 0 is one the system does not tell: any mode of
   * that size then stands for it.
   */
  [[nodiscard]] inline std::vector<DisplayMode> WithModeInUse(
    std::vector<DisplayMode> modes,
    const DisplayMode& inUse
  )
  {
    if (inUse.width <= 0 || inUse.height <= 0) {
      return modes;
    }
    const bool listed = std::any_of(modes.begin(), modes.end(), [&](const DisplayMode& mode) {
      return mode.width == inUse.width && mode.height == inUse.height && mode.pixelsPerUnit == inUse.pixelsPerUnit &&
        (inUse.refreshHz <= 0 || mode.refreshHz == inUse.refreshHz);
    });
    if (!listed) {
      modes.insert(modes.begin(), inUse);
    }
    return modes;
  }

  /**
   * @brief A list of modes with the one a profile holds in it, under its own rate also where that is 0: the options
   * compare the whole key and put another mode in place of a choice they don't find.
   * @param held The profile's mode, with a size of 0 for none.
   */
  [[nodiscard]] inline std::vector<DisplayMode> WithHeldMode(
    std::vector<DisplayMode> modes,
    const DisplayMode& held
  )
  {
    const bool listed = std::any_of(modes.begin(), modes.end(), [&](const DisplayMode& mode) {
      return mode.width == held.width && mode.height == held.height && mode.refreshHz == held.refreshHz;
    });
    if (held.width > 0 && held.height > 0 && !listed) {
      modes.push_back(held);
    }
    return modes;
  }

  /**
   * @brief When the options' lists of displays and modes have to be made anew.
   *
   * They live in the interface's Lua state. The menu's state lies still during a match and comes back after it, so it
   * can have missed a change that went into the match's.
   */
  class DisplayListsDue
  {
  public:
    /**
     * @param version DisplaysVersion now. The lists of the program's start stand for 0.
     * @param followed The display the window is on while the list of modes goes by it (Display on Automatic); 0 while
     * a display is chosen by name, or where the window's is not known.
     * @param state The Lua state that is in use; any address that tells one from another.
     * @return True once for each change, and once for a state that comes into use after one.
     */
    [[nodiscard]] bool Take(
      const unsigned version,
      const int followed,
      const void* const state
    ) noexcept
    {
      const bool moved = followed > 0 && mFollowed > 0 && followed != mFollowed;
      const bool changed = version != mVersion || moved;
      mAnyChange = mAnyChange || changed;
      const bool otherState = state != mState && mState != nullptr && mAnyChange;
      mVersion = version;
      mFollowed = followed > 0 ? followed : mFollowed;
      mState = state;
      return changed || otherState;
    }

  private:
    unsigned mVersion = 0u;
    int mFollowed = 0;
    bool mAnyChange = false;
    const void* mState = nullptr;
  };
} // namespace platform::window
