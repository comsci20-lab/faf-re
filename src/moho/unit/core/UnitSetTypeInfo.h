// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class UnitSetTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs/preregisters RTTI metadata for `EntitySetTemplate<Unit>`.
     */
    UnitSetTypeInfo();

    /**
     * Releases reflected base/field vectors for `UnitSetTypeInfo`.
     */
    ~UnitSetTypeInfo() override;

    /**
     * Returns `"UnitSet"` as the reflection type-name.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets size/version metadata, adds `EntitySetBase` as base, and finalizes type setup.
     */
    void Init() override;

  private:
    static void AddBase_EntitySetBaseVariant2(scfa::RType* typeInfo);
  };

  /**
   * Constructs global `UnitSetTypeInfo` and registers exit cleanup.
   */
  void register_UnitSetTypeInfo();
} // namespace moho
