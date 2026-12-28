// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// moho::CameraImpl: a move that takes time, as Lua's Camera:MoveTo and Camera:SetZoom ask for in a mission's cutscene,
// turns the camera the short way round.

#include "moho/render/camera/CameraImpl.h"

#include <cmath>

#include <gtest/gtest.h>

#include "lua/LuaObject.h"
#include "moho/sim/STIMap.h"

namespace
{
  constexpr float kPi = 3.14159265358979f;
  constexpr float kPitch = 1.0f;
  constexpr float kZoom = 40.0f;
  constexpr float kSeconds = 2.0f;

  class CameraMove : public ::testing::Test
  {
  protected:
    LuaPlus::LuaState mState{LuaPlus::LuaState::LIB_BASE};
    moho::STIMap mMap{64, 64};
    moho::CameraImpl mCamera{"WorldCamera", mMap, &mState};
    const moho::math::Vector3f mPlace{32.0f, 0.0f, 32.0f};

    /** How far the move that has begun turns the camera, in radians. */
    [[nodiscard]] float Turn() const
    {
      return mCamera.mHeadingZoom - mCamera.mTimedMoveHeading;
    }

    /** Where the camera looks at a move's last frame. */
    void Arrive()
    {
      mCamera.mHeading = mCamera.mHeadingZoom;
    }
  };

  TEST_F(
    CameraMove,
    ASecondMoveAcrossSouthTurnsTheShortWay
  )
  {
    // South is pi, and -pi just as well. The first move goes over it, so the heading it ends with is above pi.
    mCamera.TargetManual(mPlace, 3.0f, kPitch, kZoom, 0.0f);
    mCamera.TargetManual(mPlace, -3.0f, kPitch, kZoom, kSeconds);
    EXPECT_NEAR(Turn(), (2.0f * kPi) - 6.0f, 1e-4f);
    Arrive();
    EXPECT_GT(mCamera.mHeading, kPi);

    mCamera.TargetManual(mPlace, -2.5f, kPitch, kZoom, kSeconds);
    EXPECT_NEAR(Turn(), 0.5f, 1e-4f);
  }

  TEST_F(
    CameraMove,
    AZoomDoesNotTurnTheCamera
  )
  {
    mCamera.TargetManual(mPlace, 3.0f, kPitch, kZoom, 0.0f);
    mCamera.TargetManual(mPlace, -3.0f, kPitch, kZoom, kSeconds);
    Arrive();

    mCamera.SetZoom(2.0f * kZoom, kSeconds);
    EXPECT_NEAR(Turn(), 0.0f, 1e-4f);
  }

  TEST_F(
    CameraMove,
    NoMoveTurnsMoreThanHalfRound
  )
  {
    mCamera.TargetManual(mPlace, 0.0f, kPitch, kZoom, 0.0f);
    for (int step = 1; step <= 40; ++step) { // ever on in one direction, five times round and more
      const float heading = std::remainder(0.9f * static_cast<float>(step), 2.0f * kPi);
      mCamera.TargetManual(mPlace, heading, kPitch, kZoom, kSeconds);
      EXPECT_NEAR(Turn(), 0.9f, 1e-3f) << "move " << step;
      Arrive();
    }
  }
} // namespace
