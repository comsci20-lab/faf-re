// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Host tests of ren_RayPoints' grid (src/moho/render/RayPoints.h): which views keep every second pixel, and how many
// points larger ones trace. Header only, so it also runs where the filter's tests (RayPointsTests.cpp) cannot.

#include <cstdint>

#include <gtest/gtest.h>

#include "moho/render/RayPoints.h"

namespace
{
  [[nodiscard]] std::uint32_t Points(
    const std::uint32_t width,
    const std::uint32_t height
  )
  {
    const std::uint32_t step = moho::RayPointStep(width, height, moho::kRayPointsFullHd);
    return moho::RayPointsAlong(width, step) * moho::RayPointsAlong(height, step);
  }
} // namespace

TEST(
  RayPointsGrid,
  EverySecondPixelUpToFullHd
)
{
  EXPECT_EQ(moho::RayPointStep(1920U, 1080U, moho::kRayPointsFullHd), 2U);
  EXPECT_EQ(moho::RayPointStep(1080U, 1920U, moho::kRayPointsFullHd), 2U);
  EXPECT_EQ(moho::RayPointStep(1920U, 1200U, moho::kRayPointsFullHd), 2U);
  EXPECT_EQ(moho::RayPointStep(8U, 8U, moho::kRayPointsFullHd), 2U);
  const moho::RayPointGrid grid = moho::RayPointGrid::EverySecond(1919, 1080);
  EXPECT_EQ(grid.across, 960U);
  EXPECT_EQ(grid.down, 540U);
  EXPECT_FALSE(grid.Coarse());
}

TEST(
  RayPointsGrid,
  LargerViewsKeepAboutAsManyPoints
)
{
  EXPECT_EQ(moho::RayPointStep(2560U, 1440U, moho::kRayPointsFullHd), 3U);
  EXPECT_EQ(moho::RayPointStep(3840U, 2160U, moho::kRayPointsFullHd), 4U);
  EXPECT_EQ(moho::RayPointStep(3840U, 2130U, moho::kRayPointsFullHd), 4U);
  EXPECT_EQ(moho::RayPointStep(7680U, 4320U, moho::kRayPointsFullHd), 8U);
  EXPECT_EQ(moho::RayPointStep(3840U, 2160U, 1280U * 720U), 3U);
  EXPECT_EQ(Points(3840U, 2160U), moho::kRayPointsFullHd);
  for (std::uint32_t width = 640U; width <= 7680U; width += 97U) {
    for (std::uint32_t height = 480U; height <= 4320U; height += 89U) {
      EXPECT_LE(Points(width, height), moho::kRayPointsFullHd + moho::kRayPointsFullHd / 4U) << width << "x" << height;
    }
  }
}
