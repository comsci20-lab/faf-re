// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RUnitBlueprintEnumTypeInfo.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{

  /**
   * Confirmed via raw
   *
   * Previously modeled via a hand-rolled generic
   * `EnumPrimitiveSerializer <TEnum>` template mimicking `SerHelperBase` with a
   * raw `{ mHelperNext, mHelperPrev, mDeserialize, mSerialize }` layout, backed
   * by a fabricated eager
   * `register_ERuleBPUnitMovementTypePrimitiveSerializer()` call invoked a
   * second time from this file's own `RUnitBlueprintEnumTypeInfoBootstrap`
   * constructor; removed.
   */
  scfa::PrimitiveSerHelper<moho::ERuleBPUnitMovementType, int> gERuleBPUnitMovementTypePrimitiveSerializer;

  scfa::PrimitiveSerHelper<moho::ERuleBPUnitCommandCaps, int> gERuleBPUnitCommandCapsPrimitiveSerializer;

  scfa::PrimitiveSerHelper<moho::ERuleBPUnitToggleCaps, int> gERuleBPUnitToggleCapsPrimitiveSerializer;

  void AddEnumEntry(
    scfa::REnumType* const typeInfo,
    const char* const token,
    const int value
  )
  {
    typeInfo->AddEnum(typeInfo->StripPrefix(token), value);
  }

  [[nodiscard]] moho::ERuleBPUnitBuildRestrictionTypeInfo& GetERuleBPUnitBuildRestrictionTypeInfo()
  {
    static moho::ERuleBPUnitBuildRestrictionTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::ERuleBPUnitWeaponBallisticArcTypeInfo& GetERuleBPUnitWeaponBallisticArcTypeInfo()
  {
    static moho::ERuleBPUnitWeaponBallisticArcTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::ERuleBPUnitWeaponTargetTypeTypeInfo& GetERuleBPUnitWeaponTargetTypeTypeInfo()
  {
    static moho::ERuleBPUnitWeaponTargetTypeTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::ERuleBPUnitMovementTypeTypeInfo& GetERuleBPUnitMovementTypeTypeInfo()
  {
    static moho::ERuleBPUnitMovementTypeTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::ERuleBPUnitCommandCapsTypeInfo& GetERuleBPUnitCommandCapsTypeInfo()
  {
    static moho::ERuleBPUnitCommandCapsTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::ERuleBPUnitToggleCapsTypeInfo& GetERuleBPUnitToggleCapsTypeInfo()
  {
    static moho::ERuleBPUnitToggleCapsTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::UnitWeaponRangeCategoryTypeInfo& GetUnitWeaponRangeCategoryTypeInfo()
  {
    static moho::UnitWeaponRangeCategoryTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  /**
   * Constructs the `ERuleBPUnitBuildRestriction` enum type descriptor and
   * preregisters RTTI.
   */
  ERuleBPUnitBuildRestrictionTypeInfo::ERuleBPUnitBuildRestrictionTypeInfo()
  {
    scfa::PreRegisterRType(typeid(ERuleBPUnitBuildRestriction), this);
  }

  ERuleBPUnitBuildRestrictionTypeInfo::~ERuleBPUnitBuildRestrictionTypeInfo() = default;

  const char* ERuleBPUnitBuildRestrictionTypeInfo::GetName() const
  {
    return "ERuleBPUnitBuildRestriction";
  }

  void ERuleBPUnitBuildRestrictionTypeInfo::Init()
  {
    size_ = sizeof(ERuleBPUnitBuildRestriction);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `ERuleBPUnitBuildRestriction` token/value table.
   */
  void ERuleBPUnitBuildRestrictionTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "RULEUBR_None", 0);
    AddEnumEntry(typeInfo, "RULEUBR_Bridge", 1);
    AddEnumEntry(typeInfo, "RULEUBR_OnMassDeposit", 2);
    AddEnumEntry(typeInfo, "RULEUBR_OnHydrocarbonDeposit", 3);
  }

  /**
   * Constructs the `ERuleBPUnitWeaponBallisticArc` enum type descriptor and
   * preregisters RTTI.
   */
  ERuleBPUnitWeaponBallisticArcTypeInfo::ERuleBPUnitWeaponBallisticArcTypeInfo()
  {
    scfa::PreRegisterRType(typeid(ERuleBPUnitWeaponBallisticArc), this);
  }

  ERuleBPUnitWeaponBallisticArcTypeInfo::~ERuleBPUnitWeaponBallisticArcTypeInfo() = default;

  const char* ERuleBPUnitWeaponBallisticArcTypeInfo::GetName() const
  {
    return "ERuleBPUnitWeaponBallisticArc";
  }

  void ERuleBPUnitWeaponBallisticArcTypeInfo::Init()
  {
    size_ = sizeof(ERuleBPUnitWeaponBallisticArc);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `ERuleBPUnitWeaponBallisticArc` token/value
   * table.
   */
  void ERuleBPUnitWeaponBallisticArcTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "RULEUBA_None", 0);
    AddEnumEntry(typeInfo, "RULEUBA_LowArc", 1);
    AddEnumEntry(typeInfo, "RULEUBA_HighArc", 2);
  }

  /**
   * Constructs the `ERuleBPUnitWeaponTargetType` enum type descriptor and
   * preregisters RTTI.
   */
  ERuleBPUnitWeaponTargetTypeTypeInfo::ERuleBPUnitWeaponTargetTypeTypeInfo()
  {
    scfa::PreRegisterRType(typeid(ERuleBPUnitWeaponTargetType), this);
  }

  ERuleBPUnitWeaponTargetTypeTypeInfo::~ERuleBPUnitWeaponTargetTypeTypeInfo() = default;

  const char* ERuleBPUnitWeaponTargetTypeTypeInfo::GetName() const
  {
    return "ERuleBPUnitWeaponTargetType";
  }

  void ERuleBPUnitWeaponTargetTypeTypeInfo::Init()
  {
    size_ = sizeof(ERuleBPUnitWeaponTargetType);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `ERuleBPUnitWeaponTargetType` token/value table.
   */
  void ERuleBPUnitWeaponTargetTypeTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "RULEWTT_Unit", 0);
    AddEnumEntry(typeInfo, "RULEWTT_Projectile", 1);
    AddEnumEntry(typeInfo, "RULEWTT_Prop", 2);
  }

  /**
   * Constructs the `ERuleBPUnitMovementType` enum type descriptor and
   * preregisters RTTI.
   */
  ERuleBPUnitMovementTypeTypeInfo::ERuleBPUnitMovementTypeTypeInfo()
  {
    scfa::PreRegisterRType(typeid(ERuleBPUnitMovementType), this);
  }

  ERuleBPUnitMovementTypeTypeInfo::~ERuleBPUnitMovementTypeTypeInfo() = default;

  const char* ERuleBPUnitMovementTypeTypeInfo::GetName() const
  {
    return "ERuleBPUnitMovementType";
  }

  void ERuleBPUnitMovementTypeTypeInfo::Init()
  {
    size_ = sizeof(ERuleBPUnitMovementType);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `ERuleBPUnitMovementType` token/value table.
   */
  void ERuleBPUnitMovementTypeTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "RULEUMT_None", 0);
    AddEnumEntry(typeInfo, "RULEUMT_Land", 1);
    AddEnumEntry(typeInfo, "RULEUMT_Air", 2);
    AddEnumEntry(typeInfo, "RULEUMT_Water", 3);
    AddEnumEntry(typeInfo, "RULEUMT_Biped", 4);
    AddEnumEntry(typeInfo, "RULEUMT_SurfacingSub", 5);
    AddEnumEntry(typeInfo, "RULEUMT_Amphibious", 6);
    AddEnumEntry(typeInfo, "RULEUMT_Hover", 7);
    AddEnumEntry(typeInfo, "RULEUMT_AmphibiousFloating", 8);
    AddEnumEntry(typeInfo, "RULEUMT_Special", 9);
  }

  /**
   * Constructs the `ERuleBPUnitCommandCaps` enum type descriptor and
   * preregisters RTTI.
   */
  ERuleBPUnitCommandCapsTypeInfo::ERuleBPUnitCommandCapsTypeInfo()
  {
    scfa::PreRegisterRType(typeid(ERuleBPUnitCommandCaps), this);
  }

  ERuleBPUnitCommandCapsTypeInfo::~ERuleBPUnitCommandCapsTypeInfo() = default;

  const char* ERuleBPUnitCommandCapsTypeInfo::GetName() const
  {
    return "ERuleBPUnitCommandCaps";
  }

  void ERuleBPUnitCommandCapsTypeInfo::Init()
  {
    size_ = sizeof(ERuleBPUnitCommandCaps);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `ERuleBPUnitCommandCaps` token/value table.
   */
  void ERuleBPUnitCommandCapsTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "RULEUCC_Move", 1);
    AddEnumEntry(typeInfo, "RULEUCC_Stop", 2);
    AddEnumEntry(typeInfo, "RULEUCC_Attack", 4);
    AddEnumEntry(typeInfo, "RULEUCC_Guard", 8);
    AddEnumEntry(typeInfo, "RULEUCC_Patrol", 16);
    AddEnumEntry(typeInfo, "RULEUCC_RetaliateToggle", 32);
    AddEnumEntry(typeInfo, "RULEUCC_Repair", 64);
    AddEnumEntry(typeInfo, "RULEUCC_Capture", 128);
    AddEnumEntry(typeInfo, "RULEUCC_Transport", 256);
    AddEnumEntry(typeInfo, "RULEUCC_CallTransport", 512);
    AddEnumEntry(typeInfo, "RULEUCC_Nuke", 1024);
    AddEnumEntry(typeInfo, "RULEUCC_Tactical", 2048);
    AddEnumEntry(typeInfo, "RULEUCC_Teleport", 4096);
    AddEnumEntry(typeInfo, "RULEUCC_Ferry", 0x2000);
    AddEnumEntry(typeInfo, "RULEUCC_SiloBuildTactical", 0x4000);
    AddEnumEntry(typeInfo, "RULEUCC_SiloBuildNuke", 0x8000);
    AddEnumEntry(typeInfo, "RULEUCC_Sacrifice", 0x10000);
    AddEnumEntry(typeInfo, "RULEUCC_Pause", 0x20000);
    AddEnumEntry(typeInfo, "RULEUCC_Overcharge", 0x40000);
    AddEnumEntry(typeInfo, "RULEUCC_Dive", 0x80000);
    AddEnumEntry(typeInfo, "RULEUCC_Reclaim", 0x100000);
    AddEnumEntry(typeInfo, "RULEUCC_SpecialAction", 0x200000);
    AddEnumEntry(typeInfo, "RULEUCC_Dock", 0x400000);
    AddEnumEntry(typeInfo, "RULEUCC_Script", 0x800000);
    AddEnumEntry(typeInfo, "RULEUCC_Invalid", 0x1000000);
  }

  /**
   * Constructs the `ERuleBPUnitToggleCaps` enum type descriptor and
   * preregisters RTTI.
   */
  ERuleBPUnitToggleCapsTypeInfo::ERuleBPUnitToggleCapsTypeInfo()
  {
    scfa::PreRegisterRType(typeid(ERuleBPUnitToggleCaps), this);
  }

  ERuleBPUnitToggleCapsTypeInfo::~ERuleBPUnitToggleCapsTypeInfo() = default;

  const char* ERuleBPUnitToggleCapsTypeInfo::GetName() const
  {
    return "ERuleBPUnitToggleCaps";
  }

  void ERuleBPUnitToggleCapsTypeInfo::Init()
  {
    size_ = sizeof(ERuleBPUnitToggleCaps);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `ERuleBPUnitToggleCaps` token/value table.
   */
  void ERuleBPUnitToggleCapsTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "RULEUTC_ShieldToggle", 1);
    AddEnumEntry(typeInfo, "RULEUTC_WeaponToggle", 2);
    AddEnumEntry(typeInfo, "RULEUTC_JammingToggle", 4);
    AddEnumEntry(typeInfo, "RULEUTC_IntelToggle", 8);
    AddEnumEntry(typeInfo, "RULEUTC_ProductionToggle", 16);
    AddEnumEntry(typeInfo, "RULEUTC_StealthToggle", 32);
    AddEnumEntry(typeInfo, "RULEUTC_GenericToggle", 64);
    AddEnumEntry(typeInfo, "RULEUTC_SpecialToggle", 128);
    AddEnumEntry(typeInfo, "RULEUTC_CloakToggle", 256);
  }

  /**
   * Constructs the `UnitWeaponRangeCategory` enum type descriptor and
   * preregisters RTTI.
   */
  UnitWeaponRangeCategoryTypeInfo::UnitWeaponRangeCategoryTypeInfo()
  {
    scfa::PreRegisterRType(typeid(UnitWeaponRangeCategory), this);
  }

  UnitWeaponRangeCategoryTypeInfo::~UnitWeaponRangeCategoryTypeInfo() = default;

  const char* UnitWeaponRangeCategoryTypeInfo::GetName() const
  {
    return "UnitWeaponRangeCategory";
  }

  void UnitWeaponRangeCategoryTypeInfo::Init()
  {
    size_ = sizeof(UnitWeaponRangeCategory);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  /**
   * Registers the reflected `UnitWeaponRangeCategory` token/value table.
   */
  void UnitWeaponRangeCategoryTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    AddEnumEntry(typeInfo, "UWRC_Undefined", 0);
    AddEnumEntry(typeInfo, "UWRC_DirectFire", 1);
    AddEnumEntry(typeInfo, "UWRC_IndirectFire", 2);
    AddEnumEntry(typeInfo, "UWRC_AntiAir", 3);
    AddEnumEntry(typeInfo, "UWRC_AntiNavy", 4);
    AddEnumEntry(typeInfo, "UWRC_Countermeasure", 5);
  }

  void register_ERuleBPUnitBuildRestrictionTypeInfo()
  {
    (void)GetERuleBPUnitBuildRestrictionTypeInfo();
  }

  void register_ERuleBPUnitWeaponBallisticArcTypeInfo()
  {
    (void)GetERuleBPUnitWeaponBallisticArcTypeInfo();
  }

  void register_ERuleBPUnitWeaponTargetTypeTypeInfo()
  {
    (void)GetERuleBPUnitWeaponTargetTypeTypeInfo();
  }

  void register_ERuleBPUnitMovementTypeTypeInfo()
  {
    (void)GetERuleBPUnitMovementTypeTypeInfo();
  }

  void register_ERuleBPUnitCommandCapsTypeInfo()
  {
    (void)GetERuleBPUnitCommandCapsTypeInfo();
  }

  void register_ERuleBPUnitToggleCapsTypeInfo()
  {
    (void)GetERuleBPUnitToggleCapsTypeInfo();
  }

  void register_UnitWeaponRangeCategoryTypeInfo()
  {
    (void)GetUnitWeaponRangeCategoryTypeInfo();
  }
} // namespace moho

