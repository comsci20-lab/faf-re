// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Which OnFrame calls are left out (moho/ui/UiQuietFrames.h).

#include <gtest/gtest.h>

#include "moho/ui/UiQuietFrames.h"

namespace
{
  using moho::UiQuietFrames;

  bool Calls(
    UiQuietFrames& quiet,
    const std::uint64_t changes,
    float* const seconds = nullptr
  )
  {
    float time = 0.5f;
    const bool calls = !quiet.Skip(changes, time);
    if (seconds != nullptr) {
      *seconds = time;
    }
    return calls;
  }
} // namespace

TEST(
  UiQuietFrames,
  AControlThatNeverAskedIsCalledEveryFrame
)
{
  UiQuietFrames quiet;
  for (int i = 0; i < 10; ++i) {
    EXPECT_TRUE(Calls(quiet, 7u));
  }
}

TEST(
  UiQuietFrames,
  CalledOnAChangeAndOnceInAWhileWithTheTimePassed
)
{
  UiQuietFrames quiet;
  quiet.Ask(3);
  float seconds = 0.0f;
  EXPECT_TRUE(Calls(quiet, 7u, &seconds)); // the frame after asking
  EXPECT_EQ(seconds, 0.5f);
  EXPECT_FALSE(Calls(quiet, 7u));
  EXPECT_FALSE(Calls(quiet, 7u));
  EXPECT_TRUE(Calls(quiet, 8u, &seconds)); // a change
  EXPECT_EQ(seconds, 1.5f);
  EXPECT_FALSE(Calls(quiet, 8u));
  EXPECT_FALSE(Calls(quiet, 8u));
  EXPECT_FALSE(Calls(quiet, 8u));
  EXPECT_TRUE(Calls(quiet, 8u, &seconds)); // three left out
  EXPECT_EQ(seconds, 2.0f);
  EXPECT_FALSE(Calls(quiet, 8u));
}

TEST(
  UiQuietFrames,
  AskingAgainCallsTheNextFrame
)
{
  UiQuietFrames quiet;
  quiet.Ask(15);
  EXPECT_TRUE(Calls(quiet, 1u));
  EXPECT_FALSE(Calls(quiet, 1u));
  quiet.Ask(15);
  EXPECT_TRUE(Calls(quiet, 1u));
  EXPECT_FALSE(Calls(quiet, 1u));
  quiet.Ask(0);
  EXPECT_TRUE(Calls(quiet, 1u));
  EXPECT_TRUE(Calls(quiet, 1u));
}
