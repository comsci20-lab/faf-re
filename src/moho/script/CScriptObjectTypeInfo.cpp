// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/script/CScriptObjectTypeInfo.h"

#include <typeinfo>

#include "moho/script/CScriptObject.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CScriptObjectTypeInfo& ScriptObjectTypeInfoSingleton()
  {
    static moho::CScriptObjectTypeInfo sTypeInfo{};
    return sTypeInfo;
  }

  /**
   * Adds scfa::RObject as a reflected base with zero subobject offset.
   */
  void AddBase_RObject(
    scfa::RType* const typeInfo
  )
  {
    static scfa::RType* rObjectType = nullptr;
    if (rObjectType == nullptr) {
      rObjectType = scfa::LookupRType(typeid(scfa::RObject));
    }

    scfa::AddReflectedBaseType(typeInfo, rObjectType);
  }

  struct CScriptObjectTypeInfoBootstrap
  {
    CScriptObjectTypeInfoBootstrap()
    {
      moho::register_CScriptObjectTypeInfo();
    }
  };

  CScriptObjectTypeInfoBootstrap gCScriptObjectTypeInfoBootstrap{};
} // namespace

namespace moho
{
  CScriptObjectTypeInfo::CScriptObjectTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CScriptObject), this);
  }

  CScriptObjectTypeInfo::~CScriptObjectTypeInfo() = default;

  const char* CScriptObjectTypeInfo::GetName() const
  {
    return "CScriptObject";
  }

  void CScriptObjectTypeInfo::Init()
  {
    size_ = sizeof(CScriptObject);
    AddBase_RObject(this);
    scfa::RType::Init();
    Finish();
  }

  void register_CScriptObjectTypeInfo()
  {
    (void)ScriptObjectTypeInfoSingleton();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CScriptObjectTypeInfo_f1a664,
  moho::register_CScriptObjectTypeInfo
)
