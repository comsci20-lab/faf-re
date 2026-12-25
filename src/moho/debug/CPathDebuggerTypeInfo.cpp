// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/debug/CPathDebuggerTypeInfo.h"

#include <typeinfo>

#include "moho/debug/CPathDebugger.h"
#include "moho/debug/RDebugOverlayReflectionHelpers.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  CPathDebuggerTypeInfo::~CPathDebuggerTypeInfo() = default;

  const char* CPathDebuggerTypeInfo::GetName() const
  {
    return "CPathDebugger";
  }

  void CPathDebuggerTypeInfo::Init()
  {
    size_ = sizeof(CPathDebugger);
    AddBase_CScriptObject(this);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs/preregisters RTTI metadata for `moho::CPathDebugger`.
   */
  [[nodiscard]] scfa::RType* preregister_CPathDebuggerTypeInfo()
  {
    static CPathDebuggerTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(CPathDebugger), &typeInfo);
    return &typeInfo;
  }

  void CPathDebuggerTypeInfo::AddBase_CScriptObject(
    scfa::RType* const typeInfo
  )
  {
    debug_reflection::AddBaseCScriptObject(typeInfo);
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CPathDebuggerTypeInfo_7700d8,
  moho::preregister_CPathDebuggerTypeInfo
)
