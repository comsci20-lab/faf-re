// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/command/EUnitCommandTypeTypeInfo.h"

#include <cstdlib>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the load/save
   * callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). This is an independent `__xc_a`
   * static initializer, separate from `EUnitCommandTypeTypeInfo`'s own
   * initializer above.
   *
   * See the per-instantiation address list on `scfa::PrimitiveSerHelper` in
   * Reflection.h.
   */
  scfa::PrimitiveSerHelper<moho::EUnitCommandType, int> gEUnitCommandTypePrimitiveSerializer;
} // namespace

namespace moho
{
  /**
   * Preregisters the enum type descriptor for `EUnitCommandType` with the reflection registry.
   */
  EUnitCommandTypeTypeInfo::EUnitCommandTypeTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EUnitCommandType), this);
  }

  EUnitCommandTypeTypeInfo::~EUnitCommandTypeTypeInfo() = default;

  const char* EUnitCommandTypeTypeInfo::GetName() const
  {
    return "EUnitCommandType";
  }

  void EUnitCommandTypeTypeInfo::Init()
  {
    size_ = sizeof(EUnitCommandType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EUnitCommandTypeTypeInfo::AddEnums()
  {
    mPrefix = "UNITCOMMAND_";
    AddEnum(StripPrefix("UNITCOMMAND_None"), 0);
    AddEnum(StripPrefix("UNITCOMMAND_Stop"), 1);
    AddEnum(StripPrefix("UNITCOMMAND_Move"), 2);
    AddEnum(StripPrefix("UNITCOMMAND_Dive"), 3);
    AddEnum(StripPrefix("UNITCOMMAND_FormMove"), 4);
    AddEnum(StripPrefix("UNITCOMMAND_BuildSiloTactical"), 5);
    AddEnum(StripPrefix("UNITCOMMAND_BuildSiloNuke"), 6);
    AddEnum(StripPrefix("UNITCOMMAND_BuildFactory"), 7);
    AddEnum(StripPrefix("UNITCOMMAND_BuildMobile"), 8);
    AddEnum(StripPrefix("UNITCOMMAND_BuildAssist"), 9);
    AddEnum(StripPrefix("UNITCOMMAND_Attack"), 10);
    AddEnum(StripPrefix("UNITCOMMAND_FormAttack"), 11);
    AddEnum(StripPrefix("UNITCOMMAND_Nuke"), 12);
    AddEnum(StripPrefix("UNITCOMMAND_Tactical"), 13);
    AddEnum(StripPrefix("UNITCOMMAND_Teleport"), 14);
    AddEnum(StripPrefix("UNITCOMMAND_Guard"), 15);
    AddEnum(StripPrefix("UNITCOMMAND_Patrol"), 16);
    AddEnum(StripPrefix("UNITCOMMAND_Ferry"), 17);
    AddEnum(StripPrefix("UNITCOMMAND_FormPatrol"), 18);
    AddEnum(StripPrefix("UNITCOMMAND_Reclaim"), 19);
    AddEnum(StripPrefix("UNITCOMMAND_Repair"), 20);
    AddEnum(StripPrefix("UNITCOMMAND_Capture"), 21);
    AddEnum(StripPrefix("UNITCOMMAND_TransportLoadUnits"), 22);
    AddEnum(StripPrefix("UNITCOMMAND_TransportReverseLoadUnits"), 23);
    AddEnum(StripPrefix("UNITCOMMAND_TransportUnloadUnits"), 24);
    AddEnum(StripPrefix("UNITCOMMAND_TransportUnloadSpecificUnits"), 25);
    AddEnum(StripPrefix("UNITCOMMAND_DetachFromTransport"), 26);
    AddEnum(StripPrefix("UNITCOMMAND_Upgrade"), 27);
    AddEnum(StripPrefix("UNITCOMMAND_Script"), 28);
    AddEnum(StripPrefix("UNITCOMMAND_AssistCommander"), 29);
    AddEnum(StripPrefix("UNITCOMMAND_KillSelf"), 30);
    AddEnum(StripPrefix("UNITCOMMAND_DestroySelf"), 31);
    AddEnum(StripPrefix("UNITCOMMAND_Sacrifice"), 32);
    AddEnum(StripPrefix("UNITCOMMAND_Pause"), 33);
    AddEnum(StripPrefix("UNITCOMMAND_OverCharge"), 34);
    AddEnum(StripPrefix("UNITCOMMAND_AggressiveMove"), 35);
    AddEnum(StripPrefix("UNITCOMMAND_FormAggressiveMove"), 36);
    AddEnum(StripPrefix("UNITCOMMAND_AssistMove"), 37);
    AddEnum(StripPrefix("UNITCOMMAND_SpecialAction"), 38);
    AddEnum(StripPrefix("UNITCOMMAND_Dock"), 39);
  }

  /**
   * Constructs the static `EUnitCommandTypeTypeInfo` descriptor.
   */
  void register_EUnitCommandTypeTypeInfo()
  {
    static EUnitCommandTypeTypeInfo sInstance;
  }
} // namespace moho

// Phase-1 pre-registration: run this descriptor registration ahead of every
// consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EUnitCommandTypeTypeInfo_14a04b,
  moho::register_EUnitCommandTypeTypeInfo
)
