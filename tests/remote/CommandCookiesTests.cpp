// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation, server mode: a UI edit of an order is held until the data shown has its command
// (src/remote/client/CommandCookies.h), and no longer, so a count edit isn't applied twice.

#include <optional>

#include <gtest/gtest.h>

#include "remote/client/CommandCookies.h"

namespace
{
  using scfa::remote::client::CCommandCookies;

  TEST(
    CommandCookies,
    AnEditIsHeldThroughTheAnsweredBeatAndGoneInTheNext
  )
  {
    CCommandCookies cookies;
    cookies.Sent();
    const std::int32_t edit = cookies.Cookie();
    EXPECT_LT(cookies.Taken(100), edit); // not answered
    cookies.Answered(100);
    EXPECT_LT(cookies.Taken(100), edit);
    EXPECT_EQ(cookies.Taken(101), edit);
  }

  TEST(
    CommandCookies,
    CommandsOfOneTickAppliedInDifferentBeatsGoOneByOne
  )
  {
    CCommandCookies cookies;
    cookies.Sent();
    cookies.Sent();
    cookies.Answered(10);
    cookies.Answered(11);
    EXPECT_EQ(cookies.Taken(11), 1);
    EXPECT_EQ(cookies.Taken(12), 2);
  }

  TEST(
    CommandCookies,
    ARefusedCommandGoesAtOnceButNotBeforeAnEarlierOne
  )
  {
    CCommandCookies cookies;
    cookies.Sent();
    cookies.Sent();
    EXPECT_EQ(cookies.Taken(0), 0);
    cookies.Answered(10);
    cookies.Answered(std::nullopt);
    EXPECT_EQ(cookies.Taken(10), 0);
    EXPECT_EQ(cookies.Taken(11), 2);
    cookies.Sent();
    cookies.Answered(std::nullopt);
    EXPECT_EQ(cookies.Taken(0), 3);
  }

  TEST(
    CommandCookies,
    AnAnswerNobodyWaitsForChangesNothing
  )
  {
    CCommandCookies cookies;
    cookies.Answered(5);
    cookies.Sent();
    EXPECT_EQ(cookies.Taken(100), 0);
  }
} // namespace
