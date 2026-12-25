// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/InfluenceMapEntryTypeInfo.h"

#include <typeinfo>

#include "moho/sim/CInfluenceMap.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  moho::InfluenceMapEntryTypeInfo gInfluenceMapEntryTypeInfo;
}

namespace moho
{
  InfluenceMapEntryTypeInfo::InfluenceMapEntryTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(InfluenceMapEntry), this);
  }

  /**
   * Forces InfluenceMapEntry RTTI preregistration bootstrap.
   */
  void register_InfluenceMapEntryTypeInfo()
  {
    (void)gInfluenceMapEntryTypeInfo;
  }

  InfluenceMapEntryTypeInfo::~InfluenceMapEntryTypeInfo() = default;

  const char* InfluenceMapEntryTypeInfo::GetName() const
  {
    return "InfluenceMapEntry";
  }

  void InfluenceMapEntryTypeInfo::Init()
  {
    size_ = sizeof(InfluenceMapEntry);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho

namespace
{
  struct InfluenceMapEntryTypeInfoBootstrap
  {
    InfluenceMapEntryTypeInfoBootstrap()
    {
      moho::register_InfluenceMapEntryTypeInfo();
    }
  };

  InfluenceMapEntryTypeInfoBootstrap gInfluenceMapEntryTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_InfluenceMapEntryTypeInfo_c13fe8,
  moho::register_InfluenceMapEntryTypeInfo
)
