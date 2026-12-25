// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/SBlackListInfoTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/serialization/SBlackListInfo.h"

namespace
{
  using TypeInfo = moho::SBlackListInfoTypeInfo;

  [[nodiscard]] TypeInfo& AcquireSBlackListInfoTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  /**
   * Forces `SBlackListInfoTypeInfo` construction.
   */
  void register_SBlackListInfoTypeInfo()
  {
    (void)AcquireSBlackListInfoTypeInfo();
  }

  struct SBlackListInfoTypeInfoBootstrap
  {
    SBlackListInfoTypeInfoBootstrap()
    {
      register_SBlackListInfoTypeInfo();
    }
  };

  SBlackListInfoTypeInfoBootstrap gSBlackListInfoTypeInfoBootstrap;
} // namespace

namespace moho
{
  SBlackListInfoTypeInfo::SBlackListInfoTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SBlackListInfo), this);
  }

  SBlackListInfoTypeInfo::~SBlackListInfoTypeInfo() = default;

  const char* SBlackListInfoTypeInfo::GetName() const
  {
    return "SBlackListInfo";
  }

  void SBlackListInfoTypeInfo::Init()
  {
    size_ = sizeof(SBlackListInfo);
    scfa::RType::Init();
    Finish();
  }

} // namespace moho
