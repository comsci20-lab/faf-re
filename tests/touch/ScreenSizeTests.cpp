// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #480): a phone screen's short side in millimetres
// (src/platform/touch/ScreenSize.h).

#include <gtest/gtest.h>

#include "platform/touch/ScreenSize.h"

namespace
{
  using platform::touch::screen_size::Display;
  using platform::touch::screen_size::ShortSideMm;

  // The S22 Ultra's panel: a logical 720 at 300 dpi in HD+ (its display mode 720x1544), its largest mode 1440.
} // namespace

TEST(
  ScreenSize,
  APhoneInHdPlusThatKeepsItsPanelsDensityIsAsLargeAsItsPanel
)
{
  EXPECT_NEAR(ShortSideMm(Display{720, 1440, 501, 720, 300}), 73.0, 0.1);
}

TEST(
  ScreenSize,
  APhoneInHdPlusWhoseDensityFollowsTheModeIsAsLargeAsItsPanel
)
{
  EXPECT_NEAR(ShortSideMm(Display{720, 1440, 250, 720, 300}), 73.0, 0.3);
}

TEST(
  ScreenSize,
  APhoneInItsLargestModeIsAsLargeAsItsPanel
)
{
  EXPECT_NEAR(ShortSideMm(Display{1440, 1440, 501, 720, 300}), 73.0, 0.1);
}

TEST(
  ScreenSize,
  APhoneInFhdPlusIsAsLargeAsItsPanelWhateverItsDensityDoes
)
{
  // The same panel at a logical 1080 at 450 dpi: 55 mm from the active mode at the panel's density is nearer 61.
  EXPECT_NEAR(ShortSideMm(Display{1080, 1440, 501, 1080, 450}), 73.0, 0.1);
  EXPECT_NEAR(ShortSideMm(Display{1080, 1440, 375.75, 1080, 450}), 73.0, 0.1);
}

TEST(
  ScreenSize,
  APhoneThatListsOnlyItsActiveModeIsWhatItSays
)
{
  EXPECT_NEAR(ShortSideMm(Display{1080, 1080, 440, 1080, 440}), 62.3, 0.1);
}

TEST(
  ScreenSize,
  ADensityFarFromTheTruthGivesWayToTheLogicalOne
)
{
  EXPECT_NEAR(ShortSideMm(Display{1080, 1080, 160, 1080, 440}), 62.3, 0.1);
  EXPECT_NEAR(ShortSideMm(Display{1080, 1080, 0, 1080, 440}), 62.3, 0.1);
  EXPECT_NEAR(ShortSideMm(Display{1080, 1080, 2000, 1080, 440}), 62.3, 0.1);
  EXPECT_NEAR(ShortSideMm(Display{1080, 2160, 5000, 1080, 440}), 62.3, 0.1);
}

TEST(
  ScreenSize,
  APartOfTheScreenIsAsManyMillimetresAsItHasPixels
)
{
  using platform::touch::screen_size::WindowShortSideMm;
  const Display unfolded{1840, 1840, 374, 1840, 420}; // a phone unfolded, 125 mm high
  EXPECT_NEAR(WindowShortSideMm(unfolded, 1840), ShortSideMm(unfolded), 0.001);
  EXPECT_NEAR(WindowShortSideMm(unfolded, 920), ShortSideMm(unfolded) / 2, 0.001) << "beside another app";
  EXPECT_EQ(WindowShortSideMm(Display{}, 920), 0.0);
  EXPECT_EQ(WindowShortSideMm(unfolded, 0), 0.0);
}

TEST(
  ScreenSize,
  NothingToGoByIsNoSize
)
{
  EXPECT_EQ(ShortSideMm(Display{}), 0.0);
  EXPECT_EQ(ShortSideMm(Display{1080, 1080, 440, 1080, 0}), 0.0);
}
