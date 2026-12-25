// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"
#include "moho/render/camera/VTransform.h"
#include "moho/task/CCommandTask.h"

namespace moho
{
  class Unit;

  class CUnitCallLandTransport : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitCallLandTransport
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;

    /**
     * Tears down transport-call state, clears owner-unit transport flags,
     * finalizes dispatch result, and unlinks the target transport weak pointer.
     */
    ~CUnitCallLandTransport() override;

    /**
     * Initializes detached land-transport-call task state with identity
     * transforms and cleared weak-pointer/flag lanes.
     */
    CUnitCallLandTransport();

    /**
     * Initializes one parent-linked land-transport task, binds target transport weak pointer, snapshots
     * source/destination transforms, and sets owner-unit transport-pending state.
     */
    CUnitCallLandTransport(CCommandTask* parentTask, Unit* transportUnit);

    /**
     * Loads base command-task state plus land-transport serialization fields.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Saves base command-task state plus land-transport serialization fields.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Runs land-transport call task state transitions from pickup assignment,
     * through beam-up alignment, to final transport attach completion.
     */
    int Execute() override;

  public:
    WeakPtr<Unit> mTargetTransportUnit;
    float mBeamupTime;
    VTransform mSourceTransform;
    VTransform mDestinationTransform;
    bool mHasBeamupDestination;
    bool mIsOccupying;
  };
} // namespace moho

namespace scfa
{
} // namespace scfa
