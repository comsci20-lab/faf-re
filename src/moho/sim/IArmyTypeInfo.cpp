// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/IArmyTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/sim/IArmy.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gIArmyTypeInfoPreregistered = false;

  [[nodiscard]] moho::IArmyTypeInfo* AcquireIArmyTypeInfo()
  {
    static moho::IArmyTypeInfo sInstance;
    return &sInstance;
  }
} // namespace

namespace moho
{
  IArmyTypeInfo::~IArmyTypeInfo() = default;

  const char* IArmyTypeInfo::GetName() const
  {
    return "IArmy";
  }

  void IArmyTypeInfo::Init()
  {
    size_ = sizeof(moho::IArmy);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs/preregisters startup-owned RTTI descriptor storage for `IArmy`.
   */
  scfa::RType* preregister_IArmyTypeInfo()
  {
    auto* const typeInfo = AcquireIArmyTypeInfo();
    if (!gIArmyTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(IArmy), typeInfo);
      gIArmyTypeInfoPreregistered = true;
    }

    IArmy::sType = typeInfo;
    return typeInfo;
  }

  /**
   * Runs `IArmy` typeinfo preregistration.
   */
  void register_IArmyTypeInfo()
  {
    (void)preregister_IArmyTypeInfo();
  }
} // namespace moho

namespace
{
  struct IArmyTypeInfoBootstrap
  {
    IArmyTypeInfoBootstrap()
    {
      (void)moho::register_IArmyTypeInfo();
    }
  };

  [[maybe_unused]] IArmyTypeInfoBootstrap gIArmyTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IArmyTypeInfo_0717a0,
  moho::register_IArmyTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_IArmyTypeInfo_0717a0,
  moho::preregister_IArmyTypeInfo
)
