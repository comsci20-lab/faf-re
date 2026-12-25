// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/CSndParamsTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/audio/CSndParams.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CSndParamsTypeInfo;

  [[nodiscard]] TypeInfo& GetCSndParamsTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  CSndParamsTypeInfo::CSndParamsTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CSndParams), this);
  }

  CSndParamsTypeInfo::~CSndParamsTypeInfo() = default;

  const char* CSndParamsTypeInfo::GetName() const
  {
    return "CSndParams";
  }

  void CSndParamsTypeInfo::Init()
  {
    size_ = sizeof(CSndParams);
    scfa::RType::Init();
    Finish();
  }

  void register_CSndParamsTypeInfo()
  {
    (void)GetCSndParamsTypeInfo();
  }
} // namespace moho

namespace
{
  struct CSndParamsTypeInfoBootstrap
  {
    CSndParamsTypeInfoBootstrap()
    {
      moho::register_CSndParamsTypeInfo();
    }
  };

  [[maybe_unused]] CSndParamsTypeInfoBootstrap gCSndParamsTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CSndParamsTypeInfo_137580,
  moho::register_CSndParamsTypeInfo
)
