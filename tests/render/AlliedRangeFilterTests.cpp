// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Tests allied intel range-ring profile classification and unit-mode filtering.
#include <gtest/gtest.h>

#include "moho/render/RangeRenderer.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"

TEST(
  AlliedRangeFilter,
  ProfileClassificationAllowsOnlyIntel
)
{
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("Radar"), moho::EAlliedRangeGroup::Intel);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("Sonar"), moho::EAlliedRangeGroup::Intel);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("Omni"), moho::EAlliedRangeGroup::Intel);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("CounterIntel"), moho::EAlliedRangeGroup::Intel);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("AllIntel"), moho::EAlliedRangeGroup::Intel);

  EXPECT_EQ(moho::AlliedRangeGroupForProfile("Defense"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("StrategicDefense"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("DirectFire"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("IndirectFire"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("AntiAir"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("AntiNavy"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("AllMilitary"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile("Miscellaneous"), moho::EAlliedRangeGroup::None);
  EXPECT_EQ(moho::AlliedRangeGroupForProfile(""), moho::EAlliedRangeGroup::None);
}

TEST(
  AlliedRangeFilter,
  AlliedModeFiltersStaticVsMobileUnits
)
{
  moho::RUnitBlueprint staticBp(nullptr, moho::RResId{});
  staticBp.Physics.MotionType = moho::RULEUMT_None;

  moho::RUnitBlueprint landBp(nullptr, moho::RResId{});
  landBp.Physics.MotionType = moho::RULEUMT_Land;

  moho::RUnitBlueprint waterBp(nullptr, moho::RResId{});
  waterBp.Physics.MotionType = moho::RULEUMT_Water;

  moho::RUnitBlueprint airBp(nullptr, moho::RResId{});
  airBp.Physics.MotionType = moho::RULEUMT_Air;

  moho::RUnitBlueprint amphibiousBp(nullptr, moho::RResId{});
  amphibiousBp.Physics.MotionType = moho::RULEUMT_Amphibious;

  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(staticBp, moho::EAlliedRangeMode::Off));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(landBp, moho::EAlliedRangeMode::Off));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(waterBp, moho::EAlliedRangeMode::Off));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(airBp, moho::EAlliedRangeMode::Off));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(amphibiousBp, moho::EAlliedRangeMode::Off));

  EXPECT_TRUE(moho::ShouldIncludeAlliedBlueprint(staticBp, moho::EAlliedRangeMode::BuildingsOnly));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(landBp, moho::EAlliedRangeMode::BuildingsOnly));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(waterBp, moho::EAlliedRangeMode::BuildingsOnly));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(airBp, moho::EAlliedRangeMode::BuildingsOnly));
  EXPECT_FALSE(moho::ShouldIncludeAlliedBlueprint(amphibiousBp, moho::EAlliedRangeMode::BuildingsOnly));

  EXPECT_TRUE(moho::ShouldIncludeAlliedBlueprint(staticBp, moho::EAlliedRangeMode::AllUnits));
  EXPECT_TRUE(moho::ShouldIncludeAlliedBlueprint(landBp, moho::EAlliedRangeMode::AllUnits));
  EXPECT_TRUE(moho::ShouldIncludeAlliedBlueprint(waterBp, moho::EAlliedRangeMode::AllUnits));
  EXPECT_TRUE(moho::ShouldIncludeAlliedBlueprint(airBp, moho::EAlliedRangeMode::AllUnits));
  EXPECT_TRUE(moho::ShouldIncludeAlliedBlueprint(amphibiousBp, moho::EAlliedRangeMode::AllUnits));
}
