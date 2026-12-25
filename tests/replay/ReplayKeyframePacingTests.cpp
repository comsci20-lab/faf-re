// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (replay timeline): the keyframes the viewer saves itself keep saving to 5% of
// the time (moho/sim/ReplayKeyframePacing.h). At normal speed the ticks decide, faster the time does, and neither
// leaves more than the most ticks without a keyframe.
//
// usage: scfa_replay_scan_tests

#include <chrono>
#include <cstdint>
#include <gtest/gtest.h>

#include "moho/sim/ReplayKeyframePacing.h"

namespace
{
  using namespace std::chrono_literals;
  using moho::SReplayKeyframePacing;

  constexpr auto kAsked = SReplayKeyframePacing::Clock::time_point{} + 100s;
  constexpr std::int32_t kMostTicks = 3000;

  TEST(
    ReplayKeyframePacing,
    WithoutASaveNothingWaits
  )
  {
    SReplayKeyframePacing last{kAsked, 0.88};
    last = {}; // as a new replay starts
    EXPECT_EQ(last.MinimumTicks(300), 300);
    EXPECT_FALSE(last.TooSoon(kAsked, 20, kMostTicks));
  }

  TEST(
    ReplayKeyframePacing,
    AtNormalSpeedTheTicksDecide
  )
  {
    // 300 ticks take 30 seconds: twenty times the save's 0.75 s has long passed.
    const SReplayKeyframePacing last{kAsked, 0.75};
    EXPECT_EQ(last.MinimumTicks(300), 300);
    EXPECT_FALSE(last.TooSoon(kAsked + 30s, 300, kMostTicks));
  }

  TEST(
    ReplayKeyframePacing,
    FasterTheTimeDecides
  )
  {
    // At +10 the same 300 ticks take 3 seconds: the next save waits until 15 s after the last was asked for.
    const SReplayKeyframePacing last{kAsked, 0.75};
    EXPECT_TRUE(last.TooSoon(kAsked + 3s, 300, kMostTicks));
    EXPECT_TRUE(last.TooSoon(kAsked + 14999ms, 1499, kMostTicks));
    EXPECT_FALSE(last.TooSoon(kAsked + 15s, 1500, kMostTicks));
  }

  TEST(
    ReplayKeyframePacing,
    NoWaitPastTheMostTicks
  )
  {
    // A 2 s save asks for 40 s, but a move back must find a keyframe within the most ticks.
    const SReplayKeyframePacing last{kAsked, 2.0};
    EXPECT_TRUE(last.TooSoon(kAsked + 10s, kMostTicks - 1, kMostTicks));
    EXPECT_FALSE(last.TooSoon(kAsked + 10s, kMostTicks, kMostTicks));
  }

  TEST(
    ReplayKeyframePacing,
    ASlowSaveRaisesTheTicks
  )
  {
    // 2 s are 5% of 40 s, 400 ticks at normal speed; a longer spacing chosen in the options stays.
    const SReplayKeyframePacing last{kAsked, 2.0};
    EXPECT_EQ(last.MinimumTicks(300), 400);
    EXPECT_EQ(last.MinimumTicks(900), 900);
  }
} // namespace
