// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "REffectBlueprint.h"

namespace moho
{
  /**
   * Initializes the base effect-blueprint lane with null owner, empty
   * resource id, and all fidelity flags enabled.
   */
  REffectBlueprint::REffectBlueprint()
    : mOwnerRules(nullptr)
    , BlueprintId()
    , HighFidelity(1)
    , MedFidelity(1)
    , LowFidelity(1)
  {}

  /**
   * Releases `BlueprintId` storage and tears down to `scfa::RObject`.
   */
  REffectBlueprint::~REffectBlueprint() = default;

  /**
   * Base effect-blueprint trail cast hook. Returns nullptr.
   */
  RTrailBlueprint* REffectBlueprint::IsTrail()
  {
    return nullptr;
  }

  /**
   * Base effect-blueprint beam cast hook. Returns nullptr.
   */
  RBeamBlueprint* REffectBlueprint::IsBeam()
  {
    return nullptr;
  }

  /**
   * Base effect-blueprint emitter cast hook. Returns nullptr.
   */
  REmitterBlueprint* REffectBlueprint::IsEmitter()
  {
    return nullptr;
  }
} // namespace moho
