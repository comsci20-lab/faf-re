// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CAniSkelTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/animation/CAniSkel.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CAniSkelTypeInfo* AcquireCAniSkelTypeInfo()
  {
    static moho::CAniSkelTypeInfo sInstance;
    return &sInstance;
  }

  struct CAniSkelTypeInfoBootstrap
  {
    CAniSkelTypeInfoBootstrap()
    {
      moho::register_CAniSkelTypeInfo();
    }
  };

  CAniSkelTypeInfoBootstrap gCAniSkelTypeInfoBootstrap;
} // namespace

namespace moho
{
  CAniSkelTypeInfo::~CAniSkelTypeInfo() = default;

  const char* CAniSkelTypeInfo::GetName() const
  {
    return "CAniSkel";
  }

  /**
   * Initializes reflection metadata for `CAniSkel` (`sizeof = 0x2C`).
   */
  void CAniSkelTypeInfo::Init()
  {
    size_ = sizeof(CAniSkel);
    scfa::RType::Init();
    Finish();
  }

  scfa::RType* preregister_CAniSkelTypeInfo()
  {
    CAniSkelTypeInfo* const typeInfo = AcquireCAniSkelTypeInfo();
    scfa::PreRegisterRType(typeid(CAniSkel), typeInfo);
    return typeInfo;
  }

  void register_CAniSkelTypeInfo()
  {
    (void)preregister_CAniSkelTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CAniSkelTypeInfo_9b39e1,
  moho::preregister_CAniSkelTypeInfo
)
