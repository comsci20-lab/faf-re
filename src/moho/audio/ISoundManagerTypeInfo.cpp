// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/ISoundManagerTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/audio/ISoundManager.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::ISoundManagerTypeInfo;

  [[nodiscard]] TypeInfo& GetISoundManagerTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  ISoundManagerTypeInfo::ISoundManagerTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(ISoundManager), this);
  }

  ISoundManagerTypeInfo::~ISoundManagerTypeInfo() = default;

  const char* ISoundManagerTypeInfo::GetName() const
  {
    return "ISoundManager";
  }

  void ISoundManagerTypeInfo::Init()
  {
    size_ = sizeof(ISoundManager);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Forces ISoundManagerTypeInfo startup construction and installs process-exit
   * cleanup.
   */
  void register_ISoundManagerTypeInfo()
  {
    (void)GetISoundManagerTypeInfo();
  }
} // namespace moho

namespace
{
  struct ISoundManagerTypeInfoBootstrap
  {
    ISoundManagerTypeInfoBootstrap()
    {
      (void)moho::register_ISoundManagerTypeInfo();
    }
  };

  [[maybe_unused]] ISoundManagerTypeInfoBootstrap gISoundManagerTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ISoundManagerTypeInfo_7eadb0,
  moho::register_ISoundManagerTypeInfo
)
