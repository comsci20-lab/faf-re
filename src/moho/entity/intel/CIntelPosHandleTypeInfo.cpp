// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/intel/CIntelPosHandleTypeInfo.h"

#include <typeinfo>

#include "moho/entity/intel/CIntelPosHandle.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CIntelPosHandleTypeInfo& GetCIntelPosHandleTypeInfo()
  {
    static moho::CIntelPosHandleTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  CIntelPosHandleTypeInfo::CIntelPosHandleTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CIntelPosHandle), this);
  }

  CIntelPosHandleTypeInfo::~CIntelPosHandleTypeInfo() = default;

  const char* CIntelPosHandleTypeInfo::GetName() const
  {
    return "CIntelPosHandle";
  }

  void CIntelPosHandleTypeInfo::Init()
  {
    size_ = sizeof(CIntelPosHandle);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Builds the startup `CIntelPosHandleTypeInfo` object.
   */
  void register_CIntelPosHandleTypeInfo()
  {
    (void)GetCIntelPosHandleTypeInfo();
  }
} // namespace moho

namespace
{
  struct CIntelPosHandleTypeInfoBootstrap
  {
    CIntelPosHandleTypeInfoBootstrap()
    {
      moho::register_CIntelPosHandleTypeInfo();
    }
  };

  [[maybe_unused]] CIntelPosHandleTypeInfoBootstrap gCIntelPosHandleTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CIntelPosHandleTypeInfo_d34bd8,
  moho::register_CIntelPosHandleTypeInfo
)
