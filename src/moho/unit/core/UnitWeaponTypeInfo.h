// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class UnitWeaponTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for `UnitWeapon`.
     */
    UnitWeaponTypeInfo();

    /**
     * Releases reflected field/base vectors for `UnitWeapon`.
     */
    ~UnitWeaponTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `UnitWeapon`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes size metadata, adds `CScriptEvent` base relationship, and finalizes
     * `UnitWeapon` reflection type.
     */
    void Init() override;

    /**
     * Adds `CScriptEvent` as a reflected base for `UnitWeapon`.
     */
    static void AddBase_CScriptEvent(scfa::RType* typeInfo);
  };

  /**
   * Constructs the static `UnitWeaponTypeInfo` descriptor. Runs in the phase-1 initializer walk so consumers that call
   * `scfa::LookupRType(typeid(UnitWeapon))` cannot outrun it.
   */
  [[nodiscard]] scfa::RType* preregister_UnitWeaponTypeInfo();
} // namespace moho
