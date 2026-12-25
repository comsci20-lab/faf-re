// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/math/Vector3f.h"
#include "moho/misc/CEconomyEvent.h"
#include "moho/misc/Listener.h"
#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"
#include "moho/unit/ECommandEvent.h"

namespace moho
{
  class CAiTarget;
  class CUnitCommand;
  class Entity;

  /**
   * runtime layout used by reclaim-task reflection constructors.
   */
  class CUnitReclaimTask : public CCommandTask, public Listener<ECommandEvent>
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitReclaimTask
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;

    /**
     * Initializes reclaim-task command/listener base slices and resets task
     * runtime lanes used by reflection allocation paths.
     */
    CUnitReclaimTask();

    /**
     * Initializes one reclaim task from dispatch context, target entity, and target position snapshot, then seeds
     * economy/request and command-listener lanes.
     */
    CUnitReclaimTask(CCommandTask* parentTask, Entity* targetEntity, const moho::math::Vector3f& targetPos);

    /**
     * Unlinks reclaim listeners/requests, clears reclaim/focus runtime state on
     * owner and target units, and tears down task/listener base slices.
     */
    ~CUnitReclaimTask() override;

    /**
     * Refreshes reclaim target from current command payload, rebinds unit focus
     * target, clears per-task progress state, and wakes owner task thread.
     */
    void OnEvent(ECommandEvent event) override;

    /**
     * Runs reclaim task state transitions: validates target lanes, handles approach/setup, evaluates reclaim costs,
     * applies per-tick reclaim materialization, and credits reclaimed resources to army economy totals.
     */
    [[nodiscard]] int TaskTick();

    /**
     * Dispatches the command-task execute slot into `TaskTick`.
     */
    int Execute() override;

    /**
     * Loads base command-task state and reclaim-task payload lanes, then
     * swaps owned economy request pointer ownership from archive state.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves base command-task state and reclaim-task payload lanes including
     * tracked pointer ownership for command and economy request references.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    WeakPtr<Entity> mTargetEntity;
    bool mTargetHasNoMotor;
    moho::math::Vector3f mTargetPosition;
    float mReclaimRate;
    SEconValue mReclaimPerSecond;
    CUnitCommand* mCommand;
    bool mHasStarted;
    CEconRequest* mConsumptionData;

  private:
    /**
     * Toggles reclaim-script active state and dispatches
     * `OnStartReclaim`/`OnStopReclaim` callbacks when state changes.
     */
    void SetReclaimScriptActive(bool active);
  };

  /**
   * Spawns one `CUnitReclaimTask` under `parentTask` aimed at whatever `target` resolves to, using the target's gun
   * position.
   */
  void IssueReclaimTask(CCommandTask* parentTask, const CAiTarget& target);
} // namespace moho

namespace scfa
{
  /**
   * Builds one typed reflection reference for `moho::CUnitReclaimTask*`,
   * preserving dynamic-derived ownership and base-offset adjustment.
   */
  scfa::RRef* RRef_CUnitReclaimTask(scfa::RRef* outRef, moho::CUnitReclaimTask* value);
} // namespace scfa
