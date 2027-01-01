// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The tick of ground units, hovering units and aircraft computed from its inputs (src/moho/unit/UnitTickCompute.h) on
// real units without a game: what it computes is what the ordinary tick does, a wrong bit in its record is found, and
// it changes nothing itself.

#include "scfa/core/reflection/Reflection.h"

#if SCFA_ARCH_64BIT

#include <cstddef>
#include <cstring>
#include <functional>
#include <memory>
#include <new>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "UnitTickWorld.h"
#include "moho/ai/CAiSteeringImpl.h"
#include "moho/animation/CAniActor.h"
#include "moho/animation/CAniPose.h"
#include "moho/animation/CAniSkel.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/sim/COGrid.h"
#include "moho/sim/CRandomStream.h"
#include "moho/sim/CSimConVarInstanceBase.h"
#include "moho/sim/STIMap.h"
#include "moho/sim/Sim.h"
#include "moho/task/CTaskThread.h"
#include "moho/unit/CUnitCommandQueue.h"
#include "moho/unit/CUnitMotion.h"
#include "moho/unit/UnitTickCapture.h"
#include "moho/unit/UnitTickCompute.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/containers/ReadArchive.h"

namespace
{
  using moho::EUnitTickSerial;
  using namespace unit_tick_world;

  class UnitTickSplit : public ::testing::Test
  {
  protected:
    UnitTickSplit()
    {
      SetUpGroundBlueprint(mBlueprint);
    }

    ~UnitTickSplit() override
    {
      moho::sim_UnitComputeCheck = false;
    }

    /**
     * Computes `ground`'s tick, lets `spoil` change the record, runs the ordinary tick and names the difference.
     */
    [[nodiscard]] static std::string Compare(
      GroundUnit& ground,
      const std::function<void(moho::SUnitTickRecord&)>& spoil = {}
    )
    {
      const auto input = std::make_unique<moho::SUnitTickInput>();
      const auto record = std::make_unique<moho::SUnitTickRecord>();
      moho::SUnitTickReads reads;
      EUnitTickSerial reason = moho::UNIT_CaptureTick(*ground.unit, false, *input, reads);
      if (reason == EUnitTickSerial::None) {
        reason = moho::UNIT_ComputeTick(*input, *record);
      }
      if (reason != EUnitTickSerial::None) {
        return std::string("not split: ") + moho::UNIT_TickSerialName(reason);
      }
      if (spoil) {
        spoil(*record);
      }
      int result = 0;
      const char* const difference = moho::UNIT_CheckTick(*ground.unit, *input, *record, result);
      return difference != nullptr ? difference : "";
    }

    /**
     * Flips the lowest bit of a float, or of the first one in a struct of them.
     */
    template <class T>
    static void Flip(
      T& value
    )
    {
      auto* const bytes = reinterpret_cast<unsigned char*>(&value);
      bytes[0] = static_cast<unsigned char>(bytes[0] ^ 1u);
    }

    moho::RUnitBlueprint mBlueprint{nullptr, moho::RResId{}};
  };
} // namespace

TEST_F(
  UnitTickSplit,
  AStandingUnitIsComputedExactly
)
{
  World world(mBlueprint, kApart);
  EXPECT_EQ(Compare(*world.first), "") << "the first tick puts it on the ground";
  EXPECT_FALSE(world.first->motion.mProcessSurfaceCollision);
  EXPECT_EQ(Compare(*world.first), "");
  world.first->unit->mVarDat.mHealth = 80.0f;
  world.first->unit->mUnitVarDat.mAttributes.regenRate = 3.0f;
  EXPECT_EQ(Compare(*world.first), "");
  EXPECT_GT(world.first->unit->mVarDat.mHealth, 80.0f);
}

TEST_F(
  UnitTickSplit,
  AMovingUnitThatPushesAnotherIsComputedExactly
)
{
  World world(mBlueprint);
  world.first->Drive(0.35f);
  EXPECT_EQ(Compare(*world.first), "");
  EXPECT_TRUE(world.first->motion.mIsBeingPushed) << "the units touch, so the test covers a push";
  EXPECT_TRUE(world.second->motion.mIsBeingPushed);
  EXPECT_EQ(Compare(*world.first), "") << "a pushed unit brakes";
}

