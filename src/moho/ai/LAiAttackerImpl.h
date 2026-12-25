// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "moho/task/CTask.h"

namespace moho
{
  class CAiAttackerImpl;

  /**
   * A `CTask` that holds its `CAiAttackerImpl*`.
   */
  class LAiAttackerImpl : public CTask, public InstanceCounter<LAiAttackerImpl>
  {
  public:
    SCFA_TYPE_POOLED(
      LAiAttackerImpl
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<LAiAttackerImpl>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<LAiAttackerImpl>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Initializes one detached AI attacker task shell and binds the owning
     * `CAiAttackerImpl` lane.
     */
    explicit LAiAttackerImpl(CAiAttackerImpl* owner);

    /**
     * Base teardown only: `InstanceCounter<LAiAttackerImpl>`'s -1, then the
     * base `CTask`.
     */
    ~LAiAttackerImpl() override;

    /**
     * Advances one frame on the owning attacker task-stage and returns
     * completion code `1`.
     */
    int Execute() override;

  public:
    CAiAttackerImpl* cImpl;
  };
} // namespace moho
