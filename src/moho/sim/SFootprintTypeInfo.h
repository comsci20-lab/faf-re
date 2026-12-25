// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct SFootprint;

  /**
   * Owns reflected metadata for `SFootprint`.
   */
  class SFootprintTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters the `SFootprint` RTTI descriptor with the reflection map.
     */
    SFootprintTypeInfo();

    /**
     * Releases the `SFootprint` reflection descriptor lanes.
     */
    ~SFootprintTypeInfo() override;

    /**
     * Returns the reflected type label for `SFootprint`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected width, registers field metadata, and finalizes the type.
     */
    void Init() override;

  private:
    /**
     * Registers reflected lanes for all `SFootprint` members in binary order.
     */
    static void AddFields(scfa::RType* typeInfo);
  };

  /**
   * Constructs the static `SFootprintTypeInfo` instance, which preregisters it.
   */
  void register_SFootprintTypeInfo();
} // namespace moho
