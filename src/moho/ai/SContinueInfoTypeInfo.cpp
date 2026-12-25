// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/SContinueInfoTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/CAiPathSpline.h"

#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] SContinueInfoTypeInfo* AcquireSContinueInfoTypeInfo()
  {
    static SContinueInfoTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

SContinueInfoTypeInfo::~SContinueInfoTypeInfo() = default;

/**
 * Preregisters `SContinueInfo` RTTI so lookup resolves to this type helper.
 */
SContinueInfoTypeInfo::SContinueInfoTypeInfo()
  : scfa::RType()
{
  scfa::PreRegisterRType(typeid(SContinueInfo), this);
}

const char* SContinueInfoTypeInfo::GetName() const
{
  return "SContinueInfo";
}

void SContinueInfoTypeInfo::Init()
{
  size_ = sizeof(SContinueInfo);
  scfa::RType::Init();
  Finish();
}

/**
 * Constructs startup-owned `SContinueInfoTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_SContinueInfoTypeInfo()
{
  (void)AcquireSContinueInfoTypeInfo();
}

namespace
{
  struct SContinueInfoTypeInfoBootstrap
  {
    SContinueInfoTypeInfoBootstrap()
    {
      (void)moho::register_SContinueInfoTypeInfo();
    }
  };

  [[maybe_unused]] SContinueInfoTypeInfoBootstrap gSContinueInfoTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SContinueInfoTypeInfo_3ad5d7,
  moho::register_SContinueInfoTypeInfo
)
