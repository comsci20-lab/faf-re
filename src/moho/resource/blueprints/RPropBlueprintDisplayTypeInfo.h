// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RPropBlueprintDisplayTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RPropBlueprintDisplay`.
     */
    RPropBlueprintDisplayTypeInfo();

    ~RPropBlueprintDisplayTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RPropBlueprintDisplay` size and publishes display field metadata.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `RPropBlueprintDisplayTypeInfo`.
   */
  void register_RPropBlueprintDisplayTypeInfo();
} // namespace moho
