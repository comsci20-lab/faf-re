// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/EMauiScrollAxisTypeInfo.h"

#include <utility>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  EMauiScrollAxisTypeInfo::EMauiScrollAxisTypeInfo()
  {
    scfa::PreRegisterRType(typeid(EMauiScrollAxis), this);
  }

  EMauiScrollAxisTypeInfo::~EMauiScrollAxisTypeInfo() = default;

  const char* EMauiScrollAxisTypeInfo::GetName() const
  {
    return "EMauiScrollAxis";
  }

  void EMauiScrollAxisTypeInfo::Init()
  {
    size_ = sizeof(EMauiScrollAxis);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EMauiScrollAxisTypeInfo::AddEnums()
  {
    mPrefix = "MSA_";

    AddEnum(StripPrefix("MSA_Vert"), std::to_underlying(MSA_Vert));
    AddEnum(StripPrefix("MSA_Horz"), std::to_underlying(MSA_Horz));
  }
} // namespace moho

namespace
{
  /**
   * Constructs the static `EMauiScrollAxis` enum descriptor. The constructor pre-registers the RTTI mapping itself, so
   * constructing it here is the whole registration.
   */
  scfa::REnumType* construct_EMauiScrollAxisTypeInfo()
  {
    static moho::EMauiScrollAxisTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs the `EMauiScrollAxis` enum type-info object.
   */
  void register_EMauiScrollAxisTypeInfo()
  {
    (void)construct_EMauiScrollAxisTypeInfo();
  }

  struct EMauiScrollAxisTypeInfoBootstrap
  {
    EMauiScrollAxisTypeInfoBootstrap()
    {
      register_EMauiScrollAxisTypeInfo();
    }
  };

  EMauiScrollAxisTypeInfoBootstrap gEMauiScrollAxisTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: the descriptor has to exist before anything calls
// scfa::LookupRType on it. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EMauiScrollAxisTypeInfo_007865,
  register_EMauiScrollAxisTypeInfo
)
