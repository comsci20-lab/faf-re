// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/IEffectTypeInfo.h"

#include <typeinfo>

#include "moho/effects/rendering/IEffect.h"
#include "moho/script/CScriptObject.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  IEffectTypeInfo::~IEffectTypeInfo() = default;

  const char* IEffectTypeInfo::GetName() const
  {
    return "IEffect";
  }

  void IEffectTypeInfo::Init()
  {
    size_ = sizeof(IEffect);
    AddBase_CScriptObject(this);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs/preregisters RTTI metadata for `moho::IEffect`.
   */
  [[nodiscard]] scfa::RType* preregister_IEffectTypeInfo()
  {
    static IEffectTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(IEffect), &typeInfo);
    return &typeInfo;
  }

  void IEffectTypeInfo::AddBase_CScriptObject(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBaseType(typeInfo, CScriptObject::StaticGetClass());
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_IEffectTypeInfo_a0fdce,
  moho::preregister_IEffectTypeInfo
)
