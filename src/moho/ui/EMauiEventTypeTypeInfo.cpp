// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/EMauiEventTypeTypeInfo.h"

#include <utility>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"
#include "moho/ui/UiRuntimeTypes.h"

namespace moho
{
  /**
   * Preregisters the reflected `EMauiEventType` enum metadata.
   */
  EMauiEventTypeTypeInfo::EMauiEventTypeTypeInfo()
  {
    scfa::PreRegisterRType(typeid(EMauiEventType), this);
  }

  EMauiEventTypeTypeInfo::~EMauiEventTypeTypeInfo() = default;

  const char* EMauiEventTypeTypeInfo::GetName() const
  {
    return "EMauiEventType";
  }

  void EMauiEventTypeTypeInfo::Init()
  {
    size_ = sizeof(EMauiEventType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EMauiEventTypeTypeInfo::AddEnums()
  {
    mPrefix = "MET_";

    AddEnum(StripPrefix("MET_MouseMotion"), std::to_underlying(MET_MouseMotion));
    AddEnum(StripPrefix("MET_MouseEnter"), std::to_underlying(MET_MouseEnter));
    AddEnum(StripPrefix("MET_MouseHover"), std::to_underlying(MET_MouseHover));
    AddEnum(StripPrefix("MET_MouseExit"), std::to_underlying(MET_MouseExit));
    AddEnum(StripPrefix("MET_ButtonPress"), std::to_underlying(MET_ButtonPress));
    AddEnum(StripPrefix("MET_ButtonDClick"), std::to_underlying(MET_ButtonDClick));
    AddEnum(StripPrefix("MET_ButtonRelease"), std::to_underlying(MET_ButtonRelease));
    AddEnum(StripPrefix("MET_WheelRotation"), std::to_underlying(MET_WheelRotation));
    AddEnum(StripPrefix("MET_KeyDown"), std::to_underlying(MET_KeyDown));
    AddEnum(StripPrefix("MET_KeyUp"), std::to_underlying(MET_KeyUp));
    AddEnum(StripPrefix("MET_Char"), std::to_underlying(MET_Char));
  }
} // namespace moho

namespace
{
  /**
   * Constructs the static `EMauiEventType` enum descriptor. The constructor pre-registers the RTTI mapping itself, so
   * constructing it here is the whole registration.
   */
  scfa::REnumType* construct_EMauiEventTypeTypeInfo()
  {
    static moho::EMauiEventTypeTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs the `EMauiEventType` enum type-info object.
   */
  void register_EMauiEventTypeTypeInfo()
  {
    (void)construct_EMauiEventTypeTypeInfo();
  }

  struct EMauiEventTypeTypeInfoBootstrap
  {
    EMauiEventTypeTypeInfoBootstrap()
    {
      register_EMauiEventTypeTypeInfo();
    }
  };

  EMauiEventTypeTypeInfoBootstrap gEMauiEventTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: the descriptor has to exist before anything calls
// scfa::LookupRType on it. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EMauiEventTypeTypeInfo_00795a,
  register_EMauiEventTypeTypeInfo
)
