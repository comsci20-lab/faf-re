// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/containers/TDatList.h"
#include "moho/path/SNavGoal.h"
#include "moho/sim/SOCellPos.h"
#include "moho/unit/Broadcaster.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  class Entity;
  class Unit;
  class CAiPathNavigator;

  enum EAiNavigatorStatus : std::int32_t
  {
    AINAVSTATUS_Idle = 0,
    AINAVSTATUS_Thinking = 1,
    AINAVSTATUS_Steering = 2,
  };

  enum EAiNavigatorEvent : std::int32_t
  {
    AINAVEVENT_Failed = 0,
    AINAVEVENT_Aborted = 1,
    AINAVEVENT_Succeeded = 2,
    AINAVEVENT_ResumeTask = 3,
  };

  /**
   * Packed grid-cell path payload used by land navigation callbacks.
   */
  struct SNavPath
  {
    SOCellPos* start;
    SOCellPos* finish;
    SOCellPos* capacity;

    [[nodiscard]] std::size_t Count() const noexcept;
    [[nodiscard]] std::int32_t CountInt() const noexcept;
    [[nodiscard]] std::size_t CapacityCount() const noexcept;

    void ClearContent() noexcept;
    void FreeStorage() noexcept;
    void EnsureCapacity(std::size_t requiredCount);

    /**
     * Assigns one path span payload into this path storage while reusing or
     * reinitializing backing allocation as needed.
     */
    void AssignCopy(const SNavPath& src);

    /**
     * Inserts one front range into this path span with vector-style growth and
     * stable ordering semantics.
     */
    void PrependCells(const SOCellPos* begin, const SOCellPos* end);
    void AppendCell(const SOCellPos& cell);
  };

  class IAiNavigator : public Broadcaster<EAiNavigatorEvent>
  {
  public:
    IAiNavigator() = default;

    virtual ~IAiNavigator();

    /**
     * Loads IAiNavigator broadcaster listener payload through reflected
     * `Broadcaster<EAiNavigatorEvent>` metadata.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves IAiNavigator broadcaster listener payload through reflected
     * `Broadcaster<EAiNavigatorEvent>` metadata.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    virtual Unit* GetUnit() = 0;

    virtual void SetGoal(const SAiNavigatorGoal& goal) = 0;

    /**
     * Points this navigator at a live entity instead of a fixed goal cell, so the mover keeps chasing it as it moves.
     * The destination is an `Entity`.
     */
    virtual void SetDestUnit(Entity* destinationEntity) = 0;

    virtual void AbortMove() = 0;

    virtual void BroadcastResumeTaskEvent() = 0;

    virtual void SetSpeedThroughGoal(bool enabled) = 0;

    [[nodiscard]]
    virtual moho::math::Vector3f GetCurrentTargetPos() const = 0;

    [[nodiscard]]
    virtual moho::math::Vector3f GetGoalPos() const = 0;

    [[nodiscard]]
    virtual EAiNavigatorStatus GetStatus() const = 0;

    [[nodiscard]]
    virtual bool HasGoodPath() const = 0;

    [[nodiscard]]
    virtual bool FollowingLeader() const = 0;

    virtual void IgnoreFormation(bool ignore) = 0;

    [[nodiscard]]
    virtual bool IsIgnoringFormation() const = 0;

    [[nodiscard]]
    virtual bool AtGoal() const = 0;

    [[nodiscard]]
    virtual bool CanPathTo(moho::math::Vector3f* outTargetPos, const SAiNavigatorGoal& goal) const = 0;

    virtual void Func1() = 0;

    [[nodiscard]]
    virtual SNavPath* GetNavPath() const = 0;

    virtual void PushStack(LuaPlus::LuaState* luaState) = 0;

    [[nodiscard]]
    virtual bool NavigatorMakeIdle() = 0;

  public:
    static scfa::RType* sType;
  };

  /**
   * Allocates one `CAiNavigatorLand` for `unit` and returns it through the
   * `IAiNavigator` interface pointer. Returns null when allocation fails.
   */
  [[nodiscard]] IAiNavigator* AI_CreatePathingNavigator(Unit* unit);

  /**
   * Allocates one `CAiNavigatorAir` for `unit` and returns it through the
   * `IAiNavigator` interface pointer. Returns null when allocation fails.
   */
  [[nodiscard]] IAiNavigator* AI_CreateAirNavigator(Unit* unit);

  /**
   * Registers the broadcaster reflection lane for `EAiNavigatorEvent` and
   * installs process-exit cleanup.
   */
  void register_RBroadcasterRType_EAiNavigatorEvent();

  /**
   * Registers the listener reflection lane for `EAiNavigatorEvent` and installs
   * process-exit cleanup.
   */
  void register_RListenerRType_EAiNavigatorEvent();

} // namespace moho
