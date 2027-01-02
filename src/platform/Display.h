// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #1113): the port for what there is to know of a display
// (docs/graphics/ARCHITECTURE.md). src/platform/sdl/WindowSdl.cpp implements it.

#include "platform/Window.h"
#include "scfa/view/DisplayRecord.h"
#include "scfa/view/ScreenSpaces.h"

namespace platform::window
{
  /**
   * @brief What the system tells of the display that most of the window is on, or of the primary one without a window.
   *
   * It asks the system for everything anew; APP_MainDisplay keeps the answer for the game's window.
   */
  [[nodiscard]] scfa::view::DisplayRecord DescribeDisplay(Handle window);

  /**
   * @brief How many of the window's pixels a camera hole or the like takes at each of its edges; cheap enough to ask in
   * each frame.
   *
   * Android alone says so here. On macOS SDL gives the whole screen's numbers, also where the window starts below the
   * camera's strip, and nobody tried which of the two holds for ours.
   */
  [[nodiscard]] scfa::view::Insets CutOuts(Handle window);
} // namespace platform::window
