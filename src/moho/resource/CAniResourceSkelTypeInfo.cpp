// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CAniResourceSkelTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/resource/CAniResourceSkel.h"
#include "moho/resource/ResourceReflectionHelpers.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CAniResourceSkelTypeInfo;

  [[nodiscard]] TypeInfo& AcquireCAniResourceSkelTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct CAniResourceSkelTypeInfoBootstrap
  {
    CAniResourceSkelTypeInfoBootstrap()
    {
      moho::register_CAniResourceSkelTypeInfo();
    }
  };

  CAniResourceSkelTypeInfoBootstrap gCAniResourceSkelTypeInfoBootstrap;
} // namespace

namespace moho
{
  CAniResourceSkelTypeInfo::CAniResourceSkelTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CAniResourceSkel), this);
  }

  CAniResourceSkelTypeInfo::~CAniResourceSkelTypeInfo() = default;

  const char* CAniResourceSkelTypeInfo::GetName() const
  {
    return "CAniResourceSkel";
  }

  /**
   * Registers `CAniSkel` as this type's reflected base at offset 0. The shared resource_reflection::AddBase lane does
   * the field construction, and Init reaches it here.
   */
  void CAniResourceSkelTypeInfo::AddBase_CAniSkel(
    scfa::RType* const typeInfo
  )
  {
    resource_reflection::AddBase(typeInfo, resource_reflection::ResolveCAniSkelType());
  }

  /**
   * Initializes reflection metadata for `CAniResourceSkel` and registers
   * `CAniSkel` as the single base type.
   */
  void CAniResourceSkelTypeInfo::Init()
  {
    size_ = sizeof(CAniResourceSkel);
    scfa::RType::Init();
    AddBase_CAniSkel(this);
    Finish();
  }

  void register_CAniResourceSkelTypeInfo()
  {
    (void)AcquireCAniResourceSkelTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CAniResourceSkelTypeInfo_66d271,
  moho::register_CAniResourceSkelTypeInfo
)
