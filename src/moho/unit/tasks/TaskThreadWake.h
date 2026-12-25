// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Wakes a command task's thread so it runs on the next tick, for the attack tasks.

#include "moho/task/CTaskThread.h"
#include "moho/unit/tasks/CUnitAttackTargetTask.h"

namespace moho
{
  inline void WakeOwnerThreadForImmediateTick(
    moho::CCommandTask* const commandTask
  )
  {
    if (commandTask == nullptr || commandTask->mOwnerThread == nullptr) {
      return;
    }

    moho::CTaskThread* const ownerThread = commandTask->mOwnerThread;
    ownerThread->SetPendingFrames(0);
    if (ownerThread->mStaged) {
      ownerThread->Unstage();
    }
  }
} // namespace moho
