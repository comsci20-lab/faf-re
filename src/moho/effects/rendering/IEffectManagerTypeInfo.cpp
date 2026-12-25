// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/IEffectManagerTypeInfo.h"

#include <typeinfo>

#include "moho/effects/rendering/IEffectManager.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  IEffectManagerTypeInfo::~IEffectManagerTypeInfo() = default;

  const char* IEffectManagerTypeInfo::GetName() const
  {
    return "IEffectManager";
  }

  void IEffectManagerTypeInfo::Init()
  {
    size_ = sizeof(IEffectManager);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs/preregisters RTTI metadata for `moho::IEffectManager`.
   */
  [[nodiscard]] scfa::RType* preregister_IEffectManagerTypeInfo()
  {
    static IEffectManagerTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(IEffectManager), &typeInfo);
    return &typeInfo;
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_IEffectManagerTypeInfo_eb16ac,
  moho::preregister_IEffectManagerTypeInfo
)
