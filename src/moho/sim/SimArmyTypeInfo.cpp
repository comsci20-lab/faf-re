// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SimArmyTypeInfo.h"

#include <typeinfo>

#include "moho/sim/SimArmy.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  moho::SimArmyTypeInfo gSimArmyTypeInfo;
}

namespace moho
{
  SimArmyTypeInfo::SimArmyTypeInfo()
  {
    scfa::PreRegisterRType(typeid(SimArmy), this);
  }

  SimArmyTypeInfo::~SimArmyTypeInfo() = default;

  const char* SimArmyTypeInfo::GetName() const
  {
    return "SimArmy";
  }

  void SimArmyTypeInfo::Init()
  {
    size_ = sizeof(SimArmy);
    scfa::RType::Init();
    AddBase_IArmy(this);
    Finish();
  }

  void SimArmyTypeInfo::AddBase_IArmy(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* const baseType = IArmy::StaticGetClass();

    scfa::AddReflectedBaseType(typeInfo, baseType, scfa::BaseSubobjectOffset<SimArmy, IArmy>());
  }

  void register_SimArmyTypeInfo()
  {
    (void)gSimArmyTypeInfo;
  }
} // namespace moho

namespace
{
  struct SimArmyTypeInfoBootstrap
  {
    SimArmyTypeInfoBootstrap()
    {
      moho::register_SimArmyTypeInfo();
    }
  };

  SimArmyTypeInfoBootstrap gSimArmyTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SimArmyTypeInfo_411663,
  moho::register_SimArmyTypeInfo
)
