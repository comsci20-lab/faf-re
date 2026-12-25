// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: when the busy spinner shows, and how its dots dim (moho/ui/UiBusy.h).

#include <gtest/gtest.h>

#include "moho/ui/UiBusy.h"

namespace
{
  using moho::UiBusyState;

  TEST(
    UiBusy,
    SteadyFramesNeverShowIt
  )
  {
    UiBusyState state;
    double now = 100.0;
    for (int i = 0; i < 200; ++i) {
      EXPECT_EQ(state.OnFrame(now), 0.0f);
      now += 0.19; // 5 frames a second: slow, but not stalled
    }
  }

  TEST(
    UiBusy,
    ShortHitchesNeverShowIt
  )
  {
    UiBusyState state;
    double now = 10.0;
    EXPECT_EQ(state.OnFrame(now), 0.0f);
    for (int hitch = 0; hitch < 20; ++hitch) {
      now += 0.45; // one 0.45 s frame, then a second of fast ones
      EXPECT_EQ(state.OnFrame(now), 0.0f) << hitch;
      for (int i = 0; i < 60; ++i) {
        now += 1.0 / 60.0;
        EXPECT_EQ(state.OnFrame(now), 0.0f) << hitch;
      }
    }
  }

  TEST(
    UiBusy,
    TwoSlowFramesAreNotEnoughButThreeAre
  )
  {
    UiBusyState state;
    EXPECT_EQ(state.OnFrame(10.0), 0.0f);
    EXPECT_EQ(state.OnFrame(10.3), 0.0f);
    EXPECT_EQ(state.OnFrame(10.6), 0.0f); // 0.6 s of the last second
    EXPECT_EQ(state.OnFrame(10.9), 1.0f); // 0.9 s
  }

  TEST(
    UiBusy,
    SlowFramesWithFastOnesBetweenShowIt
  )
  {
    // a stall every other frame, as a Lua thread that resumes on alternate frames makes
    UiBusyState state;
    double now = 0.0;
    (void)state.OnFrame(now);
    float alpha = 0.0f;
    for (int i = 0; i < 4 && alpha == 0.0f; ++i) {
      now += 0.3;
      alpha = state.OnFrame(now);
      if (alpha == 0.0f) {
        now += 0.016;
        alpha = state.OnFrame(now);
      }
    }
    EXPECT_EQ(alpha, 1.0f);
  }

  TEST(
    UiBusy,
    OneFrameLongerThanTheThresholdShowsIt
  )
  {
    UiBusyState state;
    EXPECT_EQ(state.OnFrame(5.0), 0.0f);
    EXPECT_EQ(state.OnFrame(5.8), 1.0f); // the window stood still for most of a second
  }

  TEST(
    UiBusy,
    TheFirstFrameAfterStartNeverShowsIt
  )
  {
    UiBusyState state;
    EXPECT_EQ(state.OnFrame(1000.0), 0.0f); // no frame before it to measure from
  }

  TEST(
    UiBusy,
    ItHoldsThenFadesWhenFramesAreFastAgain
  )
  {
    UiBusyState state;
    (void)state.OnFrame(0.0);
    ASSERT_EQ(state.OnFrame(1.0), 1.0f);
    double now = 1.0;
    float last = 1.0f;
    bool faded = false;
    while (now < 3.0) {
      now += 0.016;
      const float alpha = state.OnFrame(now);
      if (now - 1.0 <= moho::kUiBusyHold) {
        EXPECT_EQ(alpha, 1.0f) << now;
      }
      EXPECT_LE(alpha, last) << now;
      last = alpha;
      faded = faded || alpha == 0.0f;
    }
    EXPECT_TRUE(faded);
    EXPECT_EQ(last, 0.0f);
  }

  TEST(
    UiBusy,
    ASlowFrameWhileShownKeepsIt
  )
  {
    UiBusyState state;
    (void)state.OnFrame(0.0);
    ASSERT_EQ(state.OnFrame(1.0), 1.0f);
    EXPECT_EQ(state.OnFrame(1.4), 1.0f); // 0.4 s of slow frames in the last second keeps it
    EXPECT_EQ(state.OnFrame(2.0), 1.0f); // 0.4 + 0.6 s now: the hold starts again here
    EXPECT_EQ(state.OnFrame(2.7), 1.0f);
  }

  TEST(
    UiBusy,
    TheLeadingDotIsBrightestAndTheOnesBehindDimmer
  )
  {
    // at 0 s the first dot leads
    EXPECT_FLOAT_EQ(moho::UiBusyDotAlpha(0, 0.0), 1.0f);
    EXPECT_LT(moho::UiBusyDotAlpha(7, 0.0), 1.0f);
    EXPECT_GT(moho::UiBusyDotAlpha(7, 0.0), moho::UiBusyDotAlpha(6, 0.0));
    EXPECT_GT(moho::UiBusyDotAlpha(1, 0.0), 0.0f); // the one furthest behind still shows
    // a tenth of a turn on, the next dot leads
    EXPECT_FLOAT_EQ(moho::UiBusyDotAlpha(1, 1.0 / (1.25 * 8.0) + 1e-6), 1.0f);
  }
} // namespace
