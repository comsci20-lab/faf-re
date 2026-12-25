// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RProjectileBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RProjectileBlueprint`.
     */
    RProjectileBlueprintTypeInfo();

    ~RProjectileBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RProjectileBlueprint` size, registers `REntityBlueprint` base
     * metadata, and publishes projectile-blueprint fields.
     */
    void Init() override;

  private:
    /**
     * Adds `REntityBlueprint` as the reflected base class lane.
     */
    static void AddBaseREntityBlueprint(scfa::RType* typeInfo);

    /**
     * Registers projectile-blueprint field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RProjectileBlueprintTypeInfo`.
   */
  void register_RProjectileBlueprintTypeInfo();
} // namespace moho
