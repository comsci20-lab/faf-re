// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAiNavigatorAirTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/CAiNavigatorAir.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] CAiNavigatorAirTypeInfo* AcquireCAiNavigatorAirTypeInfo()
  {
    static CAiNavigatorAirTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Adds the reflected `CAiNavigatorImpl` base entry to the air navigator RTTI
   * node.
   */
  void AddCAiNavigatorImplBase(
    scfa::RType& typeInfo
  )
  {
    scfa::AddReflectedBase<CAiNavigatorImpl>(&typeInfo);
  }

} // namespace

/**
 * Preregisters `CAiNavigatorAir` RTTI so lookup resolves to this type helper.
 */
CAiNavigatorAirTypeInfo::CAiNavigatorAirTypeInfo()
{
  scfa::PreRegisterRType(typeid(CAiNavigatorAir), this);
}

CAiNavigatorAirTypeInfo::~CAiNavigatorAirTypeInfo() = default;

const char* CAiNavigatorAirTypeInfo::GetName() const
{
  return "CAiNavigatorAir";
}

void CAiNavigatorAirTypeInfo::Init()
{
  size_ = sizeof(CAiNavigatorAir);
  scfa::RType::Init();

  AddCAiNavigatorImplBase(*this);

  Finish();
}

/**
 * Constructs startup-owned `CAiNavigatorAirTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_CAiNavigatorAirTypeInfo()
{
  (void)AcquireCAiNavigatorAirTypeInfo();
}

namespace
{
  struct CAiNavigatorAirTypeInfoBootstrap
  {
    CAiNavigatorAirTypeInfoBootstrap()
    {
      (void)moho::register_CAiNavigatorAirTypeInfo();
    }
  };

  [[maybe_unused]] CAiNavigatorAirTypeInfoBootstrap gCAiNavigatorAirTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CAiNavigatorAirTypeInfo_6780b5,
  moho::register_CAiNavigatorAirTypeInfo
)
