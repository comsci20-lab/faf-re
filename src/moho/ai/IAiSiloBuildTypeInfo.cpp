// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiSiloBuildTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiSiloBuild.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] IAiSiloBuildTypeInfo* AcquireIAiSiloBuildTypeInfo()
  {
    static IAiSiloBuildTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs and preregisters the static `IAiSiloBuildTypeInfo` instance.
   */
  [[nodiscard]] scfa::RType* preregister_IAiSiloBuildTypeInfo()
  {
    IAiSiloBuildTypeInfo* const typeInfo = AcquireIAiSiloBuildTypeInfo();
    scfa::PreRegisterRType(typeid(IAiSiloBuild), typeInfo);
    return typeInfo;
  }
} // namespace

IAiSiloBuildTypeInfo::~IAiSiloBuildTypeInfo() = default;

const char* IAiSiloBuildTypeInfo::GetName() const
{
  return "IAiSiloBuild";
}

void IAiSiloBuildTypeInfo::Init()
{
  size_ = sizeof(IAiSiloBuild);
  scfa::RType::Init();
  Finish();
}

/**
 * Constructs and preregisters `IAiSiloBuildTypeInfo`.
 */
void moho::register_IAiSiloBuildTypeInfo()
{
  (void)preregister_IAiSiloBuildTypeInfo();
}

namespace
{
  struct IAiSiloBuildTypeInfoBootstrap
  {
    IAiSiloBuildTypeInfoBootstrap()
    {
      moho::register_IAiSiloBuildTypeInfo();
    }
  };

  [[maybe_unused]] IAiSiloBuildTypeInfoBootstrap gIAiSiloBuildTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IAiSiloBuildTypeInfo_64276a,
  moho::register_IAiSiloBuildTypeInfo
)

SCFA_PREREGISTER_INIT(
  AcquireIAiSiloBuildTypeInfo_64276a,
  AcquireIAiSiloBuildTypeInfo
)
