// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/typeinfo/SWorldBeamTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using SWorldBeamBlendModeTypeInfo = moho::SWorldBeam_BlendModeTypeInfo;
  using SWorldBeamTypeInfo = moho::SWorldBeamTypeInfo;

  [[nodiscard]] SWorldBeamBlendModeTypeInfo& AcquireSWorldBeamBlendModeTypeInfo()
  {
    static SWorldBeamBlendModeTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] SWorldBeamTypeInfo& AcquireSWorldBeamTypeInfo()
  {
    static SWorldBeamTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  SWorldBeam_BlendModeTypeInfo::SWorldBeam_BlendModeTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(SWorldBeam::BlendMode), this);
  }

  SWorldBeam_BlendModeTypeInfo::~SWorldBeam_BlendModeTypeInfo() = default;

  const char* SWorldBeam_BlendModeTypeInfo::GetName() const
  {
    return "SWorldBeam_BlendMode";
  }

  void SWorldBeam_BlendModeTypeInfo::Init()
  {
    size_ = sizeof(SWorldBeam::BlendMode);
    scfa::RType::Init();
    Finish();
  }

  void register_SWorldBeam_BlendModeTypeInfo()
  {
    (void)AcquireSWorldBeamBlendModeTypeInfo();
  }

  SWorldBeamTypeInfo::SWorldBeamTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SWorldBeam), this);
  }

  SWorldBeamTypeInfo::~SWorldBeamTypeInfo()
  {
    fields_ = {};
    bases_ = {};
  }

  const char* SWorldBeamTypeInfo::GetName() const
  {
    return "SWorldBeam";
  }

  void SWorldBeamTypeInfo::Init()
  {
    size_ = sizeof(SWorldBeam);
    scfa::RType::Init();
    Finish();
  }

  void register_SWorldBeamTypeInfo()
  {
    (void)AcquireSWorldBeamTypeInfo();
  }
} // namespace moho

namespace
{
  struct SWorldBeamTypeInfoBootstrap
  {
    SWorldBeamTypeInfoBootstrap()
    {
      moho::register_SWorldBeam_BlendModeTypeInfo();
      (void)moho::register_SWorldBeamTypeInfo();
    }
  };

  SWorldBeamTypeInfoBootstrap gSWorldBeamTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SWorldBeam_BlendModeTypeInfo_3b975d,
  moho::register_SWorldBeam_BlendModeTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_SWorldBeamTypeInfo_3b975d,
  moho::register_SWorldBeamTypeInfo
)
