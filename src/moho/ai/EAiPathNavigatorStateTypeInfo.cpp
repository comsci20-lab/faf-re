// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/EAiPathNavigatorStateTypeInfo.h"

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/CAiPathNavigator.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] EAiPathNavigatorStateTypeInfo* AcquireEAiPathNavigatorStateTypeInfo()
  {
    static EAiPathNavigatorStateTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs and preregisters the static `EAiPathNavigatorStateTypeInfo`
   * instance.
   */
  [[nodiscard]] scfa::REnumType* preregister_EAiPathNavigatorStateTypeInfo()
  {
    EAiPathNavigatorStateTypeInfo* const typeInfo = AcquireEAiPathNavigatorStateTypeInfo();
    scfa::PreRegisterRType(typeid(EAiPathNavigatorState), typeInfo);
    return typeInfo;
  }

  /**
   * Default-constructs `scfa::SerHelperBase`, installs the
   * `PrimitiveSerHelper<CAiPathNavigator::State,int>` vtable -- modeled by the template's own real
   * destructor, no explicit `atexit` call needed.
   *
   * This `using` alias intentionally keeps the existing (pre-established, if imperfectly named)
   * `EAiPathNavigatorState` type so the rest of this file's already-correct enum-value table stays
   * untouched.
   */
  scfa::PrimitiveSerHelper<moho::EAiPathNavigatorState, int> gEAiPathNavigatorStatePrimitiveSerializer;
} // namespace

EAiPathNavigatorStateTypeInfo::~EAiPathNavigatorStateTypeInfo() = default;

/**
 * Returns the reflection type name literal for EAiPathNavigatorState.
 */
const char* EAiPathNavigatorStateTypeInfo::GetName() const
{
  return "EAiPathNavigatorState";
}

/**
 * Writes enum width and finalizes metadata.
 */
void EAiPathNavigatorStateTypeInfo::Init()
{
  size_ = sizeof(EAiPathNavigatorState);
  scfa::RType::Init();
  Finish();
}

/**
 * Registers `EAiPathNavigatorState` enum type-info.
 */
void moho::register_EAiPathNavigatorStateTypeInfo()
{
  (void)preregister_EAiPathNavigatorStateTypeInfo();
}

namespace
{
  struct EAiPathNavigatorStateTypeInfoBootstrap
  {
    EAiPathNavigatorStateTypeInfoBootstrap()
    {
      moho::register_EAiPathNavigatorStateTypeInfo();
    }
  };

  [[maybe_unused]] EAiPathNavigatorStateTypeInfoBootstrap gEAiPathNavigatorStateTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EAiPathNavigatorStateTypeInfo_5c34f8,
  moho::register_EAiPathNavigatorStateTypeInfo
)

SCFA_PREREGISTER_INIT(
  AcquireEAiPathNavigatorStateTypeInfo_5c34f8,
  AcquireEAiPathNavigatorStateTypeInfo
)
