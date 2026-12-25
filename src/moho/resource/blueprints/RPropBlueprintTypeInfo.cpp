// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RPropBlueprintTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/entity/REntityBlueprint.h"
#include "moho/resource/blueprints/RPropBlueprint.h"
#include "moho/resource/blueprints/RPropBlueprintDefenseTypeInfo.h"
#include "moho/resource/blueprints/RPropBlueprintEconomyTypeInfo.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RPropBlueprintTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRPropBlueprintTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RPropBlueprintTypeInfoBootstrap
  {
    RPropBlueprintTypeInfoBootstrap()
    {
      moho::register_RPropBlueprintTypeInfo();
    }
  };

  [[maybe_unused]] RPropBlueprintTypeInfoBootstrap gRPropBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  RPropBlueprintTypeInfo::RPropBlueprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RPropBlueprint), this);
  }

  RPropBlueprintTypeInfo::~RPropBlueprintTypeInfo() = default;

  const char* RPropBlueprintTypeInfo::GetName() const
  {
    return "RPropBlueprint";
  }

  void RPropBlueprintTypeInfo::AddBaseREntityBlueprint(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<moho::REntityBlueprint>(typeInfo);
  }

  void RPropBlueprintTypeInfo::Init()
  {
    size_ = sizeof(RPropBlueprint);
    AddBaseREntityBlueprint(this);
    scfa::RType::Init();

    scfa::RField* const displayField =
      AddField<moho::RPropBlueprintDisplay>("Display", offsetof(RPropBlueprint, Display));
    displayField->mFlags = 3;
    displayField->mDesc = "Display information for the unit";

    scfa::RField* const defenseField =
      AddField<moho::RPropBlueprintDefense>("Defense", offsetof(RPropBlueprint, Defense));
    defenseField->mFlags = 3;
    defenseField->mDesc = "Defense information for the unit";

    scfa::RField* const economyField =
      AddField<moho::RPropBlueprintEconomy>("Economy", offsetof(RPropBlueprint, Economy));
    economyField->mFlags = 3;
    economyField->mDesc = "Economy information for the unit";

    Finish();
  }

  void register_RPropBlueprintTypeInfo()
  {
    register_RPropBlueprintDefenseTypeInfo();
    register_RPropBlueprintEconomyTypeInfo();
    (void)AcquireRPropBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RPropBlueprintTypeInfo_460a53,
  moho::register_RPropBlueprintTypeInfo
)
