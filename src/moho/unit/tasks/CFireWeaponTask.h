// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "moho/core/PartSlab.h"
#include "platform/FieldOrder.h"
#include <cstddef>
#include <cstdint>

#include "moho/ai/CAiTarget.h"
#include "moho/task/CTask.h"

namespace moho
{
  class Unit;
  class UnitWeapon;

  class MOHO_CLANG_EMPTY_BASE_LAYOUT CFireWeaponTask : public CTask, public InstanceCounter<CFireWeaponTask>
  {
  public:
    // Engine addition (sim_UnitParts, 64-bit): one made for a unit while its part scope is open sits in the block
    // behind the unit (moho/core/PartSlab.h).
    SCFA_PART_SLAB_ALLOCATED
    /**
     * Address: 0x006D3C50 (FUN_006D3C50, default construction body)
     *
     * What it does:
     * Initializes a reflected fire-task object with null unit/weapon lanes.
     */
    CFireWeaponTask();

    /**
     * Address: 0x006D3D40 (FUN_006D3D40, unit-weapon construction body)
     *
     * What it does:
     * Binds this task to a unit weapon, captures its owning unit, and resets
     * the fire clock.
     */
    explicit CFireWeaponTask(UnitWeapon* weapon);

    /**
     * Address: 0x006D3CF0 (FUN_006D3CF0, non-deleting body)
     *
     * What it does:
     * Base teardown only: `InstanceCounter<CFireWeaponTask>`'s -1, then `CTask`.
     */
    ~CFireWeaponTask() override;

    /**
     * Address: 0x006D3DC0 (FUN_006D3DC0, ?Execute@CFireWeaponTask@Moho@@UAEHXZ)
     *
     * What it does:
     * Services weapon-fire cooldown, checks target/weapon gates, and triggers
     * a weapon fire when the task is ready.
     */
    int Execute() override;

    /**
     * Address: 0x006DF270 (FUN_006DF270, MemberDeserialize)
     *
     * What it does:
     * Loads the reflected base task, weapon pointer, unit pointer, and fire
     * clock from archive storage.
     */
    void MemberDeserialize(gpg::ReadArchive* archive, int version, const gpg::RRef& ownerRef);

    /**
     * Address: 0x006DF300 (FUN_006DF300, MemberSerialize)
     *
     * What it does:
     * Saves the reflected base task, weapon pointer, unit pointer, and fire
     * clock into archive storage.
     */
    void MemberSerialize(gpg::WriteArchive* archive, int version, const gpg::RRef& ownerRef) const;

  public:
    SCFA_PACKED_PLACE(Unit* mUnit);             // 0x1C
    SCFA_PACKED_PLACE(UnitWeapon* mWeapon);     // 0x20
    SCFA_PACKED_PLACE(std::int32_t mFireClock); // 0x24
    std::uint32_t mReserved18;
    SCFA_RETAIL_PLACE(Unit* mUnit);             // 0x1C
    SCFA_RETAIL_PLACE(UnitWeapon* mWeapon);     // 0x20
    SCFA_RETAIL_PLACE(std::int32_t mFireClock); // 0x24
  };

  SCFA_LAYOUT_ASSERT(sizeof(CFireWeaponTask) == 0x28, "CFireWeaponTask size must be 0x28");
  SCFA_LAYOUT_ASSERT(
    offsetof(CFireWeaponTask, mReserved18) == 0x18,
    "CFireWeaponTask::mReserved18 offset must be 0x18"
  );
  SCFA_LAYOUT_ASSERT(offsetof(CFireWeaponTask, mUnit) == 0x1C, "CFireWeaponTask::mUnit offset must be 0x1C");
  SCFA_LAYOUT_ASSERT(offsetof(CFireWeaponTask, mWeapon) == 0x20, "CFireWeaponTask::mWeapon offset must be 0x20");
  SCFA_LAYOUT_ASSERT(offsetof(CFireWeaponTask, mFireClock) == 0x24, "CFireWeaponTask::mFireClock offset must be 0x24");
} // namespace moho