namespace
{
  struct RUnitBlueprintEnumTypeInfoBootstrap
  {
    RUnitBlueprintEnumTypeInfoBootstrap()
    {
      moho::register_ERuleBPUnitBuildRestrictionTypeInfo();
      moho::register_ERuleBPUnitWeaponBallisticArcTypeInfo();
      moho::register_ERuleBPUnitWeaponTargetTypeTypeInfo();
      moho::register_ERuleBPUnitMovementTypeTypeInfo();
      moho::register_ERuleBPUnitCommandCapsTypeInfo();
      moho::register_ERuleBPUnitToggleCapsTypeInfo();
      moho::register_UnitWeaponRangeCategoryTypeInfo();
    }
  };

  RUnitBlueprintEnumTypeInfoBootstrap gRUnitBlueprintEnumTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ERuleBPUnitBuildRestrictionTypeInfo_8d2279,
  moho::register_ERuleBPUnitBuildRestrictionTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ERuleBPUnitWeaponBallisticArcTypeInfo_8d2279,
  moho::register_ERuleBPUnitWeaponBallisticArcTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ERuleBPUnitWeaponTargetTypeTypeInfo_8d2279,
  moho::register_ERuleBPUnitWeaponTargetTypeTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ERuleBPUnitMovementTypeTypeInfo_8d2279,
  moho::register_ERuleBPUnitMovementTypeTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ERuleBPUnitCommandCapsTypeInfo_8d2279,
  moho::register_ERuleBPUnitCommandCapsTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ERuleBPUnitToggleCapsTypeInfo_8d2279,
  moho::register_ERuleBPUnitToggleCapsTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_UnitWeaponRangeCategoryTypeInfo_8d2279,
  moho::register_UnitWeaponRangeCategoryTypeInfo
)
