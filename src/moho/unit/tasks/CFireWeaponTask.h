// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/PartSlab.h"
#include <cstddef>
#include <cstdint>

#include "moho/ai/CAiTarget.h"
#include "moho/task/CTask.h"

namespace moho
{
  class Unit;
  class UnitWeapon;

  class CFireWeaponTask : public CTask, public InstanceCounter<CFireWeaponTask>
  {
  public:
    // Added in our engine implementation (sim_UnitParts, 64-bit): one made for a unit while its part scope is
    // open sits in the block behind the unit (moho/core/PartSlab.h).
    SCFA_PART_SLAB_ALLOCATED
    /**
     * Initializes a reflected fire-task object with null unit/weapon lanes.
     */
    CFireWeaponTask();

    /**
     * Binds this task to a unit weapon, captures its owning unit, and resets
     * the fire clock.
     */
    explicit CFireWeaponTask(UnitWeapon* weapon);

    /**
     * Base teardown only: `InstanceCounter<CFireWeaponTask>`'s -1, then `CTask`.
     */
    ~CFireWeaponTask() override;

    /**
     * Services weapon-fire cooldown, checks target/weapon gates, and triggers
     * a weapon fire when the task is ready.
     */
    int Execute() override;

    /**
     * Loads the reflected base task, weapon pointer, unit pointer, and fire
     * clock from archive storage.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Saves the reflected base task, weapon pointer, unit pointer, and fire
     * clock into archive storage.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef) const;

  public:
    Unit* mUnit;
    UnitWeapon* mWeapon;
    std::int32_t mFireClock;
  };
} // namespace moho
