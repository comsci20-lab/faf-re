// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "platform/FieldOrder.h"
#include <cstddef>
#include <cstdint>

#include "gpg/core/reflection/Reflection.h"
#include "moho/ai/IAiNavigator.h"
#include "moho/misc/WeakPtr.h"
#include "moho/sim/SOCellPos.h"
#include "moho/unit/Broadcaster.h"
#include "Wm3Vector3.h"

struct lua_State;

namespace moho
{
  class CAiPathFinder;
  class Sim;
  class Unit;

  /**
   * Recovered CAiPathNavigator runtime state.
   *
   * Evidence:
   * - Constructor/destructor/layout: FUN_005AD3E0, FUN_005A44B0.
   * - Goal/path-state helpers: FUN_005AD6E0, FUN_005AD800, FUN_005AD8B0, FUN_005AD9C0, FUN_005ADBA0.
   * - Tick/update chain: FUN_005AE2D0.
   */
  enum EAiPathNavigatorState : std::int32_t
  {
    AIPATHNAVSTATE_Idle = 0,
    AIPATHNAVSTATE_Failed = 1,
    AIPATHNAVSTATE_Thinking = 2,
    AIPATHNAVSTATE_PathEvent3 = 3,
    AIPATHNAVSTATE_PathEvent4 = 4,
    AIPATHNAVSTATE_HasPath = 5,
    AIPATHNAVSTATE_FollowingLeader = 6,
  };

  /**
   * VFTABLE: 0x00E1C66C
   * COL:  0x00E725D8
   *
   * RTTI: `Listener<NavPath const&>` at +0x00, its node at +0x04 on the path
   * finder's ring; the one vtable slot is `OnEvent`.
   */
  class CAiPathNavigator : public Listener<const SNavPath&>
  {
  public:
    /**
     * Address: 0x005AD5C0 (FUN_005AD5C0, default ctor used by RTTI NewRef/CtrRef)
     *
     * What it does:
     * Initializes one detached navigator object with null pathfinder/sim lanes
     * for reflection-managed construction paths.
     */
    CAiPathNavigator();

    /**
     * Address: 0x005AD3E0 (FUN_005AD3E0, unit ctor)
     */
    explicit CAiPathNavigator(Unit* unit);

    /**
     * Address: 0x005A44B0 (FUN_005A44B0, core dtor body)
     * Address: 0x005A44C0 (FUN_005A44C0, duplicated thunked entry)
     */
    ~CAiPathNavigator();

    /**
     * Address: 0x005AEEB0 (FUN_005AEEB0)
     *
     * What it does:
     * Consumes one pathfinding callback payload and updates path-state machine.
     * Several exits leave EAX unset (0x005AF004, 0x005AF16F), so the override
     * returns nothing.
     */
    void OnEvent(const SNavPath& path) override;

    /**
     * Address: 0x005AD6E0 (FUN_005AD6E0)
     *
     * What it does:
     * Replaces active goal payload and resets formation-follow sidecars.
     */
    void ConfigureGoal(const SAiNavigatorGoal& goal, bool ignoreFormation);

    /**
     * Address: 0x005AD9C0 (FUN_005AD9C0)
     *
     * What it does:
     * Clears active path/state/link flags and returns to idle path state.
     */
    void ResetPathState();

    /**
     * Address: 0x005ADBA0 (FUN_005ADBA0)
     *
     * What it does:
     * Enters thinking state and initializes formation-follow gating flags.
     */
    void BeginThinking();

    /**
     * Address: 0x005ADFE0 (FUN_005ADFE0)
     *
     * What it does:
     * Starts or refreshes one path-query request cycle for the current goal.
     */
    void RequestPath(std::int32_t requestMode);

    /**
     * Address: 0x005AE210 (FUN_005AE210)
     *
     * What it does:
     * Converts world position to current-cell position using active footprint.
     */
    void SetCurrentPosition(const Wm3::Vector3f& position);

