// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RPropBlueprintDefenseTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/blueprints/RPropBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RPropBlueprintDefenseTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRPropBlueprintDefenseTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

} // namespace

namespace moho
{
  RPropBlueprintDefenseTypeInfo::RPropBlueprintDefenseTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RPropBlueprintDefense), this);
  }

  RPropBlueprintDefenseTypeInfo::~RPropBlueprintDefenseTypeInfo() = default;

  const char* RPropBlueprintDefenseTypeInfo::GetName() const
  {
    return "RPropBlueprintDefense";
  }

  void RPropBlueprintDefenseTypeInfo::Init()
  {
    size_ = sizeof(RPropBlueprintDefense);
    scfa::RType::Init();
    AddField<float>("MaxHealth", offsetof(RPropBlueprintDefense, MaxHealth), 3, "Max health value for the prop");
    AddField<float>("Health", offsetof(RPropBlueprintDefense, Health), 3, "Starting health value for the prop");
    Finish();
  }

  void register_RPropBlueprintDefenseTypeInfo()
  {
    (void)AcquireRPropBlueprintDefenseTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RPropBlueprintDefenseTypeInfo_51d5f0,
  moho::register_RPropBlueprintDefenseTypeInfo
)
