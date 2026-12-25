// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/misc/WeakPtr.h"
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
  class CUnitCommand;
  template <class T>
  class EntitySetTemplate;

  /**
   * Task lane used by transport unload command flow.
   */
  class CUnitUnloadUnits : public CCommandTask
  {
  public:
    /**
     * Initializes one detached unload-units task with cleared goal/set/link
     * lanes.
     */
    CUnitUnloadUnits();

    /**
     * Clears owner-unit unload state, requests variable-data refresh, unlinks
     * task-owner weak-link lane, then tears down base task state.
     */
    ~CUnitUnloadUnits() override;

    /**
     * Initializes one unload-units task from dispatch context, copies unload goal rectangle state, collects eligible
     * transported units, links the loaded-unit set into EntityDB, and updates owner unit unload state.
     */
    CUnitUnloadUnits(
      CUnitCommand* ownerCommand,
      CCommandTask* dispatchTask,
      const SNavGoal& unloadGoal,
      const EntitySetTemplate<Unit>& commandUnits
    );

    /**
     * Allocates one unload-units task and forwards constructor arguments into
     * in-place construction.
     */
    static CUnitUnloadUnits* Create(
      CCommandTask* dispatchTask,
      const SNavGoal* unloadGoal,
      const EntitySetTemplate<Unit>* commandUnits,
      CUnitCommand* ownerCommand
    );

    /**
     * Runs unload state transitions, detaches transported units, lands/warps them onto valid map positions, and
     * optionally issues one follow-up move command toward the unload goal.
     */
    int Execute() override;

    /**
     * Reads base command-task state, unload-goal payload, task-state booleans,
     * and loaded-unit entity-set lanes from archive storage.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes base command-task state, unload-goal payload, task-state booleans,
     * and loaded-unit entity-set lanes into archive storage.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    EntitySetTemplate<Unit> mLoadedUnits;
    SNavGoal mUnloadGoal;
    bool mIsStagingPlatform;
    bool mHasEligibleLoadedUnits;
    WeakPtr<CUnitCommand> mOwnerCommandLinkLane;
  };
} // namespace moho
