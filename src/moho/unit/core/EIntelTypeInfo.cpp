// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/EIntelTypeInfo.h"

#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::EIntelTypeInfo& AcquireEIntelTypeInfo()
  {
    static moho::EIntelTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the load/save
   * callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). This is an independent `__xc_a`
   * static initializer, separate from `EIntelTypeInfo`'s own initializer below.
   */
  scfa::PrimitiveSerHelper<moho::EIntel, int> gEIntelPrimitiveSerializer;
} // namespace

namespace moho
{
  /**
   * Preregisters the enum type descriptor for `EIntel` with the reflection registry.
   */
  EIntelTypeInfo::EIntelTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EIntel), this);
  }

  EIntelTypeInfo::~EIntelTypeInfo() = default;

  const char* EIntelTypeInfo::GetName() const
  {
    return "EIntel";
  }

  void EIntelTypeInfo::Init()
  {
    size_ = sizeof(EIntel);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EIntelTypeInfo::AddEnums()
  {
    mPrefix = "INTEL_";
    AddEnum(StripPrefix("INTEL_None"), INTEL_None);
    AddEnum(StripPrefix("INTEL_Vision"), INTEL_Vision);
    AddEnum(StripPrefix("INTEL_WaterVision"), INTEL_WaterVision);
    AddEnum(StripPrefix("INTEL_Radar"), INTEL_Radar);
    AddEnum(StripPrefix("INTEL_Sonar"), INTEL_Sonar);
    AddEnum(StripPrefix("INTEL_Omni"), INTEL_Omni);
    AddEnum(StripPrefix("INTEL_RadarStealthField"), INTEL_RadarStealthField);
    AddEnum(StripPrefix("INTEL_SonarStealthField"), INTEL_SonarStealthField);
    AddEnum(StripPrefix("INTEL_CloakField"), INTEL_CloakField);
    AddEnum(StripPrefix("INTEL_Jammer"), INTEL_Jammer);
    AddEnum(StripPrefix("INTEL_Spoof"), INTEL_Spoof);
    AddEnum(StripPrefix("INTEL_Cloak"), INTEL_Cloak);
    AddEnum(StripPrefix("INTEL_RadarStealth"), INTEL_RadarStealth);
    AddEnum(StripPrefix("INTEL_SonarStealth"), INTEL_SonarStealth);
  }

  /**
   * Constructs the static `EIntelTypeInfo` descriptor.
   */
  void register_EIntelTypeInfo()
  {
    (void)AcquireEIntelTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run this descriptor registration ahead of every
// consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EIntelTypeInfo_4aa76a,
  moho::register_EIntelTypeInfo
)