    /**
     * Address: 0x005AE2D0 (FUN_005AE2D0)
     *
     * What it does:
     * Main path tick update: progresses state, formation-follow, and repath gates.
     */
    void UpdateCurrentPosition(const Wm3::Vector3f& position);

    /**
     * Address: 0x005AD800 (FUN_005AD800)
     */
    [[nodiscard]]
    bool IsCellInGoal(const SOCellPos& cellPos) const;

    /**
     * Address: 0x005AD8B0 (FUN_005AD8B0)
     */
    [[nodiscard]]
    Wm3::Vector3f GetTargetPos() const;

    /**
     * Address: 0x005ADAD0 (FUN_005ADAD0 callsite from FUN_005A3CD0)
     */
    [[nodiscard]]
    bool CanPathTo(const SAiNavigatorGoal& goal, Wm3::Vector3f* outTargetPos) const;

    /**
     * Address: 0x005B0F10 (FUN_005B0F10, Moho::CAiPathNavigator::MemberDeserialize)
     *
     * What it does:
     * Loads one serialized navigator state payload from archive storage.
     */
    void MemberDeserialize(gpg::ReadArchive* archive, int version);

    /**
     * Address: 0x005B12A0 (FUN_005B12A0, Moho::CAiPathNavigator::MemberSerialize)
     *
     * What it does:
     * Saves one serialized navigator state payload to archive storage.
     */
    void MemberSerialize(gpg::WriteArchive* archive, int version);

    [[nodiscard]]
    SNavPath* GetPath() noexcept
    {
      return &mPath;
    }

    [[nodiscard]]
    const SNavPath* GetPath() const noexcept
    {
      return &mPath;
    }

  private:
    /**
     * Address: 0x005AEC70 (FUN_005AEC70)
     *
     * What it does:
     * Issues a short-horizon continuation path request from the current active path front.
     */
    void RequestContinuationPath(std::int32_t requestMode);

    /**
     * Address: 0x005AF6D0 (FUN_005AF6D0)
     *
     * What it does:
     * Pops the consumed path prefix, updates current target cell, and enters has-path state.
     */
    void SetTargetPoint(std::int32_t targetIndex);

    /**
     * Address: 0x005AF7E0 (FUN_005AF7E0)
     *
     * What it does:
     * Chooses one reachable target point from the active path and applies it.
     */
    [[nodiscard]]
    bool TryAdvanceTargetPoint();

  public:
    static gpg::RType* sType;

