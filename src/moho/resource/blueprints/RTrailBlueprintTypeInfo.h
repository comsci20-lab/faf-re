// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RTrailBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RTrailBlueprint`.
     */
    RTrailBlueprintTypeInfo();

    ~RTrailBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RTrailBlueprint` size, binds lifetime/new/delete hooks, registers
     * `REffectBlueprint` base metadata, and publishes trail-specific fields.
     */
    void Init() override;

    /**
     * Registers `REffectBlueprint` as this type's reflected base at offset 0.
     */
    static void AddBase_REffectBlueprint(scfa::RType* typeInfo);

    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RTrailBlueprintTypeInfo`.
   */
  void register_RTrailBlueprintTypeInfo();
} // namespace moho
