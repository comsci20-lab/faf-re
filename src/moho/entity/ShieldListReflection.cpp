// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/Shield.h"

#include "scfa/core/reflection/RListType.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  /**
   * The `list<Shield*>` reflection type, constructed on first call.
   */
  scfa::RType* preregister_RListType_ShieldPtr();
} // namespace moho

namespace
{
  struct ShieldPtrListReflectionBootstrap
  {
    ShieldPtrListReflectionBootstrap()
    {
      (void)moho::preregister_RListType_ShieldPtr();
    }
  };

  [[maybe_unused]] ShieldPtrListReflectionBootstrap gShieldPtrListReflectionBootstrap;
} // namespace

namespace moho
{
  /**
   * Constructs the `scfa::RListType<moho::Shield*>` static (`Sim::mShields`), which preregisters it for
   * `typeid(fa::list<moho::Shield*>)`, and returns it.
   */
  scfa::RType* preregister_RListType_ShieldPtr()
  {
    static scfa::RListType<moho::Shield*> typeInfo;
    return &typeInfo;
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_RListType_ShieldPtr_095a6f,
  moho::preregister_RListType_ShieldPtr
)
