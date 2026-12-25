// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>

#include "moho/task/CCommandTask.h"

namespace moho
{
  /**
   * Source hint: c:\work\rts\main\code\src\sim\AiUnitCommands.cpp
   *
   * Task representing a unit being built by a constructor.
   * Derives from CCommandTask; binary size is 0x30 (no extra fields).
   */
  class CUnitGetBuiltTask : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitGetBuiltTask
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    /**
     * Loads the `CCommandTask` base. Inlined into
     * `scfa::SerSaveLoadHelper<CUnitGetBuiltTask>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Saves the `CCommandTask` base. Inlined into
     * `scfa::SerSaveLoadHelper<CUnitGetBuiltTask>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Tracks build completion for the owner unit and completes when the unit is
     * mobile and attached to a parent transporter/entity.
     */
    int Execute() override;

    CUnitGetBuiltTask();

    /**
     * Allocates one child built-task lane bound to the parent dispatch task
     * context by forwarding into `CCommandTask(parent)`.
     */
    explicit CUnitGetBuiltTask(CCommandTask* parent);

    /**
     * Runs `CCommandTask` teardown for the built-task lane; no extra fields
     * are owned here.
     */
    ~CUnitGetBuiltTask() override;
  };
} // namespace moho