TEST_F(
  UnitTickSplit,
  ALinkThatLeavesBesideTheSteeringsIsNoDifference
)
{
  World world(mBlueprint, kApart); // a push wakes the steering, and then the check leaves it out
  moho::CAiSteeringImpl steering;
  world.first->unit->AiSteering = &steering;
  // The steering's link to the other unit points on to the one that holds it as the formation's leader, and the tick
  // takes that one out, as the first unit is in no formation.
  world.first->unit->mInfoCache.mFormationLeadRef.Set(world.second->unit.get());
  steering.mCollisionInfo.mUnit.Set(world.second->unit.get());
  ASSERT_NE(steering.mCollisionInfo.mUnit.nextInOwner, nullptr);
  EXPECT_EQ(Compare(*world.first), "");
  EXPECT_EQ(steering.mCollisionInfo.mUnit.nextInOwner, nullptr) << "or the test proves nothing";
  EXPECT_EQ(steering.mCollisionInfo.mUnit.GetObjectPtr(), world.second->unit.get());
  steering.mCollisionInfo.mUnit.Set(nullptr);
  world.first->unit->AiSteering = nullptr;
}

TEST_F(
  UnitTickSplit,
  AWrongBitInTheRecordIsFound
)
{
  using Record = moho::SUnitTickRecord;
  const struct
  {
    const char* mName;
    std::function<void(Record&)> mSpoil;
  } cases[] = {
    {"velocity",
     [](Record& r) {
    Flip(r.mMotion.mVelocity.x);
  }},
    {"last position",
     [](Record& r) {
    Flip(r.mMotion.mPos.z);
  }},
    {"pending transform",
     [](Record& r) {
    Flip(r.mPending.pos_.y);
  }},
    {"top speed",
     [](Record& r) {
    Flip(r.mFormationTopSpeed);
  }},
    {"stun ticks",
     [](Record& r) {
    r.mStunTicks ^= 1;
  }},
    {"motion of a unit it touches",
     [](Record& r) {
    Flip(r.mPushes[0].mImpulse.x);
  }},
    {"contact links",
     [](Record& r) {
    r.mLinksContacts = false;
  }},
    {"noted gather", [](Record& r) {
    r.mNotesGather = false;
  }},
  };
  for (const auto& wrong : cases) {
    World world(mBlueprint);
    world.first->Drive(0.35f);
    EXPECT_EQ(Compare(*world.first, wrong.mSpoil), wrong.mName);
  }
}

TEST_F(
  UnitTickSplit,
  ATickItCannotSplitLeavesNothingChanged
)
{
  const struct
  {
    EUnitTickSerial mReason;
    std::function<void(World&)> mSetUp;
  } cases[] = {
    {EUnitTickSerial::Fuel,
     [](World& w) {
    w.first->motion.mFuelUseTime = 1.0f;
  }},
    {EUnitTickSerial::BeingBuilt,
     [](World& w) {
    w.first->unit->mVarDat.mIsBeingBuilt = 1;
  }},
    {EUnitTickSerial::Layer,
     [](World& w) {
    w.first->unit->mVarDat.mLayerMask = moho::LAYER_Water;
  }},
    // These come up in the middle of the computation.
    {EUnitTickSerial::HorzEvent,
     [](World& w) {
    w.first->motion.mHorzEvent = kTopSpeed;
  }},
    {EUnitTickSerial::TerrainType,
     [](World& w) {
    w.first->unit->CurrentTerrainType = 7u;
  }},
    {EUnitTickSerial::RandomPush,
     [](World& w) {
    w.first->unit->mVarDat.mLastTransform.pos_ = w.second->unit->GetPosition();
  }},
    {EUnitTickSerial::HealthStep, [](World& w) {
    w.first->unit->mVarDat.mHealth = 74.9f;
    w.first->unit->mUnitVarDat.mAttributes.regenRate = 10.0f;
  }},
  };
  for (const auto& rare : cases) {
    SCOPED_TRACE(moho::UNIT_TickSerialName(rare.mReason));
    World world(mBlueprint);
    world.first->Drive(0.35f);
    rare.mSetUp(world);
    const auto unit = BytesOf(*world.first->unit);
    const auto motion = BytesOf(world.first->motion);
    const auto other = BytesOf(world.second->motion);
    const auto random = BytesOf(world.random);

    const auto input = std::make_unique<moho::SUnitTickInput>();
    const auto record = std::make_unique<moho::SUnitTickRecord>();
    moho::SUnitTickReads reads;
    EUnitTickSerial reason = moho::UNIT_CaptureTick(*world.first->unit, false, *input, reads);
    if (reason == EUnitTickSerial::None) {
      reason = moho::UNIT_ComputeTick(*input, *record);
    }
    EXPECT_EQ(reason, rare.mReason) << moho::UNIT_TickSerialName(reason);
    EXPECT_EQ(unit, BytesOf(*world.first->unit));
    EXPECT_EQ(motion, BytesOf(world.first->motion));
    EXPECT_EQ(other, BytesOf(world.second->motion));
    EXPECT_EQ(random, BytesOf(world.random));
  }
}

