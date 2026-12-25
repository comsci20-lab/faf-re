// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RUnitBlueprintDefenseShieldTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RUnitBlueprintDefenseShieldTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRUnitBlueprintDefenseShieldTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RUnitBlueprintDefenseShieldTypeInfoBootstrap
  {
    RUnitBlueprintDefenseShieldTypeInfoBootstrap()
    {
      moho::register_RUnitBlueprintDefenseShieldTypeInfo();
    }
  };

  RUnitBlueprintDefenseShieldTypeInfoBootstrap gRUnitBlueprintDefenseShieldTypeInfoBootstrap;
} // namespace

namespace moho
{
  RUnitBlueprintDefenseShieldTypeInfo::RUnitBlueprintDefenseShieldTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RUnitBlueprintDefenseShield), this);
  }

  RUnitBlueprintDefenseShieldTypeInfo::~RUnitBlueprintDefenseShieldTypeInfo() = default;

  const char* RUnitBlueprintDefenseShieldTypeInfo::GetName() const
  {
    return "RUnitBlueprintDefenseShield";
  }

  /**
   * Sets `RUnitBlueprintDefenseShield` size and publishes shield field
   * metadata.
   */
  void RUnitBlueprintDefenseShieldTypeInfo::Init()
  {
    size_ = sizeof(RUnitBlueprintDefenseShield);
    scfa::RType::Init();
    AddField<float>("ShieldSize", offsetof(RUnitBlueprintDefenseShield, ShieldSize), 3, "Shield diameter");
    AddField<float>(
      "RegenAssistMult", offsetof(RUnitBlueprintDefenseShield, RegenAssistMult), 3, "Regen assist multiplier"
    );
    Finish();
  }

  void register_RUnitBlueprintDefenseShieldTypeInfo()
  {
    (void)AcquireRUnitBlueprintDefenseShieldTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RUnitBlueprintDefenseShieldTypeInfo_bf2b10,
  moho::register_RUnitBlueprintDefenseShieldTypeInfo
)
