// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/EUnitCommandQueueStatusTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using EUnitCommandQueueStatusTypeInfo = moho::EUnitCommandQueueStatusTypeInfo;

  [[nodiscard]] EUnitCommandQueueStatusTypeInfo& GetEUnitCommandQueueStatusTypeInfo() noexcept
  {
    static EUnitCommandQueueStatusTypeInfo sInstance;
    return sInstance;
  }

} // namespace

namespace moho
{
  /**
   * Constructs the descriptor and preregisters it for `EUnitCommandQueueStatus`
   * RTTI lookup.
   */
  EUnitCommandQueueStatusTypeInfo::EUnitCommandQueueStatusTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EUnitCommandQueueStatus), this);
  }

  /**
   * The scalar-deleting wrapper is ordinary C++ `delete` semantics (`~EUnitCommandQueueStatusTypeInfo(); if (deleteFlag
   * & 1) operator delete(this);`), not modeled as a separate function.
   */
  EUnitCommandQueueStatusTypeInfo::~EUnitCommandQueueStatusTypeInfo() = default;

  const char* EUnitCommandQueueStatusTypeInfo::GetName() const
  {
    return "EUnitCommandQueueStatus";
  }

  void EUnitCommandQueueStatusTypeInfo::Init()
  {
    size_ = sizeof(EUnitCommandQueueStatus);
    scfa::RType::Init();
    Finish();
  }

  void register_EUnitCommandQueueStatusTypeInfo()
  {
    (void)GetEUnitCommandQueueStatusTypeInfo();
  }
} // namespace moho

namespace
{
  struct EUnitCommandQueueStatusTypeInfoBootstrap
  {
    EUnitCommandQueueStatusTypeInfoBootstrap()
    {
      moho::register_EUnitCommandQueueStatusTypeInfo();
    }
  };

  EUnitCommandQueueStatusTypeInfoBootstrap gEUnitCommandQueueStatusTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EUnitCommandQueueStatusTypeInfo_05b250,
  moho::register_EUnitCommandQueueStatusTypeInfo
)
