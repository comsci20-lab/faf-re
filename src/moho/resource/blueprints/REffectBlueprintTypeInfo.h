// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class REffectBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `REffectBlueprint`.
     */
    REffectBlueprintTypeInfo();

    ~REffectBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `REffectBlueprint` size, registers `RObject` base metadata, and
     * publishes base effect-blueprint fields.
     */
    void Init() override;

    /**
     * Registers `scfa::RObject` as this type's reflected base at offset 0.
     */
    static void AddBase_RObject(scfa::RType* typeInfo);

    /**
     * Registers reflected `REffectBlueprint` field lanes and field metadata text.
     */
    void AddFields();
  };

  /**
   * Materializes and startup-registers `REffectBlueprintTypeInfo`.
   */
  void register_REffectBlueprintTypeInfo();
} // namespace moho
