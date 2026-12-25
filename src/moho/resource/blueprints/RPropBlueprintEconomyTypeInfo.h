// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection descriptor for `RPropBlueprintEconomy`.
   *
   * Without it the type reports zero fields, and `SCR_RObjectToLuaMerge` falls
   * through its `GetNumFields() > 0` arm to the trailing `GetLexical()`
   * stringify -- so `blueprint.Economy` reaches Lua as the string
   * "RPropBlueprintEconomy at 0x...." instead of an indexable table.
   */
  class RPropBlueprintEconomyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RPropBlueprintEconomy`.
     */
    RPropBlueprintEconomyTypeInfo();

    ~RPropBlueprintEconomyTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RPropBlueprintEconomy` size to 8 and publishes `ReclaimMassMax`
     * and `ReclaimEnergyMax`, both floats at version 3.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `RPropBlueprintEconomyTypeInfo`.
   */
  void register_RPropBlueprintEconomyTypeInfo();
} // namespace moho
