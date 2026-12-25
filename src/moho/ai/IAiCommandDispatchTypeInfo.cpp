// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiCommandDispatchTypeInfo.h"

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiCommandDispatch.h"
#include "moho/misc/Stats.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] IAiCommandDispatchTypeInfo* AcquireIAiCommandDispatchTypeInfo()
  {
    static IAiCommandDispatchTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs the startup-owned `IAiCommandDispatchTypeInfo` object and
   * preregisters RTTI for `IAiCommandDispatch`.
   */
  [[nodiscard]] scfa::RType* construct_IAiCommandDispatchTypeInfo()
  {
    IAiCommandDispatchTypeInfo* const typeInfo = AcquireIAiCommandDispatchTypeInfo();
    scfa::PreRegisterRType(typeid(IAiCommandDispatch), typeInfo);
    return typeInfo;
  }

} // namespace

IAiCommandDispatchTypeInfo::~IAiCommandDispatchTypeInfo() = default;

const char* IAiCommandDispatchTypeInfo::GetName() const
{
  return "IAiCommandDispatch";
}

void IAiCommandDispatchTypeInfo::Init()
{
  size_ = sizeof(IAiCommandDispatch);
  scfa::RType::Init();
  Finish();
}

/**
 * Constructs/preregisters startup RTTI storage for `IAiCommandDispatch`.
 */
void moho::register_IAiCommandDispatchTypeInfo()
{
  (void)construct_IAiCommandDispatchTypeInfo();
}

namespace
{
  struct IAiCommandDispatchTypeInfoBootstrap
  {
    IAiCommandDispatchTypeInfoBootstrap()
    {
      moho::register_IAiCommandDispatchTypeInfo();
    }
  };

  [[maybe_unused]] IAiCommandDispatchTypeInfoBootstrap gIAiCommandDispatchTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IAiCommandDispatchTypeInfo_a4e299,
  moho::register_IAiCommandDispatchTypeInfo
)

SCFA_PREREGISTER_INIT(
  construct_IAiCommandDispatchTypeInfo_a4e299,
  construct_IAiCommandDispatchTypeInfo
)
