// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/CSndVarTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/audio/CSndVar.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CSndVarTypeInfo;

  [[nodiscard]] TypeInfo& GetCSndVarTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  CSndVarTypeInfo::CSndVarTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CSndVar), this);
  }

  CSndVarTypeInfo::~CSndVarTypeInfo() = default;

  const char* CSndVarTypeInfo::GetName() const
  {
    return "CSndVar";
  }

  void CSndVarTypeInfo::Init()
  {
    size_ = sizeof(CSndVar);
    scfa::RType::Init();
    Finish();
  }

  void register_CSndVarTypeInfo()
  {
    (void)GetCSndVarTypeInfo();
  }
} // namespace moho

namespace
{
  struct CSndVarTypeInfoBootstrap
  {
    CSndVarTypeInfoBootstrap()
    {
      (void)moho::register_CSndVarTypeInfo();
    }
  };

  [[maybe_unused]] CSndVarTypeInfoBootstrap gCSndVarTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CSndVarTypeInfo_c4ba99,
  moho::register_CSndVarTypeInfo
)
