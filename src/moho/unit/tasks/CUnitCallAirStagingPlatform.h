// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"

namespace moho
{
  class Unit;

  class CUnitCallAirStagingPlatform : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitCallAirStagingPlatform
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;

    CUnitCallAirStagingPlatform() = default;

    /**
     * Initializes an air-staging-call task using parent dispatch context, binds the platform weak-pointer lane, clears
     * completion state, and sets unit-state bits required by the call-lane.
     */
    CUnitCallAirStagingPlatform(CCommandTask* parentTask, Unit* platformUnit);

    /**
     * Tears down one air-staging call task. Clears the four owner-unit state lanes the task owns (ForceSpeedThrough,
     * LandingOnPlatform, TransportLoading, WaitingForTransport); if the attach handshake did not complete (`!mDone`).
     */
    ~CUnitCallAirStagingPlatform() override;

    /**
     * Loads base command-task state plus air-staging platform weak pointer and
     * completion flag from archive data.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Saves base command-task state plus air-staging platform weak pointer and
     * completion flag into archive data.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Runs the air-staging call state machine: validates unit/platform state,
     * steers to pickup/attach goals, and finalizes attach completion flags.
     */
    int Execute() override;

  public:
    WeakPtr<Unit> mPlatform;
    bool mDone;
  };
} // namespace moho

namespace scfa
{
} // namespace scfa
