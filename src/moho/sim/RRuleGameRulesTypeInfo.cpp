// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/RRuleGameRulesTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/sim/RRuleGameRules.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RRuleGameRulesTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRRuleGameRulesTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RRuleGameRulesTypeInfoBootstrap
  {
    RRuleGameRulesTypeInfoBootstrap()
    {
      (void)moho::register_RRuleGameRulesTypeInfoStartup();
    }
  };

  RRuleGameRulesTypeInfoBootstrap gRRuleGameRulesTypeInfoBootstrap;
} // namespace

namespace moho
{
  scfa::RType* RRuleGameRules::sType = nullptr;
  scfa::RType* RRuleGameRules::sType2 = nullptr;

  scfa::RType* RRuleGameRules::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(RRuleGameRules));
    }
    return sType;
  }

  // The four bytes are `8B 40 5C C3`, which is no x86 calling convention, not a
  // callable body. It has zero evidence of its own - no code caller,
  // unreachable per the enriched index.
  //
  // Both were previously as a named getter (a deleted overlay, over an invented
  // a deleted overlay); that body has been deleted and both tokens marked skip.

  RRuleGameRulesTypeInfo::RRuleGameRulesTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RRuleGameRules), this);
  }

  RRuleGameRulesTypeInfo::~RRuleGameRulesTypeInfo() = default;

  const char* RRuleGameRulesTypeInfo::GetName() const
  {
    return "RRuleGameRules";
  }

  void RRuleGameRulesTypeInfo::Init()
  {
    size_ = sizeof(RRuleGameRules);
    scfa::RType::Init();
    Finish();
  }

  void register_RRuleGameRulesTypeInfoStartup()
  {
    (void)AcquireRRuleGameRulesTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RRuleGameRulesTypeInfoStartup_ea72de,
  moho::register_RRuleGameRulesTypeInfoStartup
)
