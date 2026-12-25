// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/misc/Listener.h"
#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"
#include "moho/unit/ECommandEvent.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CUnitCommand;
  class Unit;

  /**
   * Runtime owner for unit-sacrifice command task state.
   */
  class CUnitSacrificeTask : public CCommandTask, public Listener<ECommandEvent>
  {
  public:
    /**
     * Deserializes sacrifice-task runtime state (base command-task lane, current
     * command pointer lane, and weak target unit lane).
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes sacrifice-task runtime state (base command-task lane, current
     * command pointer lane, and weak target unit lane).
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Initializes one detached sacrifice-task lane with default listener-link,
     * null current-command pointer, and cleared weak target lane.
     */
    CUnitSacrificeTask();

    /**
     * Initializes one sacrifice-task lane from parent command-task and command
     * payload ownership context.
     */
    CUnitSacrificeTask(CCommandTask* parentTask, Unit* targetUnit);

    /**
     * Unlinks command/listener lanes, clears repairing-state ownership bits,
     * writes dispatch result state, and tears down weak-target ownership links.
     */
    ~CUnitSacrificeTask() override;

    /**
     * Allocates one sacrifice-task object and forwards constructor arguments
     * into in-place construction.
     */
    [[nodiscard]] static CUnitSacrificeTask* Create(CCommandTask* parentTask, Unit* targetUnit);

    /**
     * Runs the three-phase sacrifice state machine. `Preparing` walks the owning unit to the recipient (redirecting to
     * the recipient's factory while it is still being built, or to its upgrade successor).
     */
    int Execute() override;

    /**
     * Refreshes target-unit weak ownership from current command payload, resets task state to preparing, and wakes the
     * owner thread for an immediate tick.
     */
    void OnEvent(ECommandEvent event) override;

  public:
    CUnitCommand* mCommand;
    WeakPtr<Unit> mTargetUnit;
  };
} // namespace moho
