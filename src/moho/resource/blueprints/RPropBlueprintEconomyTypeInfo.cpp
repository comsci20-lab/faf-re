// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RPropBlueprintEconomyTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/blueprints/RPropBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RPropBlueprintEconomyTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRPropBlueprintEconomyTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

} // namespace

namespace moho
{
  RPropBlueprintEconomyTypeInfo::RPropBlueprintEconomyTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RPropBlueprintEconomy), this);
  }

  RPropBlueprintEconomyTypeInfo::~RPropBlueprintEconomyTypeInfo() = default;

  const char* RPropBlueprintEconomyTypeInfo::GetName() const
  {
    return "RPropBlueprintEconomy";
  }

  void RPropBlueprintEconomyTypeInfo::Init()
  {
    size_ = sizeof(RPropBlueprintEconomy);
    scfa::RType::Init();
    AddField<float>(
      "ReclaimMassMax", offsetof(RPropBlueprintEconomy, ReclaimMassMax), 3, "Max Reclaimable mass resource."
    );
    AddField<float>(
      "ReclaimEnergyMax", offsetof(RPropBlueprintEconomy, ReclaimEnergyMax), 3, "Max Reclaimable Energy resource."
    );
    Finish();
  }

  void register_RPropBlueprintEconomyTypeInfo()
  {
    (void)AcquireRPropBlueprintEconomyTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RPropBlueprintEconomyTypeInfo_51d7a0,
  moho::register_RPropBlueprintEconomyTypeInfo
)
