// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/path/SNavGoal.h"
#include "moho/entity/Entity.h"
#include "moho/task/CCommandTask.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  template <class T>
  class EntitySetTemplate;

  /**
   * Task lane used for carrier unit launch command flow.
   */
  class CUnitCarrierLaunch : public CCommandTask
  {
  public:
    static scfa::RType* sType;

    /**
     * Initializes one detached carrier-launch task with empty launch-goal state
     * and an unregistered carried-unit set.
     */
    CUnitCarrierLaunch();

    /**
     * Initializes one carrier-launch task from parent dispatch context, copies launch-goal state, collects candidate
     * carried units, and links the set into the simulation registered-set lane.
     */
    CUnitCarrierLaunch(
      CCommandTask* parentTask,
      const SNavGoal& launchGoal,
      const EntitySetTemplate<Unit>& commandUnits
    );

    /**
     * Clears the carrier-launch state bit on the owning unit before normal
     * carried-set and base-task teardown.
     */
    ~CUnitCarrierLaunch() override;

    /**
     * Allocates one carrier-launch task and forwards constructor arguments into
     * in-place construction.
     */
    static CUnitCarrierLaunch*
    Create(CCommandTask* parentTask, const SNavGoal* launchGoal, const EntitySetTemplate<Unit>* commandUnits);

    /**
     * Executes one carrier-launch task tick.
     */
    int Execute() override;

    /**
     * Serializes the `CCommandTask` base, launch goal, launch-state bool, and
     * carried-unit set.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Deserializes the `CCommandTask` base, launch goal, launch-state bool, and
     * carried-unit set.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

  public:
    SNavGoal mLaunchGoal;
    bool mHasCarrierTransportedUnit;
    EntitySetTemplate<Unit> mCarriedUnits;
  };
} // namespace moho
