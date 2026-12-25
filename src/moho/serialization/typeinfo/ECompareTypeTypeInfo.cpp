// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/typeinfo/ECompareTypeTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gECompareTypeTypeInfoPreregistered = false;

  [[nodiscard]] moho::ECompareTypeTypeInfo* AcquireECompareTypeTypeInfo()
  {
    static moho::ECompareTypeTypeInfo sInstance;
    return &sInstance;
  }

  struct ECompareTypeTypeInfoBootstrap
  {
    ECompareTypeTypeInfoBootstrap()
    {
      (void)moho::register_ECompareTypeTypeInfoStartup();
    }
  };

  [[maybe_unused]] ECompareTypeTypeInfoBootstrap gECompareTypeTypeInfoBootstrap;
} // namespace

namespace moho
{
  ECompareTypeTypeInfo::~ECompareTypeTypeInfo() = default;

  const char* ECompareTypeTypeInfo::GetName() const
  {
    return "ECompareType";
  }

  void ECompareTypeTypeInfo::Init()
  {
    size_ = sizeof(ECompareType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void ECompareTypeTypeInfo::AddEnums()
  {
    mPrefix = "COMPARE_";
    AddEnum(StripPrefix("COMPARE_Closest"), std::to_underlying(COMPARE_Closest));
    AddEnum(StripPrefix("COMPARE_Furthest"), std::to_underlying(COMPARE_Furthest));
    AddEnum(StripPrefix("COMPARE_HighestValue"), std::to_underlying(COMPARE_HighestValue));
    AddEnum(StripPrefix("COMPARE_LeastDefended"), std::to_underlying(COMPARE_LeastDefended));
  }

  /**
   * Constructs startup-owned `ECompareTypeTypeInfo` storage and preregisters RTTI.
   */
  scfa::REnumType* preregister_ECompareTypeTypeInfo()
  {
    auto* const typeInfo = AcquireECompareTypeTypeInfo();
    if (!gECompareTypeTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(ECompareType), typeInfo);
      gECompareTypeTypeInfoPreregistered = true;
    }

    return typeInfo;
  }

  /**
   * Runs preregistration for `ECompareTypeTypeInfo`.
   */
  void register_ECompareTypeTypeInfoStartup()
  {
    (void)preregister_ECompareTypeTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ECompareTypeTypeInfoStartup_358c70,
  moho::register_ECompareTypeTypeInfoStartup
)

SCFA_PREREGISTER_INIT(
  preregister_ECompareTypeTypeInfo_358c70,
  moho::preregister_ECompareTypeTypeInfo
)
