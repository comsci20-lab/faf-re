// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/EUIStateTypeInfo.h"

#include <utility>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ui/UiRuntimeTypes.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  /**
   * Preregisters the reflected `EUIState` enum metadata.
   */
  EUIStateTypeInfo::EUIStateTypeInfo()
  {
    scfa::PreRegisterRType(typeid(EUIState), this);
  }

  EUIStateTypeInfo::~EUIStateTypeInfo() = default;

  const char* EUIStateTypeInfo::GetName() const
  {
    return "EUIState";
  }

  void EUIStateTypeInfo::Init()
  {
    size_ = sizeof(EUIState);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EUIStateTypeInfo::AddEnums()
  {
    mPrefix = "UIS_";

    AddEnum(StripPrefix("UIS_none"), std::to_underlying(UIS_none));
    AddEnum(StripPrefix("UIS_splash"), std::to_underlying(UIS_splash));
    AddEnum(StripPrefix("UIS_frontend"), std::to_underlying(UIS_frontend));
    AddEnum(StripPrefix("UIS_game"), std::to_underlying(UIS_game));
    AddEnum(StripPrefix("UIS_lobby"), std::to_underlying(UIS_lobby));
  }

  /**
   * Constructs the type info. Nothing built this object before, so PreRegisterRType never ran for the enum and every
   * scfa::LookupRType(typeid(EUIState)) threw - which is where cfunc_GetCurrentUIState died during OPTIONS_Apply.
   */
  void register_EUIStateTypeInfoStartup()
  {
    static EUIStateTypeInfo sInstance;
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EUIStateTypeInfoStartup_083cba0,
  moho::register_EUIStateTypeInfoStartup
)
