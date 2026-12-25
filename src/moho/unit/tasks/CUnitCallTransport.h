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

  class CUnitCallTransport : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitCallTransport
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;

    /**
     * Initializes detached transport-call task state with identity transforms
     * and cleared weak-pointer/flag lanes.
     */
    CUnitCallTransport();

    /**
     * Initializes one transport-call task bound to `parentTask`, stores the requested transport weak pointer, snapshots
     * source/destination transform lanes from transport position, and sets call-transport state flags.
     */
    CUnitCallTransport(CCommandTask* parentTask, Unit* transportUnit);

    /**
     * Tears down transport-call state, clears owner-unit transport flags,
     * finalizes dispatch result, and unlinks the target transport weak pointer.
     */
    ~CUnitCallTransport() override;

    /**
     * Loads base command-task state, transport weak pointer, beamup flags, and
     * two transform lanes for one `CUnitCallTransport` object.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Saves base command-task state, transport weak pointer, beamup flags, and
     * two transform lanes for one `CUnitCallTransport` object.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

    /**
     * Runs transport-call state transitions from pickup staging through beamup
     * interpolation and final transport attach handoff.
     */
    int Execute() override;

  public:
    WeakPtr<Unit> mTargetTransportUnit;
    bool mHasBeamupDestination;
    float mBeamupTime;
    VTransform mSourceTransform;
    VTransform mDestinationTransform;
    std::int32_t mArrivalTickOrSequence;
  };

  /**
   * Validates one candidate transport unit and allocates a `CUnitCallTransport` task for `parentTask`; emits a warning
   * when the candidate cannot serve as transport.
   */
  void NewCallTransportCommand(CCommandTask* parentTask, Unit* transportUnit);
} // namespace moho

namespace scfa
{
} // namespace scfa
