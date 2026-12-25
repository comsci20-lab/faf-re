// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "moho/misc/WeakPtr.h"
#include "moho/task/CCommandTask.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class IAiCommandDispatchImpl;
  class Unit;

  /**
   * Command task lane used to drive unit refuel behavior.
   */
  class CUnitRefuel : public CCommandTask
  {
  public:
    SCFA_TYPE_POOLED(
      CUnitRefuel
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;

    /**
     * Builds one default refuel-task lane with null target and cleared
     * reservation/carrier flags.
     */
    CUnitRefuel();

    /**
     * Initializes refuel task target weak-link lane, marks owner unit with `UNITSTATE_Refueling`, recomputes movement
     * speed-through state, and caches whether the target is a `CARRIER` category unit.
     */
    CUnitRefuel(Unit* targetUnit, IAiCommandDispatchImpl* dispatchTask);

    /**
     * The second address is the deleting-destructor thunk MSVC emits for the vtable slot of any class with a virtual
     * destructor: it runs the body above, then calls operator delete when bit 0 of its flag argument is set.
     */
    ~CUnitRefuel() override;

    /**
     * Loads `CCommandTask` base state, then deserializes target-unit weak link
     * and both refuel task runtime flags from the archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves `CCommandTask` base state, then serializes target-unit weak link
     * and both refuel task runtime flags into the archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Runs the refuel/rearm state machine that flies the owning unit onto an air staging platform (or into a carrier's
     * storage bay), holds it there while fuel and health refill, and releases it again.
     */
    int Execute() override;

  public:
    WeakPtr<Unit> mTargetUnit;
    bool mHasTransportReservation;
    bool mIsCarrier;
  };
} // namespace moho

namespace scfa
{
} // namespace scfa