TEST_F(
  UnitTickSplit,
  AnAircraftIsComputedExactly
)
{
  for (const bool winged : {true, false}) {
    for (const float distance : {12.0f, 3.0f}) {
      SCOPED_TRACE(::testing::Message() << "winged " << winged << ", goal " << distance << " away");
      World world(mBlueprint, kApart);
      Flight flight(world, winged, distance);
      for (int tick = 0; tick < 4; ++tick) {
        SCOPED_TRACE(tick);
        const Vector3f before = flight.unit.GetPosition();
        ASSERT_EQ(Compare(*world.first), "");
        EXPECT_NE(BytesOf(flight.unit.mPendingTransform.pos_), BytesOf(before)) << "it stands in the air";
        flight.Advance();
        ++world.sim->mCurTick;
      }
      EXPECT_LT(flight.unit.mUnitVarDat.mFuelRatio, 0.5f);
      EXPECT_NE(flight.motion.mForce.x, 0.0f);
    }
  }
}

TEST_F(
  UnitTickSplit,
  AnAircraftThatCirclesIsComputedExactly
)
{
  for (const moho::EUnitState work : {moho::UNITSTATE_Building, moho::UNITSTATE_Reclaiming}) {
    for (const bool flipped : {false, true}) {
      for (const bool water : {false, true}) {
        SCOPED_TRACE(::testing::Message() << "state " << work << ", flipped " << flipped << ", water " << water);
        World world(mBlueprint, kApart);
        if (water) {
          world.map.mWaterEnabled = 1u;
          world.map.mWaterElevation = 14.0f;
        }
        Flight straight(world, false);
        straight.motion.mTargetElevation = water ? 14.0f : 10.0f;
        straight.Circle(work);
        straight.motion.mCirclingDirFlipped = flipped;
        for (int tick = 0; tick < 4; ++tick) {
          SCOPED_TRACE(tick);
          ASSERT_EQ(Compare(*world.first), "");
          EXPECT_EQ(straight.motion.mCombatStateTimeoutTick, 1000u) << "it hovers on the spot";
          straight.Advance();
          ++world.sim->mCurTick;
        }
      }
    }
  }
}

TEST_F(
  UnitTickSplit,
  AStunnedAircraftIsComputedExactly
)
{
  World world(mBlueprint, kApart);
  Flight flight(world);
  flight.unit.mUnitVarDat.mStunTicks = 3;
  flight.motion.mHorzEvent = kStopped;
  EXPECT_EQ(Compare(*world.first), "");
  EXPECT_LT(flight.unit.mUnitVarDat.mFuelRatio, 0.5f);
}

TEST_F(
  UnitTickSplit,
  AWrongBitInAnAircraftsRecordIsFound
)
{
  using Record = moho::SUnitTickRecord;
  const struct
  {
    const char* mName;
    std::function<void(Record&)> mSpoil;
  } cases[] = {
    {"physics body",
     [](Record& r) {
    Flip(r.mFlight.mBody.mWorldImpulse);
  }},
    {"force",
     [](Record& r) {
    Flip(r.mFlight.mForce);
  }},
    {"torque",
     [](Record& r) {
    Flip(r.mFlight.mTorque);
  }},
    {"elevation",
     [](Record& r) {
    Flip(r.mFlight.mTargetElevation);
  }},
    {"fuel",
     [](Record& r) {
    Flip(r.mFlight.mFuelRatio);
  }},
    {"unit states",
     [](Record& r) {
    r.mFlight.mStates ^= 1u;
  }},
    {"pending transform", [](Record& r) {
    Flip(r.mPending.pos_.y);
  }},
  };
  for (const auto& wrong : cases) {
    World world(mBlueprint, kApart);
    const Flight flight(world);
    EXPECT_EQ(Compare(*world.first, wrong.mSpoil), wrong.mName);
  }
}

