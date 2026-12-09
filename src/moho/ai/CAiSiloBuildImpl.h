// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include "moho/core/PartSlab.h"
#include <cstddef>
#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/ai/IAiSiloBuild.h"
#include "moho/misc/CEconomyEvent.h"

namespace gpg
{
  class RType;
  class ReadArchive;
  class WriteArchive;
  class SerConstructResult;
} // namespace gpg

namespace moho
{
  class Unit;
  class UnitWeapon;

  enum ESiloBuildStage : std::int32_t
  {
    SBS_Idle = 0,
    SBS_Prepare = 1,
    SBS_Active = 2,
    SBS_Finish = 3,
  };

  struct SSiloBuildInfo
  {
    static gpg::RType* sType;

    /**
     * Address: 0x005D04A0 (FUN_005D04A0, Moho::SSiloBuildInfo::MemberDeserialize)
     *
     * What it does:
     * Loads one silo slot payload from archive lanes.
     */
    void MemberDeserialize(gpg::ReadArchive* archive);

    /**
     * Address: 0x005D04F0 (FUN_005D04F0, Moho::SSiloBuildInfo::MemberSerialize)
     *
     * What it does:
     * Saves one silo slot payload into archive lanes.
     */
    void MemberSerialize(gpg::WriteArchive* archive) const;

    UnitWeapon* mWeapon;           // +0x00
    std::int32_t mAmmo;            // +0x04
    std::int32_t mMaxStorageCount; // +0x08
  };

  /**
   * The queued silo types. The 0x0C `{proxy, head, size}` head sits over a
   * 0x0C `{next, prev, ESiloType}` node, which is `fa::list`'s node for a
   * 4-byte element -- the same instantiation the reflection side
   * (`CAiSiloBuildImplTypeInfo.cpp`) already names.
   */
  using SSiloTypeList = fa::list<ESiloType>;

  /**
   * VFTABLE: 0x00E1DDD4
   * COL:  0x00E7498C
   */
  class CAiSiloBuildImpl : public IAiSiloBuild
  {
  public:
    // Engine addition (sim_UnitParts, 64-bit): one made for a unit while its part scope is open sits in the block
    // behind the unit (moho/core/PartSlab.h).
    SCFA_PART_SLAB_ALLOCATED
    /**
     * Address: 0x005CF5B0 (FUN_005CF5B0, ??0CAiSiloBuildImpl@Moho@@AAE@XZ)
     *
     * What it does:
     * Constructs an empty silo-build implementation for archive load paths.
     */
    CAiSiloBuildImpl();

    /**
     * Address: 0x005CED30 (FUN_005CED30, ??0CAiSiloBuildImpl@Moho@@QAE@PAVUnit@1@@Z)
     *
     * Moho::Unit *
     *
     * What it does:
     * Initializes silo slots/queue state and refreshes linked weapon info.
     */
    explicit CAiSiloBuildImpl(Unit* unit);

    /**
     * Address: 0x005CF640 (FUN_005CF640, scalar deleting thunk)
     * Address: 0x005CEDF0 (FUN_005CEDF0, core dtor)
     *
     * VFTable SLOT: 0
     */
    ~CAiSiloBuildImpl() override;

    /**
     * Address: 0x005CEE40 (FUN_005CEE40, ?SiloUpdateProjectileBlueprint@CAiSiloBuildImpl@Moho@@UAEXXZ)
     *
     * VFTable SLOT: 1
     */
    void SiloUpdateProjectileBlueprint() override;

    /**
     * Address: 0x005CEF00 (FUN_005CEF00, ?SiloIsBusy@CAiSiloBuildImpl@Moho@@UBE_NW4ESiloType@2@@Z)
     *
     * VFTable SLOT: 2
     */
    [[nodiscard]]
    bool SiloIsBusy(ESiloType type) const override;

    /**
     * Address: 0x005CEF20 (FUN_005CEF20, ?SiloIsFull@CAiSiloBuildImpl@Moho@@UBE_NW4ESiloType@2@@Z)
     *
     * VFTable SLOT: 3
     */
    [[nodiscard]]
    bool SiloIsFull(ESiloType type) const override;

    /**
     * Address: 0x005CEF50 (FUN_005CEF50, ?SiloGetBuildCount@CAiSiloBuildImpl@Moho@@UBEHW4ESiloType@2@@Z)
     *
     * VFTable SLOT: 4
     */
    [[nodiscard]]
    std::int32_t SiloGetBuildCount(ESiloType type) const override;

    /**
     * Address: 0x005CEF80 (FUN_005CEF80, ?SiloGetStorageCount@CAiSiloBuildImpl@Moho@@UBEHW4ESiloType@2@@Z)
     *
     * VFTable SLOT: 5
     */
    [[nodiscard]]
    std::int32_t SiloGetStorageCount(ESiloType type) const override;

    /**
     * Address: 0x005CEF90 (FUN_005CEF90, ?SiloGetMaxStorageCount@CAiSiloBuildImpl@Moho@@UBEHW4ESiloType@2@@Z)
     *
     * VFTable SLOT: 6
     */
    [[nodiscard]]
    std::int32_t SiloGetMaxStorageCount(ESiloType type) const override;

    /**
     * Address: 0x005CEFA0 (FUN_005CEFA0, ?SiloAdjustStorageCount@CAiSiloBuildImpl@Moho@@UAEXW4ESiloType@2@H@Z)
     *
     * VFTable SLOT: 7
     */
    void SiloAdjustStorageCount(ESiloType type, std::int32_t delta) override;

