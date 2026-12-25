// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #480): a hover tip that a finger held on the screen stays after the lift
// until the next finger comes or the tip goes (src/platform/touch/HeldTip.h).

#include <gtest/gtest.h>

#include "platform/touch/HeldTip.h"

namespace
{
  using platform::touch::HeldTip;
  using platform::touch::Millis;

  constexpr Millis kRead = HeldTip::kReadMilliseconds;
} // namespace

TEST(
  HeldTip,
  ATipHeldOnTheScreenKeepsThePointerUntilTheNextFinger
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_TRUE(tip.KeepsPointer(1000 + kRead));
  // The next finger lets it go, once.
  EXPECT_TRUE(tip.FingerCame());
  EXPECT_FALSE(tip.FingerCame());
  // The tip goes as the pointer leaves: nothing more to let go.
  EXPECT_FALSE(tip.Shown(false, false, 3000));
}

TEST(
  HeldTip,
  ATapsTipGoesWithThePointerAsBefore
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_FALSE(tip.KeepsPointer(1000 + kRead - 1));
  EXPECT_FALSE(tip.FingerCame());
}

TEST(
  HeldTip,
  NoTipKeepsNothing
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.KeepsPointer(5000));
  EXPECT_FALSE(tip.FingerCame());
  // A tip that came and went before the lift keeps nothing either.
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_FALSE(tip.Shown(false, false, 2000));
  EXPECT_FALSE(tip.KeepsPointer(3000));
}

TEST(
  HeldTip,
  ATipThatGoesByItselfLetsThePointerLeave
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_TRUE(tip.KeepsPointer(2000));
  EXPECT_TRUE(tip.Shown(false, false, 2500));
  // The pointer left with it: the next finger finds nothing kept.
  EXPECT_FALSE(tip.FingerCame());
}

TEST(
  HeldTip,
  ATipCountsFromWhenItFirstShowed
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  // Said again while it shows, as when a second tip comes beside it: still the first one's moment.
  EXPECT_FALSE(tip.Shown(true, false, 1200));
  EXPECT_TRUE(tip.KeepsPointer(1000 + kRead));
}

TEST(
  HeldTip,
  ATipThatShowedAfterTheLiftKeepsNothing
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 2100));
  EXPECT_FALSE(tip.KeepsPointer(2000));
}

TEST(
  HeldTip,
  ARestWhileATipShowsReadsIt
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.ReadsTip());
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_TRUE(tip.ReadsTip());
  EXPECT_FALSE(tip.Shown(false, false, 2000));
  EXPECT_FALSE(tip.ReadsTip());
}

TEST(
  HeldTip,
  ARestThatReadsATipDoesNotPressTheRightButton
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_FALSE(tip.RestPresses());
  // Its lift is no release either, whatever became of the tip by then.
  EXPECT_FALSE(tip.Shown(false, false, 2000));
  EXPECT_FALSE(tip.RightButtonGoes(false));

  // Without a tip, or as the tip came after the press, the press and its release go as a pair.
  EXPECT_TRUE(tip.RestPresses());
  EXPECT_FALSE(tip.Shown(true, false, 3000));
  EXPECT_TRUE(tip.RightButtonGoes(false));
}

TEST(
  HeldTip,
  ATapOfTwoFingersClicksTheRightButtonWhateverTipShows
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, false, 1000));
  EXPECT_TRUE(tip.RightButtonGoes(true));
  EXPECT_TRUE(tip.RightButtonGoes(false));
  // Also after a rest whose lift never came.
  EXPECT_FALSE(tip.RestPresses());
  EXPECT_TRUE(tip.RightButtonGoes(true));
  EXPECT_TRUE(tip.RightButtonGoes(false));
}

TEST(
  HeldTip,
  ARestOnAControlWithARightClickOfItsOwnIsThatClick
)
{
  HeldTip tip;
  EXPECT_FALSE(tip.Shown(true, true, 1000));
  EXPECT_FALSE(tip.ReadsTip());
  // Its tip stays after the lift as any other.
  EXPECT_TRUE(tip.KeepsPointer(1000 + kRead));
  // The next control's tip is only one to read.
  EXPECT_TRUE(tip.Shown(false, false, 2000));
  EXPECT_FALSE(tip.Shown(true, false, 2000));
  EXPECT_TRUE(tip.ReadsTip());
}
