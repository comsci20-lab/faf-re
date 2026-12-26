// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>

#include "UnitAttributes.h"
#include "scfa/core/containers/String.h"
#include "lua/LuaObject.h"
#include "moho/misc/WeakObject.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  /**
   * Lexical/value mapping from EUnitStateTypeInfo registration:
   */
  enum EUnitState : std::int32_t
  {
    UNITSTATE_None = 0,
    UNITSTATE_Immobile = 1, // whoever changes this bit on a sim unit calls AI_WakeSteering after it
    UNITSTATE_Moving = 2,
    UNITSTATE_Attacking = 3,
    UNITSTATE_Guarding = 4,
    UNITSTATE_Building = 5,
    UNITSTATE_Upgrading = 6,
    UNITSTATE_WaitingForTransport = 7,
    UNITSTATE_TransportLoading = 8,
    UNITSTATE_TransportUnloading = 9,
    UNITSTATE_MovingDown = 10,
    UNITSTATE_MovingUp = 11,
    UNITSTATE_Patrolling = 12,
    UNITSTATE_Busy = 13,
    UNITSTATE_Attached = 14,
    UNITSTATE_BeingReclaimed = 15,
    UNITSTATE_Repairing = 16,
    UNITSTATE_Diving = 17,
    UNITSTATE_Surfacing = 18,
    UNITSTATE_Teleporting = 19,
    UNITSTATE_Ferrying = 20,
    UNITSTATE_WaitForFerry = 21,
    UNITSTATE_AssistMoving = 22,
    UNITSTATE_PathFinding = 23,
    UNITSTATE_ProblemGettingToGoal = 24,
    UNITSTATE_NeedToTerminateTask = 25,
    UNITSTATE_Capturing = 26,
    UNITSTATE_BeingCaptured = 27,
    UNITSTATE_Reclaiming = 28,
    UNITSTATE_AssistingCommander = 29,
    UNITSTATE_Refueling = 30,
    UNITSTATE_GuardBusy = 31,
    UNITSTATE_ForceSpeedThrough = 32,
    UNITSTATE_UnSelectable = 33,
    UNITSTATE_DoNotTarget = 34,
    UNITSTATE_LandingOnPlatform = 35,
    UNITSTATE_CannotFindPlaceToLand = 36,
    UNITSTATE_BeingUpgraded = 37,
    UNITSTATE_Enhancing = 38,
    UNITSTATE_BeingBuilt = 39,
    UNITSTATE_NoReclaim = 40,
    UNITSTATE_NoCost = 41,
    UNITSTATE_BlockCommandQueue = 42,
    UNITSTATE_MakingAttackRun = 43,
    UNITSTATE_HoldingPattern = 44,
    UNITSTATE_SiloBuildingAmmo = 45,
  };
  enum ELayer : std::int32_t;
  using EntId = std::int32_t;
  class IUnit;
  struct RUnitBlueprint;
  class STIMap;
  class StatItem;
  class Unit;
  class UserUnit;
  class VTransform;
} // namespace moho

namespace moho
{
  class IUnit : public WeakObject
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes the `IUnit` base object by setting the weak-link head lane to
     * null and installing the `IUnit` vtable.
     */
    IUnit() noexcept;

    virtual Unit const* IsUnit() const;

    virtual Unit* IsUnit();

    virtual UserUnit const* IsUserUnit() const;

    virtual UserUnit* IsUserUnit();

    virtual EntId GetEntityId() const = 0;

    virtual moho::math::Vector3f const& GetPosition() const = 0;

    virtual VTransform const& GetTransform() const = 0;

    virtual RUnitBlueprint const* GetBlueprint() const = 0;

    virtual LuaPlus::LuaObject GetLuaObject() = 0;

    virtual float CalcTransportLoadFactor() const = 0;

    virtual bool IsDead() const = 0;

    virtual bool DestroyQueued() const = 0;

    virtual bool IsMobile() const = 0;

    virtual bool IsBeingBuilt() const = 0;

    virtual bool IsNavigatorIdle() const = 0;

    virtual bool IsUnitState(EUnitState) const = 0;

    virtual UnitAttributes& GetAttributes() = 0;

    virtual UnitAttributes const& GetAttributes() const = 0;

    virtual StatItem* GetStat(scfa::StrArg, std::string const&) = 0;

    virtual StatItem* GetStat(scfa::StrArg, float const&) = 0;

    virtual StatItem* GetStat(scfa::StrArg, int const&) = 0;

    virtual StatItem* GetStat(scfa::StrArg) = 0;

    /**
     * Computes spawn elevation from layer mask, map terrain/water surface, and
     * UnitAttributes::spawnElevationOffset.
     */
    static float
    CalcSpawnElevation(const STIMap* map, ELayer layer, VTransform transform, const UnitAttributes& attributes);
  };
} // namespace moho
