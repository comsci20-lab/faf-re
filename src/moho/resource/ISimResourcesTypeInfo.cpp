// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/ISimResourcesTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/ISimResources.h"
#include "moho/resource/ResourceReflectionHelpers.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::ISimResourcesTypeInfo& AcquireISimResourcesTypeInfo()
  {
    static moho::ISimResourcesTypeInfo sInstance;
    return sInstance;
  }

  struct ISimResourcesTypeInfoStartup
  {
    ISimResourcesTypeInfoStartup()
    {
      moho::register_ISimResourcesTypeInfo();
    }
  };

  [[maybe_unused]] ISimResourcesTypeInfoStartup gISimResourcesTypeInfoStartup;
} // namespace

namespace moho
{
  ISimResourcesTypeInfo::ISimResourcesTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(ISimResources), this);
  }

  ISimResourcesTypeInfo::~ISimResourcesTypeInfo() = default;

  const char* ISimResourcesTypeInfo::GetName() const
  {
    return "ISimResources";
  }

  void ISimResourcesTypeInfo::Init()
  {
    size_ = sizeof(moho::ISimResources);
    scfa::RType::Init();
    AddBase_IResources(this);
    Finish();
  }

  void ISimResourcesTypeInfo::AddBase_IResources(
    scfa::RType* const typeInfo
  )
  {
    moho::resource_reflection::AddBase(typeInfo, moho::resource_reflection::ResolveIResourcesType());
  }

  void register_ISimResourcesTypeInfo()
  {
    (void)AcquireISimResourcesTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ISimResourcesTypeInfo_415ee2,
  moho::register_ISimResourcesTypeInfo
)
