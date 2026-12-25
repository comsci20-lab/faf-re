// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class UnitTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters RTTI metadata for `Unit` and prepares the type descriptor
     * for startup initialization.
     */
    UnitTypeInfo();

    /**
     * Releases reflected base/field vectors and tears down the descriptor.
     */
    ~UnitTypeInfo() override;

    /**
     * Returns the reflected type name for `Unit`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size/version metadata, adds `Entity` and `IUnit` bases,
     * and finalizes the RTTI descriptor.
     */
    void Init() override;

  private:
    /**
     * Adds `Entity` as a reflected base at offset `8`.
     */
    static void AddBase_Entity(scfa::RType* typeInfo);

    /**
     * Adds `IUnit` as a reflected base at offset `0`.
     */
    static void AddBase_IUnit(scfa::RType* typeInfo);
  };

  /**
   * Constructs the global `UnitTypeInfo` object.
   */
  void register_UnitTypeInfo();
} // namespace moho
