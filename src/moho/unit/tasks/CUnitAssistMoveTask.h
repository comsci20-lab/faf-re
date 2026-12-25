// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/Vector3.h"
#include "moho/path/SNavGoal.h"
#include "moho/task/CCommandTask.h"

namespace scfa
{
  class RRef;
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  template <class T>
  class EntitySetTemplate;
  class Unit;

  class CUnitAssistMoveTask final : public CCommandTask
  {
  public:
    /**
     * Builds one default assist-move task lane with zeroed dispatch/goal state.
     */
    CUnitAssistMoveTask();

    /**
     * Initializes one assist-move task from parent command-task context and
     * cached move-goal payload, then enables `UNITSTATE_AssistMoving`.
     */
    CUnitAssistMoveTask(CCommandTask* dispatchTask, const SNavGoal& moveGoal);

    /**
     * Clears assist-move unit state and loaded-unit command queues, then
     * unreserves transport unattached slots.
     */
    ~CUnitAssistMoveTask() override;

    /**
     * Allocates one assist-move task and forwards constructor arguments.
     */
    [[nodiscard]] static CUnitAssistMoveTask* Create(CCommandTask* dispatchTask, const SNavGoal* moveGoal);

    /**
     * Deserializes base command-task, dispatch pointer, move-goal payload,
     * goal world-position vector, and pathfinding-candidate flag.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Serializes base command-task, dispatch pointer, move-goal payload,
     * goal world-position vector, and pathfinding-candidate flag.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Advances assist-move task state through wait/start/process transitions.
     */
    int Execute() override;

    /**
     * Collects eligible pickup units near the assist goal and dispatches
     * load-task or unload-task progression state transitions.
     */
    void Wait();

    /**
     * Chooses unload target cell from carried-unit command context and
     * dispatches one `CUnitUnloadUnits` child task.
     */
    void Start();

    /**
     * Dispatches one move task using this assist task's cached goal and
     * parent dispatch lane, then marks this task complete.
     */
    void IssueMoveTaskAndComplete();

    /**
     * Builds one candidate set of loadable allied mobile land units near
     * this assist task's context and writes filtered results into `outUnits`.
     */
    EntitySetTemplate<Unit>* GetEntitiesAlreadyAtLoc(EntitySetTemplate<Unit>* outUnits);

  public:
    static scfa::RType* sType;

    CCommandTask* mDispatchTask;
    SNavGoal mMoveGoal;
    moho::math::Vector3f mMoveGoalWorldPosition;
    std::uint8_t mHasPathFindingPickupCandidate;
  };
} // namespace moho

namespace scfa
{
} // namespace scfa