    /**
     * Address: 0x005CEFC0 (FUN_005CEFC0, ?SiloAddBuild@CAiSiloBuildImpl@Moho@@UAE_NW4ESiloType@2@@Z)
     *
     * VFTable SLOT: 8
     */
    [[nodiscard]]
    bool SiloAddBuild(ESiloType type) override;

    /**
     * Address: 0x005CF1E0 (FUN_005CF1E0, ?SiloTick@CAiSiloBuildImpl@Moho@@UAEXXZ)
     *
     * VFTable SLOT: 9
     */
    void SiloTick() override;

    /**
     * Address: 0x005CF030 (FUN_005CF030, ?SiloAssistWithResource@CAiSiloBuildImpl@Moho@@UAEXABUSEconValue@2@@Z)
     *
     * VFTable SLOT: 10
     */
    void SiloAssistWithResource(const SEconValue& value) override;

    /**
     * Address: 0x005CF130 (FUN_005CF130, ?SiloStopBuild@CAiSiloBuildImpl@Moho@@UAEXXZ)
     *
     * VFTable SLOT: 11
     */
    void SiloStopBuild() override;

    /**
     * Address: 0x005CF850 (FUN_005CF850, Moho::CAiSiloBuildImpl::MemberConstruct)
     *
     * What it does:
     * Allocates one silo-build implementation object for serializer construct
     * callbacks and publishes it to the construct result.
     */
    static void
    MemberConstruct(gpg::ReadArchive& archive, int version, const gpg::RRef& ownerRef, gpg::SerConstructResult& result);

    /**
     * Address: 0x005D1080 (FUN_005D1080, Moho::CAiSiloBuildImpl::MemberDeserialize)
     *
     * What it does:
     * Loads reflected silo-build implementation state from archive lanes.
     */
    void MemberDeserialize(gpg::ReadArchive* archive);

    /**
     * Address: 0x005D1230 (FUN_005D1230, Moho::CAiSiloBuildImpl::MemberSerialize)
     *
     * What it does:
     * Saves reflected silo-build implementation state into archive lanes.
     */
    void MemberSerialize(gpg::WriteArchive* archive) const;

  public:
    static gpg::RType* sType;

    Unit* mUnit;                 // +0x04
    SSiloBuildInfo mSiloInfo[2]; // +0x08
    SSiloTypeList mSiloTypes;    // +0x20
    CEconRequest* mRequest;      // +0x2C
    ESiloBuildStage mState;      // +0x30
    SEconValue mSegmentCost;     // +0x34
    SEconValue mSegmentSpent;    // +0x3C
    float mSegments;             // +0x44
    // +0x48: an int in the 2007 build (`cvtsi2ss [ecx+48h]`, `add [ecx+48h], 1`).
    // The FAF hot-patches that replace SiloAssistWithResource (0x01291617) and
    // SiloTick's SBS_Active arm (0x0129155F), plus GiveNukeSiloAmmo's segment
    // setter (0x0128E97B), all read and write it as a float of fractional
    // segments. The unpatched serializers still move it with ReadInt/WriteInt.
    float mCurSegments; // +0x48
  };

  SCFA_LAYOUT_ASSERT(sizeof(SSiloBuildInfo) == 0x0C, "SSiloBuildInfo size must be 0x0C");

  SCFA_LAYOUT_ASSERT(sizeof(SSiloTypeList) == 0x0C, "SSiloTypeList size must be 0x0C");
  SCFA_LAYOUT_ASSERT(offsetof(CAiSiloBuildImpl, mUnit) == 0x04, "CAiSiloBuildImpl::mUnit offset must be 0x04");
  SCFA_LAYOUT_ASSERT(offsetof(CAiSiloBuildImpl, mSiloInfo) == 0x08, "CAiSiloBuildImpl::mSiloInfo offset must be 0x08");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiSiloBuildImpl, mSiloTypes) == 0x20,
    "CAiSiloBuildImpl::mSiloTypes offset must be 0x20"
  );
  SCFA_LAYOUT_ASSERT(offsetof(CAiSiloBuildImpl, mRequest) == 0x2C, "CAiSiloBuildImpl::mRequest offset must be 0x2C");
  SCFA_LAYOUT_ASSERT(offsetof(CAiSiloBuildImpl, mState) == 0x30, "CAiSiloBuildImpl::mState offset must be 0x30");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiSiloBuildImpl, mSegmentCost) == 0x34,
    "CAiSiloBuildImpl::mSegmentCost offset must be 0x34"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiSiloBuildImpl, mSegmentSpent) == 0x3C,
    "CAiSiloBuildImpl::mSegmentSpent offset must be 0x3C"
  );
  SCFA_LAYOUT_ASSERT(offsetof(CAiSiloBuildImpl, mSegments) == 0x44, "CAiSiloBuildImpl::mSegments offset must be 0x44");
  SCFA_LAYOUT_ASSERT(
    offsetof(CAiSiloBuildImpl, mCurSegments) == 0x48,
    "CAiSiloBuildImpl::mCurSegments offset must be 0x48"
  );
  SCFA_LAYOUT_ASSERT(sizeof(CAiSiloBuildImpl) == 0x4C, "CAiSiloBuildImpl size must be 0x4C");
} // namespace moho
