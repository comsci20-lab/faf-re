// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiFormationDBTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiFormationDB.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] IAiFormationDBTypeInfo* AcquireIAiFormationDBTypeInfo()
  {
    static IAiFormationDBTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

/**
 * Preregisters `IAiFormationDB` RTTI so lookup resolves to this type helper.
 */
IAiFormationDBTypeInfo::IAiFormationDBTypeInfo()
{
  scfa::PreRegisterRType(typeid(IAiFormationDB), this);
}

IAiFormationDBTypeInfo::~IAiFormationDBTypeInfo() = default;

const char* IAiFormationDBTypeInfo::GetName() const
{
  return "IAiFormationDB";
}

void IAiFormationDBTypeInfo::Init()
{
  size_ = sizeof(IAiFormationDB);
  scfa::RType::Init();
  Finish();
}

/**
 * Constructs startup-owned `IAiFormationDBTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_IAiFormationDBTypeInfo()
{
  (void)AcquireIAiFormationDBTypeInfo();
}

namespace
{
  struct IAiFormationDBTypeInfoBootstrap
  {
    IAiFormationDBTypeInfoBootstrap()
    {
      (void)moho::register_IAiFormationDBTypeInfo();
    }
  };

  [[maybe_unused]] IAiFormationDBTypeInfoBootstrap gIAiFormationDBTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IAiFormationDBTypeInfo_86cce9,
  moho::register_IAiFormationDBTypeInfo
)
