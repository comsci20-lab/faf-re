// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Unit;

  /**
   * Carrier-landing task lane used by transport pickup/load flow.
   */
  class CUnitCarrierLand : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitCarrierLand
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    /**
     * Default-constructs an unbound carrier-land task for the reflection /
     * deserialization path.
     */
    CUnitCarrierLand();

    /**
     * Starts a carrier landing for `parentTask`'s unit: links the target carrier weak pointer, zeroes the reservation
     * payload, raises `UNITSTATE_TransportLoading` on the unit.
     */
    CUnitCarrierLand(CCommandTask* parentTask, Unit* carrier);

    /**
     * Runs the carrier-landing state machine: reserve a bay, fly to the standoff point the reservation names, wait out
     * the carrier's surfacing, descend onto the attach point, and hand the unit to the carrier's storage.
     */
    int Execute() override;

    /**
     * Aborts an in-progress carrier landing (clears carrier motion/state, releases the focus-entity link, resets the
     * flyer to climb, clears the target carrier's transport reservation) before base teardown.
     */
    ~CUnitCarrierLand() override;

    /**
     * Deserializes base command-task state, target transport weak pointer, and
     * carrier-landing reservation payload lanes.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes base command-task state, target transport weak pointer, and
     * carrier-landing reservation payload lanes.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    WeakPtr<Unit> mTargetCarrier;
    bool mHasLoadedIntoCarrier;
    std::int32_t mReservationResult;
    float mCarrierHeight;
    moho::math::Vector3f mCarrierAttachPos;
    moho::math::Vector3f mCarrierAttachDir;
    moho::math::Vector3f mCarrierApproachPos;
  };
} // namespace moho
