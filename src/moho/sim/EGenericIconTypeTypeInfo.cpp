// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/EGenericIconTypeTypeInfo.h"

#include <utility>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
} // namespace

namespace moho
{
  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  scfa::REnumType* preregister_EGenericIconTypeTypeInfo()
  {
    static moho::EGenericIconTypeTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters the enum type descriptor for `EGenericIconType` with the reflection registry.
   */
  EGenericIconTypeTypeInfo::EGenericIconTypeTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EGenericIconType), this);
  }

  EGenericIconTypeTypeInfo::~EGenericIconTypeTypeInfo() = default;

  const char* EGenericIconTypeTypeInfo::GetName() const
  {
    return "EGenericIconType";
  }

  void EGenericIconTypeTypeInfo::Init()
  {
    size_ = sizeof(EGenericIconType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EGenericIconTypeTypeInfo::AddEnums()
  {
    mPrefix = "GIT_";
    AddEnum(StripPrefix("GIT_Land"), std::to_underlying(GIT_Land));
    AddEnum(StripPrefix("GIT_LandHL"), std::to_underlying(GIT_LandHL));
    AddEnum(StripPrefix("GIT_Naval"), std::to_underlying(GIT_Naval));
    AddEnum(StripPrefix("GIT_NavalHL"), std::to_underlying(GIT_NavalHL));
    AddEnum(StripPrefix("GIT_Air"), std::to_underlying(GIT_Air));
    AddEnum(StripPrefix("GIT_AirHL"), std::to_underlying(GIT_AirHL));
    AddEnum(StripPrefix("GIT_Structure"), std::to_underlying(GIT_Structure));
    AddEnum(StripPrefix("GIT_StructureHL"), std::to_underlying(GIT_StructureHL));
  }
} // namespace moho

// Phase-1 pre-registration: scfa::RRef_EGenericIconType resolves the enum
// through scfa::LookupRType when it builds a reflected reference, so the
// descriptor must exist before that consumer runs. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_EGenericIconTypeTypeInfo_85b120,
  moho::preregister_EGenericIconTypeTypeInfo
)
