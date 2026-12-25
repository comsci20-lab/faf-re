// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/CAiTarget.h"
#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"
#include "moho/math/Quaternion.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Unit;
  class VTransform;

  class CUnitCallTeleport : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitCallTeleport
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;

    CUnitCallTeleport() = default;

    /**
     * Initializes a teleport-call task using parent dispatch context, binds a weak target-unit link, clears runtime
     * flags, and sets the teleport state bit on the owning unit.
     */
    CUnitCallTeleport(CCommandTask* parentTask, Unit* targetUnit);

    /**
     * Clears call-teleport state flags on the owner unit, removes transport waiting/pickup links when needed, publishes
     * dispatch result, and unlinks the weak transport-unit lane.
     */
    ~CUnitCallTeleport() override;

    /**
     * Loads base command-task state plus teleport-task weak-unit and status
     * flags from archive data.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Saves base command-task state plus teleport-task weak-unit and status
     * flags into archive data.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Runs teleport-call state transitions between pickup staging, attach
     * movement, and teleport-task spawn while keeping O-grid occupancy state.
     */
    int Execute() override;

  private:
    /**
     * Builds one ground-target payload from world position, clears entity-link
     * lanes, and resets target-point/mobile flags.
     */
    [[nodiscard]] static CAiTarget BuildGroundTeleportTarget(const moho::math::Vector3f& worldPos) noexcept;

  public:
    WeakPtr<Unit> mTargetTransportUnit;
    bool mCompletedSuccessfully;
    bool mIsOccupying;
  };

  class CUnitTeleportTask : public CCommandTask
  {
  public:
    static scfa::RType* sType;

    /**
     * `CUnitTeleportTaskTypeInfo::NewRef` and its `CtrRef` sibling: the default construction the reflection factory
     * needs.
     */
    CUnitTeleportTask();

    /**
     * Initializes one teleport execution task with copied target payload,
     * weak-linked beacon lane, and source orientation snapshot.
     */
    CUnitTeleportTask(
      CCommandTask* parentTask,
      const CAiTarget& target,
      Unit* teleportBeaconUnit,
      const VTransform& sourceTransform
    );

    /**
     * Clears unit teleport state, publishes dispatch result, restores motion
     * collision processing, and unlinks beacon/target weak references.
     */
    ~CUnitTeleportTask() override;

    /**
     * Allocates one teleport execution task and forwards constructor arguments
     * into in-place construction.
     */
    static CUnitTeleportTask*
    Create(CAiTarget* target, CCommandTask* parentTask, Unit* teleportBeaconUnit, const VTransform* sourceTransform);

    /**
     * Runs teleport execution state transitions, validating beacon readiness, reserving teleport placement viability,
     * and dispatching script callback payloads for teleport application.
     */
    int Execute() override;

    /**
     * Loads base `CCommandTask` state plus teleport target, beacon weak-link,
     * and source-orientation lanes from archive data.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes base `CCommandTask` state plus teleport target, beacon weak-link,
     * and source-orientation lanes to archive data.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    CAiTarget mTarget;
    WeakPtr<Unit> mTeleportBeaconUnit;
    moho::math::Quaternionf mOrientation;
  };

  /**
   * A distinct single-inheritance derived class of
   * `scfa::SerSaveLoadHelper<CUnitTeleportTask>`, not a bare template instantiation.
   */
  class CUnitTeleportTaskSerializer final : public scfa::SerSaveLoadHelper<CUnitTeleportTask>
  {};

  /**
   * Forces this translation unit's global `CUnitTeleportTaskSerializer`
   * instance to link into the reflection bootstrap sequence.
   */
  void register_CUnitTeleportTaskSerializer();
} // namespace moho

namespace scfa
{
} // namespace scfa
