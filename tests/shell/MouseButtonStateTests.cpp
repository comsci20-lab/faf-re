// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The mouse buttons a button event carries to the engine (src/platform/sdl/MouseButtonState.h).

#include "platform/sdl/MouseButtonState.h"

#include <gtest/gtest.h>

using platform::window::sdl::ButtonsHeldAt;

// A tap queues the press and the release in one pump, so SDL's state at its end already has the button up. The press
// must still carry it, or FAF's build menu (`modifiers.Left`) ignores the click.
TEST(
  MouseButtonState,
  APressDrainedWithItsReleaseHoldsItsButton
)
{
  EXPECT_EQ(ButtonsHeldAt(0, SDL_BUTTON_LMASK, true), SDL_BUTTON_LMASK);
}

// A release drops its own button, as WM_LBUTTONUP's wParam has no MK_LBUTTON. A double click within one pump (press,
// release, press) ends the pump with the button held, so the release in the middle must not take SDL's state for it.
TEST(
  MouseButtonState,
  AReleaseDropsItsButton
)
{
  EXPECT_EQ(ButtonsHeldAt(SDL_BUTTON_LMASK, SDL_BUTTON_LMASK, false), 0u);
  EXPECT_EQ(ButtonsHeldAt(SDL_BUTTON_LMASK | SDL_BUTTON_RMASK, SDL_BUTTON_LMASK, false), SDL_BUTTON_RMASK);
  EXPECT_EQ(ButtonsHeldAt(SDL_BUTTON_RMASK, SDL_BUTTON_LMASK, false), SDL_BUTTON_RMASK);
}

TEST(
  MouseButtonState,
  TheOtherButtonsAreAsSdlReportsThem
)
{
  EXPECT_EQ(ButtonsHeldAt(SDL_BUTTON_RMASK, SDL_BUTTON_LMASK, true), SDL_BUTTON_LMASK | SDL_BUTTON_RMASK);
  EXPECT_EQ(ButtonsHeldAt(SDL_BUTTON_MMASK, SDL_BUTTON_RMASK, true), SDL_BUTTON_MMASK | SDL_BUTTON_RMASK);
}
