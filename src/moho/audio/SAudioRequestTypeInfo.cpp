// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/SAudioRequestTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/audio/SAudioRequest.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::SAudioRequestTypeInfo;

  [[nodiscard]] TypeInfo& GetSAudioRequestTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  SAudioRequestTypeInfo::SAudioRequestTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SAudioRequest), this);
  }

  SAudioRequestTypeInfo::~SAudioRequestTypeInfo() = default;

  const char* SAudioRequestTypeInfo::GetName() const
  {
    return "SAudioRequest";
  }

  void SAudioRequestTypeInfo::Init()
  {
    size_ = sizeof(SAudioRequest);
    scfa::RType::Init();
    Finish();
  }

  void register_SAudioRequestTypeInfo()
  {
    (void)GetSAudioRequestTypeInfo();
  }
} // namespace moho

namespace
{
  struct SAudioRequestTypeInfoBootstrap
  {
    SAudioRequestTypeInfoBootstrap()
    {
      (void)moho::register_SAudioRequestTypeInfo();
    }
  };

  [[maybe_unused]] SAudioRequestTypeInfoBootstrap gSAudioRequestTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SAudioRequestTypeInfo_9a8385,
  moho::register_SAudioRequestTypeInfo
)
