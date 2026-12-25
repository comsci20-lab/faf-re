// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/PropTypeInfo.h"

#include <typeinfo>

#include "moho/entity/Entity.h"
#include "moho/entity/Prop.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  SPropPriorityInfoTypeInfo::SPropPriorityInfoTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SPropPriorityInfo), this);
  }

  SPropPriorityInfoTypeInfo::~SPropPriorityInfoTypeInfo() = default;

  const char* SPropPriorityInfoTypeInfo::GetName() const
  {
    return "SPropPriorityInfo";
  }

  void SPropPriorityInfoTypeInfo::Init()
  {
    size_ = sizeof(SPropPriorityInfo);
    scfa::RType::Init();
    Finish();
  }

  PropTypeInfo::PropTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(Prop), this);
  }

  PropTypeInfo::~PropTypeInfo() = default;

  const char* PropTypeInfo::GetName() const
  {
    return "Prop";
  }

  void PropTypeInfo::Init()
  {
    size_ = sizeof(Prop);
    AddBase_Entity(this);
    scfa::RType::Init();
    Version(1);
    Finish();
  }

  void PropTypeInfo::AddBase_Entity(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<Entity>(typeInfo);
  }

  void register_SPropPriorityInfoTypeInfo()
  {
    static SPropPriorityInfoTypeInfo sInstance;
    (void)sInstance;
  }

  void register_PropTypeInfo()
  {
    static PropTypeInfo sInstance;
    (void)sInstance;
  }
} // namespace moho

namespace
{
  struct PropTypeInfoBootstrap
  {
    PropTypeInfoBootstrap()
    {
      moho::register_SPropPriorityInfoTypeInfo();
      moho::register_PropTypeInfo();
    }
  };

  PropTypeInfoBootstrap gPropTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SPropPriorityInfoTypeInfo_e6e11f,
  moho::register_SPropPriorityInfoTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_PropTypeInfo_e6e11f,
  moho::register_PropTypeInfo
)
