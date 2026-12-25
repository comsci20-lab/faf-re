// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/typeinfo/SWorldParticleTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using SWorldParticleBlendModeTypeInfo = moho::SWorldParticle_BlendModeTypeInfo;
  using SWorldParticleZModeTypeInfo = moho::SWorldParticle_ZModeTypeInfo;
  using SWorldParticleTypeInfo = moho::SWorldParticleTypeInfo;

  [[nodiscard]] SWorldParticleBlendModeTypeInfo& AcquireSWorldParticleBlendModeTypeInfo()
  {
    static SWorldParticleBlendModeTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] SWorldParticleZModeTypeInfo& AcquireSWorldParticleZModeTypeInfo()
  {
    static SWorldParticleZModeTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] SWorldParticleTypeInfo& AcquireSWorldParticleTypeInfo()
  {
    static SWorldParticleTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  SWorldParticle_BlendModeTypeInfo::SWorldParticle_BlendModeTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(SWorldParticle::BlendMode), this);
  }

  SWorldParticle_BlendModeTypeInfo::~SWorldParticle_BlendModeTypeInfo() = default;

  const char* SWorldParticle_BlendModeTypeInfo::GetName() const
  {
    return "SWorldParticle_BlendMode";
  }

  void SWorldParticle_BlendModeTypeInfo::Init()
  {
    size_ = sizeof(SWorldParticle::BlendMode);
    scfa::RType::Init();
    Finish();
  }

  void register_SWorldParticle_BlendModeTypeInfo()
  {
    (void)AcquireSWorldParticleBlendModeTypeInfo();
  }

  SWorldParticle_ZModeTypeInfo::SWorldParticle_ZModeTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(SWorldParticle::ZMode), this);
  }

  SWorldParticle_ZModeTypeInfo::~SWorldParticle_ZModeTypeInfo() = default;

  const char* SWorldParticle_ZModeTypeInfo::GetName() const
  {
    return "SWorldParticle_ZMode";
  }

  void SWorldParticle_ZModeTypeInfo::Init()
  {
    size_ = sizeof(SWorldParticle::ZMode);
    scfa::RType::Init();
    Finish();
  }

  void register_SWorldParticle_ZModeTypeInfo()
  {
    (void)AcquireSWorldParticleZModeTypeInfo();
  }

  SWorldParticleTypeInfo::SWorldParticleTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SWorldParticle), this);
  }

  SWorldParticleTypeInfo::~SWorldParticleTypeInfo()
  {
    fields_ = {};
    bases_ = {};
  }

  const char* SWorldParticleTypeInfo::GetName() const
  {
    return "SWorldParticle";
  }

  void SWorldParticleTypeInfo::Init()
  {
    size_ = sizeof(SWorldParticle);
    scfa::RType::Init();
    Finish();
  }

  void register_SWorldParticleTypeInfo()
  {
    (void)AcquireSWorldParticleTypeInfo();
  }
} // namespace moho

namespace
{
  struct SWorldParticleTypeInfoBootstrap
  {
    SWorldParticleTypeInfoBootstrap()
    {
      moho::register_SWorldParticle_BlendModeTypeInfo();
      moho::register_SWorldParticle_ZModeTypeInfo();
      (void)moho::register_SWorldParticleTypeInfo();
    }
  };

  SWorldParticleTypeInfoBootstrap gSWorldParticleTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SWorldParticle_BlendModeTypeInfo_eb7e20,
  moho::register_SWorldParticle_BlendModeTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_SWorldParticle_ZModeTypeInfo_eb7e20,
  moho::register_SWorldParticle_ZModeTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_SWorldParticleTypeInfo_eb7e20,
  moho::register_SWorldParticleTypeInfo
)
