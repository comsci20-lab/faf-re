// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #1113): the interface beside a phone's camera hole
// (moho/ui/UiPlacement.h).

#include <optional>

#include <gtest/gtest.h>

#include "moho/ui/UiPlacement.h"

namespace
{
  using moho::UiPlacement;

  class SafeArea : public testing::Test
  {
  protected:
    void TearDown() override
    {
      moho::UI_SetSafeInsets({});
      moho::UI_SetPixelsPerUnit(std::nullopt);
      moho::UI_SetPictureEnlargement(1.0f);
      moho::UI_CountInWindow(false);
    }
  };

  TEST_F(
    SafeArea,
    TheInterfaceStartsBesideTheCameraHole
  )
  {
    EXPECT_TRUE(moho::UI_InterfacePlacement().IsHome());
    moho::UI_SetPixelsPerUnit(2.5f);
    moho::UI_SetSafeInsets({120, 0, 0, 50});
    const UiPlacement interfacePlace = moho::UI_InterfacePlacement();
    EXPECT_FLOAT_EQ(interfacePlace.ToScreen(0.0f, 0.0f).x, 120.0f);
    EXPECT_FLOAT_EQ(interfacePlace.ToScreen(0.0f, 0.0f).y, 0.0f);
    EXPECT_FLOAT_EQ(interfacePlace.ToScreen(10.0f, 10.0f).x, 145.0f);
    const auto units = moho::UI_UnitsIn(2400.0f, 1080.0f);
    EXPECT_FLOAT_EQ(units.x, 912.0f);
    EXPECT_FLOAT_EQ(units.y, 412.0f);
    EXPECT_FLOAT_EQ(interfacePlace.ToScreen(units.x, units.y).x, 2400.0f) << "no hole on the right";
    EXPECT_FLOAT_EQ(interfacePlace.ToScreen(units.x, units.y).y, 1030.0f);
  }

  TEST_F(
    SafeArea,
    ASmallerPictureMovesNothingOnTheScreen
  )
  {
    moho::UI_SetPixelsPerUnit(2.0f);
    moho::UI_SetSafeInsets({120, 30, 60, 0});
    moho::UI_SetPictureEnlargement(1.5f); // 1600 x 720 shown on 2400 x 1080
    const auto inPicture = moho::UI_UnitsIn(1600.0f, 720.0f);
    EXPECT_FLOAT_EQ(moho::UI_InterfacePlacement().mX, 80.0f);
    EXPECT_FLOAT_EQ(moho::UI_InterfacePlacement().mY, 20.0f);
    moho::UI_CountInWindow(true); // as the interface is drawn, after the picture was fitted
    const auto inWindow = moho::UI_UnitsIn(2400.0f, 1080.0f);
    EXPECT_FLOAT_EQ(moho::UI_InterfacePlacement().mX, 120.0f);
    EXPECT_FLOAT_EQ(moho::UI_InterfacePlacement().mY, 30.0f);
    EXPECT_FLOAT_EQ(inPicture.x, inWindow.x);
    EXPECT_FLOAT_EQ(inPicture.y, inWindow.y);
    EXPECT_FLOAT_EQ(inWindow.x, 1110.0f);
  }
} // namespace
