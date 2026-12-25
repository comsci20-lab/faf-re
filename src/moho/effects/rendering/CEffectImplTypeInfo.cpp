// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/CEffectImplTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/effects/rendering/CEffectImpl.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CEffectImplTypeInfo* AcquireCEffectImplTypeInfo()
  {
    static moho::CEffectImplTypeInfo sInstance;
    return &sInstance;
  }

  struct CEffectImplTypeInfoBootstrap
  {
    CEffectImplTypeInfoBootstrap()
    {
      (void)moho::register_CEffectImplTypeInfo();
    }
  };

  [[maybe_unused]] CEffectImplTypeInfoBootstrap gCEffectImplTypeInfoBootstrap;
} // namespace

namespace moho
{
  CEffectImplTypeInfo::~CEffectImplTypeInfo() = default;

  const char* CEffectImplTypeInfo::GetName() const
  {
    return "CEffectImpl";
  }

  void CEffectImplTypeInfo::Init()
  {
    size_ = sizeof(CEffectImpl);
    AddBase_IEffect(this);
    scfa::RType::Init();
    Finish();
  }

  void CEffectImplTypeInfo::AddBase_IEffect(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBaseType(typeInfo, IEffect::StaticGetClass());
  }

  /**
   * Constructs/preregisters startup RTTI metadata for `moho::CEffectImpl`.
   */
  scfa::RType* register_CEffectImplTypeInfo_00()
  {
    CEffectImplTypeInfo* const typeInfo = AcquireCEffectImplTypeInfo();
    scfa::PreRegisterRType(typeid(CEffectImpl), typeInfo);
    return typeInfo;
  }

  /**
   * Registers `CEffectImpl` RTTI bootstrap and installs process-exit cleanup.
   */
  void register_CEffectImplTypeInfo()
  {
    (void)register_CEffectImplTypeInfo_00();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CEffectImplTypeInfo_00_261522,
  moho::register_CEffectImplTypeInfo_00
)
