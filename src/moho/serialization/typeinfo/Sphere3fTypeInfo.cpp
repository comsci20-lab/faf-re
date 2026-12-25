// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/typeinfo/Sphere3fTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::Sphere3fTypeInfo& AcquireSphere3fTypeInfo()
  {
    static moho::Sphere3fTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  Sphere3fTypeInfo::Sphere3fTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Sphere3<float>), this);
  }

  Sphere3fTypeInfo::~Sphere3fTypeInfo()
  {
    fields_ = {};
    bases_ = {};
  }

  const char* Sphere3fTypeInfo::GetName() const
  {
    return "Sphere3f";
  }

  void Sphere3fTypeInfo::Init()
  {
    size_ = sizeof(moho::math::Sphere3<float>);
    scfa::RType::Init();
    Finish();
  }

  void register_Sphere3fTypeInfo()
  {
    (void)AcquireSphere3fTypeInfo();
  }
} // namespace moho

namespace
{
  struct Sphere3fTypeInfoBootstrap
  {
    Sphere3fTypeInfoBootstrap()
    {
      (void)moho::register_Sphere3fTypeInfo();
    }
  };

  [[maybe_unused]] Sphere3fTypeInfoBootstrap gSphere3fTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_Sphere3fTypeInfo_96ea18,
  moho::register_Sphere3fTypeInfo
)
