// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/SEfxCurveTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/effects/rendering/SEfxCurve.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::SEfxCurveTypeInfo;

  [[nodiscard]] TypeInfo& AcquireSEfxCurveTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct SEfxCurveTypeInfoBootstrap
  {
    SEfxCurveTypeInfoBootstrap()
    {
      (void)moho::register_SEfxCurveTypeInfo();
    }
  };

  SEfxCurveTypeInfoBootstrap gSEfxCurveTypeInfoBootstrap;
} // namespace

namespace moho
{
  SEfxCurveTypeInfo::SEfxCurveTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SEfxCurve), this);
  }

  SEfxCurveTypeInfo::~SEfxCurveTypeInfo() = default;

  const char* SEfxCurveTypeInfo::GetName() const
  {
    return "SEfxCurve";
  }

  void SEfxCurveTypeInfo::Init()
  {
    size_ = sizeof(SEfxCurve);
    scfa::RType::Init();
    Finish();
  }

  void register_SEfxCurveTypeInfo()
  {
    (void)AcquireSEfxCurveTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SEfxCurveTypeInfo_49049d,
  moho::register_SEfxCurveTypeInfo
)
