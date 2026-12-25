// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/CEffectManagerImplTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/effects/rendering/CEffectManagerImpl.h"
#include "moho/effects/rendering/IEffectManager.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CEffectManagerImplTypeInfo* AcquireCEffectManagerImplTypeInfo()
  {
    static moho::CEffectManagerImplTypeInfo sInstance;
    return &sInstance;
  }
} // namespace

namespace moho
{
  CEffectManagerImplTypeInfo::~CEffectManagerImplTypeInfo() = default;

  const char* CEffectManagerImplTypeInfo::GetName() const
  {
    return "CEffectManagerImpl";
  }

  void CEffectManagerImplTypeInfo::Init()
  {
    size_ = sizeof(CEffectManagerImpl);
    scfa::RType::Init();
    AddBase_IEffectManager(this);
    Finish();
  }

  void CEffectManagerImplTypeInfo::AddBase_IEffectManager(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBaseType(typeInfo, IEffectManager::StaticGetClass());
  }

  /**
   * Constructs/preregisters startup RTTI metadata for `moho::CEffectManagerImpl`.
   */
  scfa::RType* register_CEffectManagerImplTypeInfo_00()
  {
    CEffectManagerImplTypeInfo* const typeInfo = AcquireCEffectManagerImplTypeInfo();
    scfa::PreRegisterRType(typeid(CEffectManagerImpl), typeInfo);
    return typeInfo;
  }

  /**
   * Registers `CEffectManagerImpl` RTTI bootstrap and installs process-exit cleanup.
   */
  void register_CEffectManagerImplTypeInfo()
  {
    (void)register_CEffectManagerImplTypeInfo_00();
  }
} // namespace moho

namespace
{
  struct CEffectManagerImplTypeInfoBootstrap
  {
    CEffectManagerImplTypeInfoBootstrap()
    {
      (void)moho::register_CEffectManagerImplTypeInfo();
    }
  };

  [[maybe_unused]] CEffectManagerImplTypeInfoBootstrap gCEffectManagerImplTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CEffectManagerImplTypeInfo_00_3343ce,
  moho::register_CEffectManagerImplTypeInfo_00
)
