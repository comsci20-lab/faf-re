// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/CDamageEMethodTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gCDamageEMethodTypeInfoPreregistered = false;

  [[nodiscard]] moho::CDamageEMethodTypeInfo* AcquireCDamageEMethodTypeInfo()
  {
    static moho::CDamageEMethodTypeInfo sInstance;
    return &sInstance;
  }
} // namespace

namespace moho
{
  CDamageEMethodTypeInfo::~CDamageEMethodTypeInfo() = default;

  const char* CDamageEMethodTypeInfo::GetName() const
  {
    return "CDamage::EMethod";
  }

  void CDamageEMethodTypeInfo::Init()
  {
    size_ = sizeof(CDamageMethod);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  void CDamageEMethodTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    typeInfo->mPrefix = "CDamage::";
    typeInfo->AddEnum(typeInfo->StripPrefix("CDamage::SINGLE_TARGET"), std::to_underlying(CDamage_SINGLE_TARGET));
    typeInfo->AddEnum(typeInfo->StripPrefix("CDamage::AREA_EFFECT"), std::to_underlying(CDamage_AREA_EFFECT));
    typeInfo->AddEnum(typeInfo->StripPrefix("CDamage::RING_EFFECT"), std::to_underlying(CDamage_RING_EFFECT));
  }

  scfa::REnumType* preregister_CDamageEMethodTypeInfo()
  {
    auto* const typeInfo = AcquireCDamageEMethodTypeInfo();
    if (!gCDamageEMethodTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(CDamageMethod), typeInfo);
      gCDamageEMethodTypeInfoPreregistered = true;
    }
    return typeInfo;
  }

  void register_CDamageEMethodTypeInfo()
  {
    (void)preregister_CDamageEMethodTypeInfo();
  }
} // namespace moho

namespace
{
  struct CDamageEMethodTypeInfoBootstrap
  {
    CDamageEMethodTypeInfoBootstrap()
    {
      (void)moho::register_CDamageEMethodTypeInfo();
    }
  };

  [[maybe_unused]] CDamageEMethodTypeInfoBootstrap gCDamageEMethodTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CDamageEMethodTypeInfo_ca3e35,
  moho::register_CDamageEMethodTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_CDamageEMethodTypeInfo_ca3e35,
  moho::preregister_CDamageEMethodTypeInfo
)
