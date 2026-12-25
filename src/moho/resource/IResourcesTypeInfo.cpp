// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/IResourcesTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/IResources.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::IResourcesTypeInfo& AcquireIResourcesTypeInfo()
  {
    static moho::IResourcesTypeInfo sInstance;
    return sInstance;
  }

  struct IResourcesTypeInfoStartup
  {
    IResourcesTypeInfoStartup()
    {
      moho::register_IResourcesTypeInfo();
    }
  };

  [[maybe_unused]] IResourcesTypeInfoStartup gIResourcesTypeInfoStartup;
} // namespace

namespace moho
{
  IResourcesTypeInfo::IResourcesTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(IResources), this);
  }

  IResourcesTypeInfo::~IResourcesTypeInfo() = default;

  const char* IResourcesTypeInfo::GetName() const
  {
    return "IResources";
  }

  void IResourcesTypeInfo::Init()
  {
    size_ = sizeof(IResources);
    scfa::RType::Init();
    Finish();
  }

  void register_IResourcesTypeInfo()
  {
    (void)AcquireIResourcesTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IResourcesTypeInfo_80c926,
  moho::register_IResourcesTypeInfo
)
