// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/resource/RResId.h"

namespace moho
{
  class RRuleGameRules;
  struct RBeamBlueprint;
  struct REmitterBlueprint;
  struct RTrailBlueprint;

  /**
   * Reflection type init for the common effect-blueprint base (`sizeof = 0x28`)
   * and fields: `BlueprintId`, fidelity flags.
   */
  struct REffectBlueprint : public scfa::RObject
  {
    std::uint8_t HighFidelity{1};
    std::uint8_t MedFidelity{1};
    std::uint8_t LowFidelity{1};
    RRuleGameRules* mOwnerRules;
    RResId BlueprintId;

    /**
     * Initializes the base effect-blueprint lane with null owner, empty
     * resource id, and all fidelity flags enabled.
     */
    REffectBlueprint();

    [[nodiscard]] scfa::RType* GetClass() const override = 0;

    scfa::RRef GetDerivedObjectRef() override = 0;

    /**
     * Releases `BlueprintId` storage and tears down to `scfa::RObject`.
     */
    ~REffectBlueprint() override;

    /**
     * Base effect-blueprint trail cast hook. Returns nullptr.
     */
    [[nodiscard]] virtual RTrailBlueprint* IsTrail();

    /**
     * Base effect-blueprint beam cast hook. Returns nullptr.
     */
    [[nodiscard]] virtual RBeamBlueprint* IsBeam();

    /**
     * Base effect-blueprint emitter cast hook. Returns nullptr.
     */
    [[nodiscard]] virtual REmitterBlueprint* IsEmitter();
  };
} // namespace moho
