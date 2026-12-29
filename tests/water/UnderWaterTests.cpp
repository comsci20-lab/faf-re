// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Which meshes make the water look for shapes under it (src/moho/terrain/water/UnderWater.h).

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <limits>
#include <random>
#include <vector>

#include "moho/terrain/water/UnderWater.h"
#include "moho/terrain/water/WaterInView.h"

namespace
{
  // A shore along z: the ground rises from 0 at x = 0 to 40 at x = 80; the sea at 20 ends at x = 40.
  bool Reaches(
    const float x,
    const float y,
    const float radius,
    const float sea = 20.0f
  )
  {
    return moho::water::ReachesUnderWater(x, y, 100.0f, radius, [](const float px, float) {
      return 0.5f * px;
    }, [sea](float, float) {
      return sea;
    });
  }

  TEST(
    UnderWater,
    WhatStandsInTheWaterCounts
  )
  {
    EXPECT_TRUE(Reaches(10.0f, 6.0f, 1.0f));  // on the bed
    EXPECT_TRUE(Reaches(10.0f, 14.0f, 2.0f)); // a submarine
    EXPECT_TRUE(Reaches(10.0f, 20.5f, 3.0f)); // a ship at the surface
    EXPECT_TRUE(Reaches(43.0f, 22.0f, 8.0f)); // a yard on the beach, with its pier over the water
  }

  TEST(
    UnderWater,
    WhatStandsAshoreOrFliesDoesNot
  )
  {
    EXPECT_FALSE(Reaches(60.0f, 30.5f, 12.0f));          // its sphere dips below the sea's level, into the ground
    EXPECT_FALSE(Reaches(10.0f, 40.0f, 5.0f));           // an aircraft over the sea
    EXPECT_FALSE(Reaches(10.0f, 6.0f, 1.0f, -10000.0f)); // no water there
  }

  TEST(
    UnderWater,
    ALargeUnitOverANarrowRiverCounts
  )
  {
    // A river 4 wide and 10 deep in flat ground at 20, its water at 19, wherever it runs under the unit.
    for (const float radius : {4.0f, 9.0f, 14.0f, 18.0f}) {
      for (float from = -radius + 0.5f; from + 4.0f < radius; from += 0.25f) {
        EXPECT_TRUE(
          moho::water::ReachesUnderWater(
            0.0f,
            16.0f,
            0.0f,
            radius,
            [from](const float px, float) {
          return px >= from && px <= from + 4.0f ? 9.0f : 20.0f;
        },
            [](float, float) {
          return 19.0f;
        }
          )
        ) << radius
          << " from " << from;
      }
    }
  }

  TEST(
    UnderWater,
    AMeshWithoutASphereCountsByItsBox
  )
  {
    const float unknown = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE((moho::water::Reach{unknown, unknown, unknown, unknown}.IsKnown()));
    const moho::water::Reach sunk = moho::water::ReachOfBox(8.0f, 4.0f, 97.0f, 12.0f, 8.0f, 103.0f);
    EXPECT_TRUE(sunk.IsKnown());
    EXPECT_TRUE(Reaches(sunk.x, sunk.y, sunk.radius));
    const moho::water::Reach ashore = moho::water::ReachOfBox(68.0f, 34.0f, 97.0f, 72.0f, 38.0f, 103.0f);
    EXPECT_FALSE(Reaches(ashore.x, ashore.y, ashore.radius));
  }

  // Heights of 200 x 136 units with lakes in it, and the lowest of each tile, as a map keeps them.
  struct Lakes
  {
    static constexpr int kWidth = 200;
    static constexpr int kHeight = 136;
    static constexpr int kTiers = 8;
    static constexpr float kLevel = 20.0f;

    std::vector<float> ground = std::vector<float>(static_cast<std::size_t>(kWidth) * kHeight, 60.0f);

    [[nodiscard]] float Lowest(
      const int tier,
      const int x,
      const int z
    ) const
    {
      float lowest = 1000.0f;
      for (int j = z << tier; j < std::min((z + 1) << tier, kHeight); ++j) {
        for (int i = x << tier; i < std::min((x + 1) << tier, kWidth); ++i) {
          lowest = std::min(lowest, ground[static_cast<std::size_t>(j * kWidth + i)]);
        }
      }
      return lowest;
    }
  };

  TEST(
    WaterInView,
    IsFoundWhereverTheViewReachesIt
  )
  {
    std::mt19937 random(11U);
    const auto pick = [&random](const float from, const float to) {
      return std::uniform_real_distribution<float>(from, to)(random);
    };
    Lakes map;
    for (int lake = 0; lake < 4; ++lake) {
      const int x = static_cast<int>(pick(0.0f, 180.0f));
      const int z = static_cast<int>(pick(0.0f, 120.0f));
      for (int j = z; j < z + 9; ++j) {
        std::fill_n(map.ground.begin() + j * Lakes::kWidth + x, 14, 19.5f);
      }
    }
    int shown = 0;
    int left = 0;
    for (int view = 0; view < 400; ++view) {
      // What the view covers of the water's level: a convex patch, given by the lines round it.
      const float midX = pick(-20.0f, 220.0f);
      const float midZ = pick(-20.0f, 156.0f);
      float lines[4][3];
      for (int side = 0; side < 4; ++side) {
        const float angle = 1.5708f * static_cast<float>(side) + pick(-0.5f, 0.5f);
        lines[side][0] = std::cos(angle);
        lines[side][1] = std::sin(angle);
        lines[side][2] = lines[side][0] * midX + lines[side][1] * midZ + pick(5.0f, 40.0f);
      }
      const bool found = moho::water::AnyWaterSeen([&map](const int tier, const int x, const int z) {
        return map.Lowest(tier, x, z);
      }, [&lines](const float minX, const float minZ, const float maxX, const float maxZ) {
        return std::all_of(std::begin(lines), std::end(lines), [=](const float (&line)[3]) {
          return line[0] * (line[0] > 0.0f ? minX : maxX) + line[1] * (line[1] > 0.0f ? minZ : maxZ) <= line[2];
        });
      }, Lakes::kLevel + moho::water::kWetMargin, Lakes::kWidth, Lakes::kHeight, Lakes::kTiers);
      bool wet = false;
      for (int z = 0; z < Lakes::kHeight && !wet; ++z) {
        for (int x = 0; x < Lakes::kWidth && !wet; ++x) {
          wet = map.ground[static_cast<std::size_t>(z * Lakes::kWidth + x)] < Lakes::kLevel &&
            std::all_of(std::begin(lines), std::end(lines), [=](const float (&line)[3]) {
            return line[0] * static_cast<float>(x) + line[1] * static_cast<float>(z) <= line[2];
          });
        }
      }
      EXPECT_TRUE(found || !wet) << view;
      shown += wet ? 1 : 0;
      left += found ? 0 : 1;
    }
    std::printf("%d of 400 views show water, %d leave it out\n", shown, left);
    EXPECT_GT(shown, 40);
    EXPECT_GT(left, 100);
  }
} // namespace
