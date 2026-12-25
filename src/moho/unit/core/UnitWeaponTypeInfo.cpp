// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitWeaponTypeInfo.h"

#include <typeinfo>

#include "moho/unit/core/UnitWeapon.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::UnitWeaponTypeInfo;

  [[nodiscard]] TypeInfo& AcquireUnitWeaponTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  /**
   * Provider entry point for the phase-1 initializer walk: builds the
   * `UnitWeapon` descriptor.
   */
  scfa::RType* preregister_UnitWeaponTypeInfo()
  {
    return &AcquireUnitWeaponTypeInfo();
  }
} // namespace moho

namespace moho
{
  UnitWeaponTypeInfo::UnitWeaponTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(UnitWeapon), this);
  }

  UnitWeaponTypeInfo::~UnitWeaponTypeInfo() = default;

  const char* UnitWeaponTypeInfo::GetName() const
  {
    return "UnitWeapon";
  }

  void UnitWeaponTypeInfo::Init()
  {
    size_ = sizeof(UnitWeapon);
    AddBase_CScriptEvent(this);
    scfa::RType::Init();
    Finish();
  }

  void UnitWeaponTypeInfo::AddBase_CScriptEvent(
    scfa::RType* const typeInfo
  )
  {
    if (!typeInfo) {
      return;
    }

    scfa::RType* baseType = CScriptEvent::sType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(CScriptEvent));
      CScriptEvent::sType = baseType;
    }

    scfa::RField baseField{};
    baseField.mName = baseType ? baseType->GetName() : "CScriptEvent";
    baseField.mType = baseType;
    baseField.mOffset = 0;
    baseField.mFlags = 0;
    baseField.mDesc = nullptr;
    typeInfo->AddBase(baseField);
  }

} // namespace moho

// Phase-1 pre-registration: this descriptor was previously built by an
// ordinary namespace-scope bootstrap object, which the CRT runs in .CRT$XCU
// alongside the consumers that look it up. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_UnitWeaponTypeInfo_bd88d0,
  moho::preregister_UnitWeaponTypeInfo
)
