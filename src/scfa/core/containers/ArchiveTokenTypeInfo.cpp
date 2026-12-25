// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/containers/ArchiveTokenTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{

  [[nodiscard]] scfa::ArchiveTokenTypeInfo* AcquireArchiveTokenTypeInfo()
  {
    static scfa::ArchiveTokenTypeInfo sInstance;
    return &sInstance;
  }

  struct ArchiveTokenTypeInfoBootstrap
  {
    ArchiveTokenTypeInfoBootstrap()
    {
      (void)scfa::register_ArchiveTokenTypeInfoStartup();
    }
  };

  [[maybe_unused]] ArchiveTokenTypeInfoBootstrap gArchiveTokenTypeInfoBootstrap;
} // namespace

namespace scfa
{
  ArchiveTokenTypeInfo::ArchiveTokenTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(ArchiveToken), this);
  }

  ArchiveTokenTypeInfo::~ArchiveTokenTypeInfo() = default;

  const char* ArchiveTokenTypeInfo::GetName() const
  {
    return "ArchiveToken";
  }

  void ArchiveTokenTypeInfo::Init()
  {
    size_ = sizeof(ArchiveToken);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void ArchiveTokenTypeInfo::AddEnums()
  {
    AddEnum(StripPrefix("OBJECT_TERMINATOR"), std::to_underlying(ArchiveToken::ObjectTerminator));
    AddEnum(StripPrefix("NEW_OBJECT_TOKEN"), std::to_underlying(ArchiveToken::NewObjectToken));
    AddEnum(StripPrefix("NULL_POINTER_TOKEN"), std::to_underlying(ArchiveToken::NullPointerToken));
    AddEnum(StripPrefix("EXISTING_POINTER_TOKEN"), std::to_underlying(ArchiveToken::ExistingPointerToken));
    AddEnum(StripPrefix("OBJECT_START"), std::to_underlying(ArchiveToken::ObjectStart));
  }

  void register_ArchiveTokenTypeInfoStartup()
  {
    (void)AcquireArchiveTokenTypeInfo();
  }
} // namespace scfa

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ArchiveTokenTypeInfoStartup_20b238,
  scfa::register_ArchiveTokenTypeInfoStartup
)
