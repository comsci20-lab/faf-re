// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/EMauiKeyCodeTypeInfo.h"

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  /**
   * Preregisters the reflected `EMauiKeyCode` enum metadata.
   */
  EMauiKeyCodeTypeInfo::EMauiKeyCodeTypeInfo()
  {
    scfa::PreRegisterRType(typeid(EMauiKeyCode), this);
  }

  EMauiKeyCodeTypeInfo::~EMauiKeyCodeTypeInfo() = default;

  const char* EMauiKeyCodeTypeInfo::GetName() const
  {
    return "EMauiKeyCode";
  }

  void EMauiKeyCodeTypeInfo::Init()
  {
    size_ = sizeof(EMauiKeyCode);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EMauiKeyCodeTypeInfo::AddEnums()
  {
    mPrefix = "MKEY_";

#define MOHO_REGISTER_EMAUI_KEYCODE(name, value) AddEnum(StripPrefix(#name), static_cast<std::int32_t>(name));
    MOHO_EMAUI_KEYCODE_LIST(MOHO_REGISTER_EMAUI_KEYCODE)
#undef MOHO_REGISTER_EMAUI_KEYCODE
  }
} // namespace moho

namespace
{
  /**
   * Constructs the static `EMauiKeyCode` enum descriptor. Same shape as the event-type and scroll-axis descriptors: the
   * constructor pre-registers the RTTI mapping.
   */
  scfa::REnumType* construct_EMauiKeyCodeTypeInfo()
  {
    static moho::EMauiKeyCodeTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs the `EMauiKeyCode` enum type-info object.
   */
  void register_EMauiKeyCodeTypeInfo()
  {
    (void)construct_EMauiKeyCodeTypeInfo();
  }

  struct EMauiKeyCodeTypeInfoBootstrap
  {
    EMauiKeyCodeTypeInfoBootstrap()
    {
      register_EMauiKeyCodeTypeInfo();
    }
  };

  EMauiKeyCodeTypeInfoBootstrap gEMauiKeyCodeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: the descriptor has to exist before anything calls
// scfa::LookupRType on it. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EMauiKeyCodeTypeInfo_0079cc,
  register_EMauiKeyCodeTypeInfo
)
