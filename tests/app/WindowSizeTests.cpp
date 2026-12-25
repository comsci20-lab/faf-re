// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Which window sizes of the profile the game takes (src/moho/app/WindowSize.h). Header-only.

#include "moho/app/WindowSize.h"

#include <gtest/gtest.h>

using moho::IsWindowSizeOnDesktop;

TEST(
  WindowSize,
  ASizeNoDisplayHasIsNotTaken
)
{
  // The picture was made at such a size, most of it off the screen.
  EXPECT_FALSE(IsWindowSizeOnDesktop(4000, 5000, 3840, 2160));
  EXPECT_FALSE(IsWindowSizeOnDesktop(1600, 2161, 3840, 2160));
}

TEST(
  WindowSize,
  APlayersSizeIsTaken
)
{
  EXPECT_TRUE(IsWindowSizeOnDesktop(1600, 900, 3840, 2160));
  EXPECT_TRUE(IsWindowSizeOnDesktop(3840, 2160, 3840, 2160));
  EXPECT_TRUE(IsWindowSizeOnDesktop(5000, 1400, 5120, 1440)) << "a window over two displays";
}

TEST(
  WindowSize,
  ASizeWithoutAnAreaIsNotTaken
)
{
  EXPECT_FALSE(IsWindowSizeOnDesktop(0, 900, 3840, 2160));
  EXPECT_FALSE(IsWindowSizeOnDesktop(1600, -1, 3840, 2160));
}
