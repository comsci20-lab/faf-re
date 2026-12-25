// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/SParamKeyTypeInfo.h"

#include <typeinfo>

#include "moho/audio/SParamKey.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::SParamKeyTypeInfo;

  [[nodiscard]] TypeInfo& GetSParamKeyTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  SParamKeyTypeInfo::SParamKeyTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SParamKey), this);
  }

  SParamKeyTypeInfo::~SParamKeyTypeInfo() = default;

  const char* SParamKeyTypeInfo::GetName() const
  {
    return "SParamKey";
  }

  void SParamKeyTypeInfo::Init()
  {
    size_ = sizeof(SParamKey);
    scfa::RType::Init();
    Finish();
  }

  void register_SParamKeyTypeInfo()
  {
    (void)GetSParamKeyTypeInfo();
  }
} // namespace moho

namespace
{
  struct SParamKeyTypeInfoBootstrap
  {
    SParamKeyTypeInfoBootstrap()
    {
      moho::register_SParamKeyTypeInfo();
    }
  };

  [[maybe_unused]] SParamKeyTypeInfoBootstrap gSParamKeyTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SParamKeyTypeInfo_20c8e5,
  moho::register_SParamKeyTypeInfo
)