    SCFA_PACKED_PLACE(EAiPathNavigatorState mState);             // +0x0C
    SCFA_PACKED_PLACE(CAiPathFinder* mPathFinder);               // +0x10
    SCFA_PACKED_PLACE(SNavPath mPath);                           // +0x14
    SCFA_PACKED_PLACE(SOCellPos mCurrentPos);                    // +0x24
    SCFA_PACKED_PLACE(SOCellPos mTargetPos);                     // +0x28
    SCFA_PACKED_PLACE(Sim* mSim);                                // +0x58
    SCFA_PACKED_PLACE(std::int32_t mPathRetryDelayFrames);       // +0x64
    SCFA_PACKED_PLACE(std::int32_t mNoForwardDistanceFailCount); // +0x68
    SCFA_PACKED_PLACE(float mRepathDistanceThreshold);           // +0x6C
    SCFA_PACKED_PLACE(std::int32_t mLastRepathTick);             // +0x70
    SCFA_PACKED_PLACE(std::int32_t mNoProgressTickCount);        // +0x74
    SCFA_PACKED_PLACE(std::int32_t mLastFormationSyncTick);      // +0x78
    SCFA_PACKED_PLACE(Wm3::Vector3f mLeaderTargetPos);           // +0x84
    SCFA_PACKED_PLACE(std::uint8_t mIsInFormation);              // +0x90
    SCFA_PACKED_PLACE(std::uint8_t mLeaderBusy);                 // +0x91 (leader builder busy gate)
    SCFA_PACKED_PLACE(std::uint8_t mHasLeaderTargetPos);         // +0x92
    SCFA_PACKED_PLACE(std::uint8_t mHasForwardProbe);            // +0x93
    SCFA_PACKED_PLACE(std::uint8_t mRepathRequested);            // +0x94
    SCFA_PACKED_PLACE(std::uint8_t mUseExtendedPathProbe);       // +0x95
    SCFA_PACKED_PLACE(std::uint8_t mTargetWithinOneCell);        // +0x96
    SCFA_PACKED_PLACE(std::uint8_t mPad97);                      // +0x97
    SCFA_PACKED_PLACE(std::int32_t mPathRequestMode);            // +0x98
    SCFA_PACKED_PLACE(std::int32_t mPathRequestCountdown);       // +0x9C
    SCFA_PACKED_PLACE(std::int32_t mTickBucket7);                // +0xA0
    SCFA_RETAIL_PLACE(EAiPathNavigatorState mState);             // +0x0C
    SCFA_RETAIL_PLACE(CAiPathFinder* mPathFinder);               // +0x10
    SCFA_RETAIL_PLACE(SNavPath mPath);                           // +0x14
    SCFA_RETAIL_PLACE(SOCellPos mCurrentPos);                    // +0x24
    SCFA_RETAIL_PLACE(SOCellPos mTargetPos);                     // +0x28
    std::uint32_t mLastBlockedCell;           // +0x2C
    SAiNavigatorGoal mGoal;                   // +0x30
    std::uint32_t mLastPathLayerToken;        // +0x54
    SCFA_RETAIL_PLACE(Sim* mSim);             // +0x58
    std::int32_t mLastPathNodeIndex;          // +0x5C
    std::int32_t mPathSearchFailCount;        // +0x60
    SCFA_RETAIL_PLACE(std::int32_t mPathRetryDelayFrames);       // +0x64
    SCFA_RETAIL_PLACE(std::int32_t mNoForwardDistanceFailCount); // +0x68
    SCFA_RETAIL_PLACE(float mRepathDistanceThreshold);           // +0x6C
    SCFA_RETAIL_PLACE(std::int32_t mLastRepathTick);             // +0x70
    SCFA_RETAIL_PLACE(std::int32_t mNoProgressTickCount);        // +0x74
    SCFA_RETAIL_PLACE(std::int32_t mLastFormationSyncTick);      // +0x78
    WeakPtr<Unit> mLeaderLink;                // +0x7C
    SCFA_RETAIL_PLACE(Wm3::Vector3f mLeaderTargetPos);     // +0x84
    SCFA_RETAIL_PLACE(std::uint8_t mIsInFormation);        // +0x90
    SCFA_RETAIL_PLACE(std::uint8_t mLeaderBusy);           // +0x91 (leader builder busy gate)
    SCFA_RETAIL_PLACE(std::uint8_t mHasLeaderTargetPos);   // +0x92
    SCFA_RETAIL_PLACE(std::uint8_t mHasForwardProbe);      // +0x93
    SCFA_RETAIL_PLACE(std::uint8_t mRepathRequested);      // +0x94
    SCFA_RETAIL_PLACE(std::uint8_t mUseExtendedPathProbe); // +0x95
    SCFA_RETAIL_PLACE(std::uint8_t mTargetWithinOneCell);  // +0x96
    SCFA_RETAIL_PLACE(std::uint8_t mPad97);                // +0x97
    SCFA_RETAIL_PLACE(std::int32_t mPathRequestMode);      // +0x98
    SCFA_RETAIL_PLACE(std::int32_t mPathRequestCountdown); // +0x9C
    SCFA_RETAIL_PLACE(std::int32_t mTickBucket7);          // +0xA0
    std::int32_t mTickBucket13;               // +0xA4
  };

