// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/RScmResourceTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/RScmResource.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RScmResourceTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRScmResourceTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct RScmResourceTypeInfoBootstrap
  {
    RScmResourceTypeInfoBootstrap()
    {
      moho::register_RScmResourceTypeInfo();
    }
  };

  RScmResourceTypeInfoBootstrap gRScmResourceTypeInfoBootstrap;
} // namespace

namespace moho
{
  RScmResourceTypeInfo::RScmResourceTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RScmResource), this);
  }

  RScmResourceTypeInfo::~RScmResourceTypeInfo() = default;

  const char* RScmResourceTypeInfo::GetName() const
  {
    return "RScmResource";
  }

  /**
   * Initializes reflection metadata for `RScmResource`
   * (`binary object size = 0x4C`) and finalizes indices.
   */
  void RScmResourceTypeInfo::Init()
  {
    size_ = sizeof(moho::RScmResource);
    scfa::RType::Init();
    Finish();
  }

  void register_RScmResourceTypeInfo()
  {
    (void)AcquireRScmResourceTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RScmResourceTypeInfo_2222b3,
  moho::register_RScmResourceTypeInfo
)
