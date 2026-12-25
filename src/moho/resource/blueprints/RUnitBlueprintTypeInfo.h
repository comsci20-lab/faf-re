// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RUnitBlueprintTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprint`.
     */
    RUnitBlueprintTypeInfo();

    ~RUnitBlueprintTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprint` size, registers `REntityBlueprint` base metadata,
     * and publishes unit-blueprint section fields.
     */
    void Init() override;

  private:
    /**
     * Adds `REntityBlueprint` as the reflected base class lane.
     */
    static void AddBaseREntityBlueprint(scfa::RType* typeInfo);

    /**
     * Registers unit-blueprint section field descriptors and descriptions.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Materializes and startup-registers `RUnitBlueprintTypeInfo`.
   */
  void register_RUnitBlueprintTypeInfo();
} // namespace moho
