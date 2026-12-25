// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class WeakUnitSetTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs/preregisters RTTI metadata for `WeakEntitySetTemplate<Unit>`.
     */
    WeakUnitSetTypeInfo();

    /**
     * Releases reflected base/field vectors for `WeakUnitSetTypeInfo`.
     */
    ~WeakUnitSetTypeInfo() override;

    /**
     * Returns `"WeakUnitSet"` as the reflection type-name.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets size/version metadata, adds `EntitySetTemplate<Unit>` as base, and finalizes type setup.
     */
    void Init() override;

  private:
    static void AddBase_UnitSet(scfa::RType* typeInfo);
  };

  /**
   * Constructs global `WeakUnitSetTypeInfo` and registers exit cleanup.
   */
  void register_WeakUnitSetTypeInfo();
} // namespace moho
