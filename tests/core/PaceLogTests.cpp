// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "moho/core/PaceLog.h"

#include <limits>
#include <thread>
#include <gtest/gtest.h>

namespace
{
  class PaceLog : public testing::Test
  {
  protected:
    void TearDown() override
    {
      (void)moho::PACE_Frame(false, 0);
    }
  };

  TEST_F(
    PaceLog,
    ReportsSeparateFrameSyncAndSimTimesOncePerMinute
  )
  {
    EXPECT_TRUE(moho::PACE_Frame(true, 0.0f).empty());
    EXPECT_TRUE(moho::PACE_Frame(true, std::numeric_limits<float>::quiet_NaN()).empty());
    for (int frame = 0; frame < 239; ++frame) {
      EXPECT_TRUE(moho::PACE_Frame(true, 0.25f).empty());
    }
    {
      const moho::CPaceBeat beat;
    }
    std::thread sim([] {
      for (int i = 20; i > 0; --i) {
        moho::PACE_SimTick(static_cast<float>(i));
      }
    });
    sim.join();
    const auto report = moho::PACE_Frame(true, 0.25f);
    EXPECT_TRUE(report.contains("frames 240, mean 250.0 ms"));
    EXPECT_TRUE(report.contains("sync beats 1,"));
    EXPECT_TRUE(report.contains("sim ticks 20, mean 10.5 ms, p95 19.0 ms, max 20.0 ms"));
    EXPECT_TRUE(moho::PACE_Frame(true, 59.0f).empty());
    EXPECT_TRUE(moho::PACE_Frame(true, 1.0f).contains("sync beats none; sim ticks none"));
  }

  TEST_F(
    PaceLog,
    DropsPartialMinutesAndTicksOutsideAMatch
  )
  {
    EXPECT_TRUE(moho::PACE_Frame(true, 45.0f).empty());
    moho::PACE_SimTick(15.0f);
    EXPECT_TRUE(moho::PACE_Frame(false, 30.0f).empty());
    moho::PACE_SimTick(30.0f);
    EXPECT_TRUE(moho::PACE_Frame(true, 15.0f).empty());
    const auto report = moho::PACE_Frame(true, 45.0f);
    EXPECT_TRUE(report.contains("frames 2,"));
    EXPECT_TRUE(report.contains("sim ticks none"));
    moho::PACE_SimTick(42.0f);
    EXPECT_TRUE(moho::PACE_Frame(false, 0.0f).empty());
    EXPECT_TRUE(moho::PACE_Frame(true, 60.0f).contains("sim ticks none"));
  }
} // namespace
