// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/CSimSoundManagerTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/audio/AudioReflectionHelpers.h"
#include "moho/audio/CSimSoundManager.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CSimSoundManagerTypeInfo;

  [[nodiscard]] TypeInfo& GetCSimSoundManagerTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  CSimSoundManagerTypeInfo::CSimSoundManagerTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CSimSoundManager), this);
  }

  CSimSoundManagerTypeInfo::~CSimSoundManagerTypeInfo() = default;

  const char* CSimSoundManagerTypeInfo::GetName() const
  {
    return "CSimSoundManager";
  }

  void CSimSoundManagerTypeInfo::Init()
  {
    size_ = sizeof(CSimSoundManager);
    scfa::RType::Init();
    AddBase_ISoundManager(this);
    Finish();
  }

  void CSimSoundManagerTypeInfo::AddBase_ISoundManager(
    scfa::RType* const typeInfo
  )
  {
    audio_reflection::AddBase(typeInfo, audio_reflection::ResolveISoundManagerType());
  }

  /**
   * Forces CSimSoundManagerTypeInfo startup construction and installs process-exit
   * cleanup.
   */
  void register_CSimSoundManagerTypeInfo()
  {
    (void)GetCSimSoundManagerTypeInfo();
  }
} // namespace moho

namespace
{
  struct CSimSoundManagerTypeInfoBootstrap
  {
    CSimSoundManagerTypeInfoBootstrap()
    {
      (void)moho::register_CSimSoundManagerTypeInfo();
    }
  };

  [[maybe_unused]] CSimSoundManagerTypeInfoBootstrap gCSimSoundManagerTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CSimSoundManagerTypeInfo_5f9bc5,
  moho::register_CSimSoundManagerTypeInfo
)
