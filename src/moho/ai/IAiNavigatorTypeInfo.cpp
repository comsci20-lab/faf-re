// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/Broadcaster.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/IAiNavigatorTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiNavigator.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] IAiNavigatorTypeInfo* AcquireIAiNavigatorTypeInfo()
  {
    static IAiNavigatorTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

/**
 * Preregisters `IAiNavigator` RTTI so lookup resolves to this type helper.
 */
IAiNavigatorTypeInfo::IAiNavigatorTypeInfo()
{
  scfa::PreRegisterRType(typeid(IAiNavigator), this);
}

IAiNavigatorTypeInfo::~IAiNavigatorTypeInfo() = default;

const char* IAiNavigatorTypeInfo::GetName() const
{
  return "IAiNavigator";
}

/**
 * Registers the navigator-event broadcaster as a reflected base at its subobject offset.
 */
void IAiNavigatorTypeInfo::AddBase_Broadcaster_EAiNavigatorEvent(
  scfa::RType* const typeInfo
)
{
  static scfa::RType* sBroadcasterType = nullptr;
  if (!sBroadcasterType) {
    sBroadcasterType = scfa::LookupRType(typeid(Broadcaster<EAiNavigatorEvent>));
  }
  scfa::AddBaseIfPresent(
    typeInfo, sBroadcasterType, scfa::BaseSubobjectOffset<IAiNavigator, Broadcaster<EAiNavigatorEvent>>()
  );
}

void IAiNavigatorTypeInfo::Init()
{
  size_ = sizeof(moho::IAiNavigator);
  scfa::RType::Init();
  AddBase_Broadcaster_EAiNavigatorEvent(this);
  Finish();
}

/**
 * Constructs startup-owned `IAiNavigatorTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_IAiNavigatorTypeInfo()
{
  (void)AcquireIAiNavigatorTypeInfo();
}

namespace
{
  struct IAiNavigatorTypeInfoBootstrap
  {
    IAiNavigatorTypeInfoBootstrap()
    {
      (void)moho::register_IAiNavigatorTypeInfo();
    }
  };

  [[maybe_unused]] IAiNavigatorTypeInfoBootstrap gIAiNavigatorTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IAiNavigatorTypeInfo_2d060b,
  moho::register_IAiNavigatorTypeInfo
)
