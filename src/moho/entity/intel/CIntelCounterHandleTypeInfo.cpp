// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/intel/CIntelCounterHandleTypeInfo.h"

#include <typeinfo>

#include "moho/entity/intel/CIntelCounterHandle.h"
#include "moho/entity/intel/CIntelPosHandle.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  CIntelCounterHandleTypeInfo::~CIntelCounterHandleTypeInfo() = default;

  const char* CIntelCounterHandleTypeInfo::GetName() const
  {
    return "CIntelCounterHandle";
  }

  void CIntelCounterHandleTypeInfo::Init()
  {
    size_ = sizeof(CIntelCounterHandle);
    scfa::RType::Init();
    AddBase_CIntelPosHandle(this);
    Finish();
  }

  /**
   * Constructs/preregisters RTTI metadata for `moho::CIntelCounterHandle`.
   */
  [[nodiscard]] scfa::RType* preregister_CIntelCounterHandleTypeInfo()
  {
    static CIntelCounterHandleTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(CIntelCounterHandle), &typeInfo);
    return &typeInfo;
  }

  void CIntelCounterHandleTypeInfo::AddBase_CIntelPosHandle(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBaseType(typeInfo, CIntelPosHandle::StaticGetClass());
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CIntelCounterHandleTypeInfo_03281c,
  moho::preregister_CIntelCounterHandleTypeInfo
)
