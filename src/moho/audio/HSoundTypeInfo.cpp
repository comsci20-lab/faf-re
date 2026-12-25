// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/HSoundTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/audio/AudioReflectionHelpers.h"
#include "moho/audio/HSound.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::HSoundTypeInfo;

  [[nodiscard]] TypeInfo& GetHSoundTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  HSoundTypeInfo::HSoundTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(HSound), this);
  }

  HSoundTypeInfo::~HSoundTypeInfo() = default;

  const char* HSoundTypeInfo::GetName() const
  {
    return "HSound";
  }

  void HSoundTypeInfo::Init()
  {
    size_ = sizeof(HSound);
    AddBase_CScriptEvent(this);
    scfa::RType::Init();
    Finish();
  }

  void HSoundTypeInfo::AddBase_CScriptEvent(
    scfa::RType* const typeInfo
  )
  {
    audio_reflection::AddBase(typeInfo, audio_reflection::ResolveCScriptEventType());
  }

  void register_HSoundTypeInfo()
  {
    (void)GetHSoundTypeInfo();
  }
} // namespace moho

namespace
{
  struct HSoundTypeInfoBootstrap
  {
    HSoundTypeInfoBootstrap()
    {
      (void)moho::register_HSoundTypeInfo();
    }
  };

  [[maybe_unused]] HSoundTypeInfoBootstrap gHSoundTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_HSoundTypeInfo_6cd9a3,
  moho::register_HSoundTypeInfo
)
