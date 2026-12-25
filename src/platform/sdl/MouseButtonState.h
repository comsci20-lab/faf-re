// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <SDL3/SDL_mouse.h>

namespace platform::window::sdl
{
  /**
   * Added in our engine implementation: the mouse buttons held after a button event, as a Win32 mouse message carries
   * them.
   */
  [[nodiscard]] inline SDL_MouseButtonFlags ButtonsHeldAt(
    const SDL_MouseButtonFlags endOfPump,
    const SDL_MouseButtonFlags own,
    const bool down
  ) noexcept
  {
    return down ? (endOfPump | own) : (endOfPump & ~own);
  }
} // namespace platform::window::sdl