  SCFA_LAYOUT_ASSERT(sizeof(CAiPathNavigator) == 0xA8, "CAiPathNavigator size must be 0xA8");
  SCFA_LAYOUT_ASSERT(offsetof(CAiPathNavigator, mState) == 0x0C, "CAiPathNavigator::mState offset must be 0x0C");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mPathFinder) == 0x10,
    "CAiPathNavigator::mPathFinder offset must be 0x10"
  );
  SCFA_LAYOUT_ASSERT(offsetof(CAiPathNavigator, mPath) == 0x14, "CAiPathNavigator::mPath offset must be 0x14");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mCurrentPos) == 0x24,
    "CAiPathNavigator::mCurrentPos offset must be 0x24"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mTargetPos) == 0x28,
    "CAiPathNavigator::mTargetPos offset must be 0x28"
  );
  SCFA_LAYOUT_ASSERT(offsetof(CAiPathNavigator, mGoal) == 0x30, "CAiPathNavigator::mGoal offset must be 0x30");
  SCFA_LAYOUT_ASSERT(offsetof(CAiPathNavigator, mSim) == 0x58, "CAiPathNavigator::mSim offset must be 0x58");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mLeaderLink) == 0x7C,
    "CAiPathNavigator::mLeaderLink offset must be 0x7C"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mLeaderTargetPos) == 0x84,
    "CAiPathNavigator::mLeaderTargetPos offset must be 0x84"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mIsInFormation) == 0x90,
    "CAiPathNavigator::mIsInFormation offset must be 0x90"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mLeaderBusy) == 0x91,
    "CAiPathNavigator::mLeaderBusy offset must be 0x91"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mHasLeaderTargetPos) == 0x92,
    "CAiPathNavigator::mHasLeaderTargetPos offset must be 0x92"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mHasForwardProbe) == 0x93,
    "CAiPathNavigator::mHasForwardProbe offset must be 0x93"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mRepathRequested) == 0x94,
    "CAiPathNavigator::mRepathRequested offset must be 0x94"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mUseExtendedPathProbe) == 0x95,
    "CAiPathNavigator::mUseExtendedPathProbe offset must be 0x95"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mTargetWithinOneCell) == 0x96,
    "CAiPathNavigator::mTargetWithinOneCell offset must be 0x96"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mPathRequestMode) == 0x98,
    "CAiPathNavigator::mPathRequestMode offset must be 0x98"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mPathRequestCountdown) == 0x9C,
    "CAiPathNavigator::mPathRequestCountdown offset must be 0x9C"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mTickBucket7) == 0xA0,
    "CAiPathNavigator::mTickBucket7 offset must be 0xA0"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiPathNavigator, mTickBucket13) == 0xA4,
    "CAiPathNavigator::mTickBucket13 offset must be 0xA4"
  );

  class CScrLuaInitForm;

  /**
   * Address: 0x01292AB4 (FAF patch data, 50.0f at start)
   *
   * The farthest a path node may lie from the unit's cell and still become its
   * next target point. FAF's sim scripts set it to 9999 when a game starts and
   * after a load (`SetupPathfinding` in simInit.lua). It is sim state that lives
   * outside the sim, so an exact save carries it (`Sim::SerializeSaveBody`).
   */
  extern float gNavigatorPersonalPosMaxDistance;

  /**
   * Address: 0x0128CDA7 (FAF patch, cfunc_SetNavigatorPersonalPosMaxDistance)
   *
   * What it does:
   * FAF extension: stores `luaL_optnumber(L, 1, 50)` as the farthest a path
   * node may lie from the unit and still become its next target point.
   */
  int cfunc_SetNavigatorPersonalPosMaxDistance(lua_State* luaContext);

  /**
   * What it does:
   * Publishes the FAF global `SetNavigatorPersonalPosMaxDistance(distance)`
   * Lua binder definition.
   */
  CScrLuaInitForm* func_SetNavigatorPersonalPosMaxDistance_LuaFuncDef();
} // namespace moho