TEST_F(
  UnitTickSplit,
  AnAircraftsRarerStepsStayWhole
)
{
  const struct
  {
    EUnitTickSerial mReason;
    std::function<void(Flight&)> mSetUp;
  } cases[] = {
    {EUnitTickSerial::VertEvent,
     [](Flight& f) {
    f.motion.mVertEvent = moho::UMVE_Up;
  }},
    {EUnitTickSerial::Landing,
     [](Flight& f) {
    f.motion.mLayer = moho::LAYER_Land;
  }},
    {EUnitTickSerial::Landing,
     [](Flight& f) {
    f.motion.mTargetPosition.x -= 9.0f; // close to its goal, and idle for longer than it waits before it lands
    f.motion.mPreparationTick = 1;
    f.world.sim->mCurTick = 100u;
  }},
    {EUnitTickSerial::Carrier,
     [](Flight& f) {
    f.motion.mCarrierEvent = static_cast<moho::EUnitMotionCarrierEvent>(1);
  }},
    {EUnitTickSerial::Circling,
     [](Flight& f) {
    f.blueprint.Air.Winged = 0u;
    f.Circle();
    f.motion.mCombatStateTimeoutTick = 0u; // it draws anew
  }},
    {EUnitTickSerial::FuelEmpty,
     [](Flight& f) {
    f.unit.mUnitVarDat.mFuelRatio = 0.0001f;
  }},
    {EUnitTickSerial::HorzEvent,
     [](Flight& f) {
    f.motion.mHorzEvent = kTopSpeed;
  }},
    {EUnitTickSerial::Layer, [](Flight& f) {
    f.unit.mVarDat.mLayerMask = moho::LAYER_Land;
  }},
  };
  for (const auto& rare : cases) {
    SCOPED_TRACE(moho::UNIT_TickSerialName(rare.mReason));
    World world(mBlueprint, kApart);
    Flight flight(world);
    rare.mSetUp(flight);
    const auto unit = BytesOf(flight.unit);
    const auto motion = BytesOf(flight.motion);
    const auto body = BytesOf(flight.body);
    const auto input = std::make_unique<moho::SUnitTickInput>();
    const auto record = std::make_unique<moho::SUnitTickRecord>();
    moho::SUnitTickReads reads;
    EUnitTickSerial reason = moho::UNIT_CaptureTick(flight.unit, false, *input, reads);
    if (reason == EUnitTickSerial::None) {
      reason = moho::UNIT_ComputeTick(*input, *record);
    }
    EXPECT_EQ(reason, rare.mReason) << moho::UNIT_TickSerialName(reason);
    EXPECT_EQ(unit, BytesOf(flight.unit));
    EXPECT_EQ(motion, BytesOf(flight.motion));
    EXPECT_EQ(body, BytesOf(flight.body));
  }
}

TEST_F(
  UnitTickSplit,
  AHoveringUnitIsComputedExactly
)
{
  SetUpHoverBlueprint(mBlueprint);
  for (const bool water : {false, true}) {
    for (const bool drives : {false, true}) {
      SCOPED_TRACE(::testing::Message() << "water " << water << ", drives " << drives);
      World world(mBlueprint, drives && !water ? kTouching : kApart);
      if (water) {
        world.map.mWaterEnabled = 1u;
        world.map.mWaterElevation = 14.0f;
        world.first->unit->mVarDat.mLayerMask = moho::LAYER_Water;
        world.first->unit->mVarDat.mCurTransform.pos_.y = 14.5f;
      }
      Sway(*world.first);
      if (drives) {
        world.first->Drive(0.35f);
      }
      if (drives && water) {
        world.first->motion.mHorzEvent = kTopSpeed; // nothing it touches slows it down
        world.sim->mCurTick += 3u;                  // it is at its waypoint after one tick
      }
      while (world.sim->mCurTick % 5u != 0u) {
        SCOPED_TRACE(world.sim->mCurTick);
        const auto before = BytesOf(world.first->motion.mWobbleOffset);
        ASSERT_EQ(Compare(*world.first), "");
        EXPECT_NE(BytesOf(world.first->motion.mWobbleOffset), before);
        EXPECT_NE(world.first->unit->mPendingTransform.orient_.x, 0.0f) << "it does not sway";
        ++world.sim->mCurTick;
      }
      EXPECT_EQ(Compare(*world.first), std::string("not split: ") + moho::UNIT_TickSerialName(EUnitTickSerial::Wobble))
        << "every fifth tick draws random numbers";
    }
  }
}

TEST_F(
  UnitTickSplit,
  AWrongBitInAHoveringUnitsRecordIsFound
)
{
  using Record = moho::SUnitTickRecord;
  const struct
  {
    const char* mName;
    std::function<void(Record&)> mSpoil;
  } cases[] = {
    {"tilt",
     [](Record& r) {
    Flip(r.mSway.mTilt);
  }},
    {"wobble",
     [](Record& r) {
    Flip(r.mSway.mWobbleOffset);
  }},
    {"wobble",
     [](Record& r) {
    Flip(r.mSway.mWobbleVelocity);
  }},
    {"pending transform", [](Record& r) {
    Flip(r.mPending.orient_);
  }},
  };
  SetUpHoverBlueprint(mBlueprint);
  for (const auto& wrong : cases) {
    World world(mBlueprint, kApart);
    Sway(*world.first);
    EXPECT_EQ(Compare(*world.first, wrong.mSpoil), wrong.mName);
  }
}

#endif
