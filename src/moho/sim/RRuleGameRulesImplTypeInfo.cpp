// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/RRuleGameRulesImplTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/sim/RRuleGameRules.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RRuleGameRulesImplTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRRuleGameRulesImplTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RRuleGameRulesImplTypeInfoBootstrap
  {
    RRuleGameRulesImplTypeInfoBootstrap()
    {
      (void)moho::register_RRuleGameRulesImplTypeInfoStartup();
    }
  };

  RRuleGameRulesImplTypeInfoBootstrap gRRuleGameRulesImplTypeInfoBootstrap;
} // namespace

namespace moho
{
  scfa::RType* RRuleGameRulesImpl::sType = nullptr;

  scfa::RType* RRuleGameRulesImpl::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(RRuleGameRulesImpl));
    }
    return sType;
  }

  RRuleGameRulesImplTypeInfo::RRuleGameRulesImplTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RRuleGameRulesImpl), this);
  }

  RRuleGameRulesImplTypeInfo::~RRuleGameRulesImplTypeInfo() = default;

  const char* RRuleGameRulesImplTypeInfo::GetName() const
  {
    return "RRuleGameRulesImpl";
  }

  void RRuleGameRulesImplTypeInfo::Init()
  {
    size_ = sizeof(RRuleGameRulesImpl);
    scfa::RType::Init();
    AddBase_RRuleGameRules(this);
    Finish();
  }

  /**
   * Registers `RRuleGameRules` as this type's reflected base at offset 0.
   */
  void RRuleGameRulesImplTypeInfo::AddBase_RRuleGameRules(
    scfa::RType* const typeInfo
  )
  {
    scfa::RField baseField{};
    baseField.mType = RRuleGameRules::StaticGetClass();
    baseField.mName = baseField.mType->GetName();
    baseField.mOffset = 0;
    baseField.mFlags = 0;
    baseField.mDesc = nullptr;
    typeInfo->AddBase(baseField);
  }

  void register_RRuleGameRulesImplTypeInfoStartup()
  {
    (void)AcquireRRuleGameRulesImplTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RRuleGameRulesImplTypeInfoStartup_b5a065,
  moho::register_RRuleGameRulesImplTypeInfoStartup
)
