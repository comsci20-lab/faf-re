// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/CArmyStatsTypeInfo.h"

#include <typeinfo>

#include "moho/misc/Stats.h"
#include "moho/sim/CArmyStats.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  moho::CArmyStatsTypeInfo gCArmyStatsTypeInfo;
}

namespace moho
{
  CArmyStatsTypeInfo::CArmyStatsTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CArmyStats), this);
  }

  /**
   * Forces CArmyStats RTTI preregistration bootstrap.
   */
  void register_CArmyStatsTypeInfo()
  {
    (void)gCArmyStatsTypeInfo;
  }

  CArmyStatsTypeInfo::~CArmyStatsTypeInfo() = default;

  const char* CArmyStatsTypeInfo::GetName() const
  {
    return "CArmyStats";
  }

  void CArmyStatsTypeInfo::Init()
  {
    size_ = sizeof(CArmyStats);
    scfa::RType::Init();
    AddBase_StatsCArmyStatItem(this);
    Finish();
  }

  void CArmyStatsTypeInfo::AddBase_StatsCArmyStatItem(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBaseViaSlot<Stats<CArmyStatItem>>(typeInfo);
  }
} // namespace moho

namespace
{
  struct CArmyStatsTypeInfoBootstrap
  {
    CArmyStatsTypeInfoBootstrap()
    {
      moho::register_CArmyStatsTypeInfo();
    }
  };

  CArmyStatsTypeInfoBootstrap gCArmyStatsTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CArmyStatsTypeInfo_a19502,
  moho::register_CArmyStatsTypeInfo
)
