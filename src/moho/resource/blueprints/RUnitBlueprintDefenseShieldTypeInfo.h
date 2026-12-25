// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RUnitBlueprintDefenseShieldTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RUnitBlueprintDefenseShield`.
     */
    RUnitBlueprintDefenseShieldTypeInfo();

    ~RUnitBlueprintDefenseShieldTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RUnitBlueprintDefenseShield` size and publishes shield field
     * metadata.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `RUnitBlueprintDefenseShieldTypeInfo`.
   */
  void register_RUnitBlueprintDefenseShieldTypeInfo();
} // namespace moho
