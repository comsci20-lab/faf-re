// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CParticleTextureTypeInfo.h"

#include <typeinfo>

#include "moho/resource/CParticleTexture.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CParticleTextureTypeInfo;

  [[nodiscard]] TypeInfo& AcquireCParticleTextureTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct CParticleTextureTypeInfoBootstrap
  {
    CParticleTextureTypeInfoBootstrap()
    {
      moho::register_CParticleTextureTypeInfo();
    }
  };

  CParticleTextureTypeInfoBootstrap gCParticleTextureTypeInfoBootstrap;
} // namespace

namespace moho
{
  CParticleTextureTypeInfo::CParticleTextureTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CParticleTexture), this);
  }

  CParticleTextureTypeInfo::~CParticleTextureTypeInfo() = default;

  const char* CParticleTextureTypeInfo::GetName() const
  {
    return "CParticleTexture";
  }

  void CParticleTextureTypeInfo::Init()
  {
    size_ = sizeof(CParticleTexture);
    scfa::RType::Init();
    Finish();
  }

  void register_CParticleTextureTypeInfo()
  {
    (void)AcquireCParticleTextureTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CParticleTextureTypeInfo_88240b,
  moho::register_CParticleTextureTypeInfo
)
