// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/command/CCommandDbTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/command/CCommandDb.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CCommandDBTypeInfo& GetCCommandDBTypeInfo() noexcept
  {
    static moho::CCommandDBTypeInfo sInstance;
    return sInstance;
  }

} // namespace

namespace moho
{
  CCommandDBTypeInfo::CCommandDBTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CCommandDB), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `CCommandDBTypeInfo`
   * instance while preserving outer storage ownership.
   */
  void DestroyCCommandDbTypeInfoBody(
    CCommandDBTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  CCommandDBTypeInfo::~CCommandDBTypeInfo()
  {
    DestroyCCommandDbTypeInfoBody(this);
  }

  const char* CCommandDBTypeInfo::GetName() const
  {
    return "CCommandDB";
  }

  void CCommandDBTypeInfo::Init()
  {
    size_ = sizeof(CCommandDB);
    scfa::RType::Init();
    Finish();
  }

  void register_CCommandDBTypeInfo()
  {
    (void)GetCCommandDBTypeInfo();
  }
} // namespace moho

namespace
{
  struct CCommandDBTypeInfoBootstrap
  {
    CCommandDBTypeInfoBootstrap()
    {
      moho::register_CCommandDBTypeInfo();
    }
  };

  CCommandDBTypeInfoBootstrap gCCommandDBTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CCommandDBTypeInfo_4c172b,
  moho::register_CCommandDBTypeInfo
)
