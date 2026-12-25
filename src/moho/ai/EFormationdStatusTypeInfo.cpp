// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/EFormationdStatusTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::EFormationdStatusTypeInfo& AcquireEFormationdStatusTypeInfo()
  {
    static moho::EFormationdStatusTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  /**
   * Constructs the process-wide `EFormationdStatusTypeInfo` singleton, whose
   * constructor pre-registers `typeid(EFormationdStatus)`.
   */
  void register_EFormationdStatusTypeInfo()
  {
    (void)AcquireEFormationdStatusTypeInfo();
  }

  /**
   * Preregisters the enum type descriptor for `EFormationdStatus` with the reflection registry.
   */
  EFormationdStatusTypeInfo::EFormationdStatusTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EFormationdStatus), this);
  }

  EFormationdStatusTypeInfo::~EFormationdStatusTypeInfo() = default;

  const char* EFormationdStatusTypeInfo::GetName() const
  {
    return "EFormationdStatus";
  }

  void EFormationdStatusTypeInfo::Init()
  {
    size_ = sizeof(EFormationdStatus);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EFormationdStatusTypeInfo::AddEnums()
  {
    mPrefix = "FORMATIONSTATUS_";

    AddEnum(StripPrefix("FORMATIONSTATUS_FormationUpdated"), std::to_underlying(FORMATIONSTATUS_FormationUpdated));
    AddEnum(StripPrefix("FORMATIONSTATUS_FormationAtGoal"), std::to_underlying(FORMATIONSTATUS_FormationAtGoal));
  }
} // namespace moho

// Phase-1 pre-registration: run this descriptor registration ahead of every
// consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EFormationdStatusTypeInfo,
  moho::register_EFormationdStatusTypeInfo
)
