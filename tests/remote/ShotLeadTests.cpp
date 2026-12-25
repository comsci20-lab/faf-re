// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation, server mode (docs/servers/CLIENT_SERVER.md "Own units on the client"): an own
// shot made while its unit is shown ahead (src/remote/client/ShotLead.h) starts at that unit's lead, so it leaves the
// muzzle drawn, and joins its real path once the lead has faded; a shot far from every led unit isn't moved.

#include <vector>

#include <gtest/gtest.h>

#include "remote/client/ShotLead.h"

namespace
{
  using scfa::remote::client::CShotLead;
  using scfa::remote::client::SLedOffset;

  constexpr float kFadeTicks = 3.0f; // 300 ms

  TEST(
    ShotLead,
    AShotTakesTheLeadOfTheNearestLedUnit
  )
  {
    const std::vector<SLedOffset> units = {
      {moho::math::Vector3f(0.0f, 0.0f, 0.0f), moho::math::Vector3f(1.5f, 0.0f, 0.0f)},
      {moho::math::Vector3f(30.0f, 0.0f, 0.0f), moho::math::Vector3f(0.0f, 0.0f, -2.0f)},
    };
    CShotLead shot;
    ASSERT_TRUE(shot.Start(moho::math::Vector3f(29.0f, 1.0f, 0.5f), units));
    const moho::math::Vector3f shift = shot.Shift(kFadeTicks);
    EXPECT_FLOAT_EQ(shift.x, 0.0f);
    EXPECT_FLOAT_EQ(shift.z, -2.0f);
  }

  TEST(
    ShotLead,
    TheLeadFadesAndThenTheShotIsWhereTheServerHasIt
  )
  {
    const std::vector<SLedOffset> units = {
      {moho::math::Vector3f(0.0f, 0.0f, 0.0f), moho::math::Vector3f(3.0f, 0.0f, 0.0f)}
    };
    CShotLead shot;
    ASSERT_TRUE(shot.Start(moho::math::Vector3f(0.5f, 1.0f, 0.0f), units));
    float last = shot.Shift(kFadeTicks).x;
    EXPECT_FLOAT_EQ(last, 3.0f);
    for (int tick = 1; tick <= 3; ++tick) {
      shot.Advance();
      const float now = shot.Shift(kFadeTicks).x;
      EXPECT_LT(now, last);                               // fades every tick
      EXPECT_FLOAT_EQ(shot.Shift(kFadeTicks, 1).x, last); // the tick before is what was shown then
      last = now;
    }
    EXPECT_FLOAT_EQ(last, 0.0f);
    EXPECT_TRUE(shot.Faded(kFadeTicks));
    shot.Advance();
    EXPECT_FLOAT_EQ(shot.Shift(kFadeTicks).x, 0.0f);
    EXPECT_FLOAT_EQ(shot.Shift(kFadeTicks, 1).x, 0.0f);
  }

  TEST(
    ShotLead,
    AShotFarFromEveryLedUnitStaysPut
  )
  {
    const std::vector<SLedOffset> units = {
      {moho::math::Vector3f(0.0f, 0.0f, 0.0f), moho::math::Vector3f(3.0f, 0.0f, 0.0f)}
    };
    CShotLead shot;
    EXPECT_FALSE(shot.Start(moho::math::Vector3f(CShotLead::kFiredWithin + 1.0f, 0.0f, 0.0f), units));
    EXPECT_FLOAT_EQ(shot.Shift(kFadeTicks).x, 0.0f);
    CShotLead none;
    EXPECT_FALSE(none.Start(moho::math::Vector3f(0.0f, 0.0f, 0.0f), {}));
    EXPECT_FLOAT_EQ(none.Shift(kFadeTicks).x, 0.0f);
  }
} // namespace
