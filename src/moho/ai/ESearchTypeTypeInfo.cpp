// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/ESearchTypeTypeInfo.h"

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/CAiPathFinder.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] ESearchTypeTypeInfo* AcquireESearchTypeTypeInfo()
  {
    static ESearchTypeTypeInfo sInstance;
    return &sInstance;
  }

  // singleton (self-registering via `__xc_a`; see ESearchTypeTypeInfo.h for the
  // real-ctor/atexit-target evidence).
  /**
   * Default-constructs `scfa::SerHelperBase`, installs the
   * `PrimitiveSerHelper<ESearchType,int>` vtable -- modeled by the template's own real destructor, no
   * explicit `atexit` call needed.
   */
  scfa::PrimitiveSerHelper<moho::ESearchType, int> gESearchTypePrimitiveSerializer;
} // namespace

ESearchTypeTypeInfo::ESearchTypeTypeInfo()
{
  scfa::PreRegisterRType(typeid(ESearchType), this);
}

ESearchTypeTypeInfo::~ESearchTypeTypeInfo() = default;

const char* ESearchTypeTypeInfo::GetName() const
{
  return "ESearchType";
}

void ESearchTypeTypeInfo::Init()
{
  size_ = sizeof(ESearchType);
  scfa::RType::Init();
  Finish();
}

/**
 * Constructs/preregisters startup RTTI descriptor for `ESearchType`.
 */
void moho::register_ESearchTypeTypeInfo()
{
  (void)AcquireESearchTypeTypeInfo();
}

namespace
{
  struct ESearchTypeTypeInfoBootstrap
  {
    ESearchTypeTypeInfoBootstrap()
    {
      moho::register_ESearchTypeTypeInfo();
    }
  };

  [[maybe_unused]] ESearchTypeTypeInfoBootstrap gESearchTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ESearchTypeTypeInfo_e65689,
  moho::register_ESearchTypeTypeInfo
)
