// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiBuilderTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiBuilder.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] IAiBuilderTypeInfo* AcquireIAiBuilderTypeInfo()
  {
    static IAiBuilderTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

/**
 * Preregisters `IAiBuilder` RTTI so lookup resolves to this type helper.
 */
IAiBuilderTypeInfo::IAiBuilderTypeInfo()
{
  scfa::PreRegisterRType(typeid(IAiBuilder), this);
}

IAiBuilderTypeInfo::~IAiBuilderTypeInfo() = default;

const char* IAiBuilderTypeInfo::GetName() const
{
  return "IAiBuilder";
}

void IAiBuilderTypeInfo::Init()
{
  size_ = sizeof(IAiBuilder);
  scfa::RType::Init();
  Finish();
}

/**
 * Constructs startup-owned `IAiBuilderTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_IAiBuilderTypeInfo()
{
  (void)AcquireIAiBuilderTypeInfo();
}

namespace
{
  struct IAiBuilderTypeInfoBootstrap
  {
    IAiBuilderTypeInfoBootstrap()
    {
      (void)moho::register_IAiBuilderTypeInfo();
    }
  };

  [[maybe_unused]] IAiBuilderTypeInfoBootstrap gIAiBuilderTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IAiBuilderTypeInfo_d780e1,
  moho::register_IAiBuilderTypeInfo
)
