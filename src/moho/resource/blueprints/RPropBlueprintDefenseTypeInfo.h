// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection descriptor for `RPropBlueprintDefense`.
   *
   * Without it the type reports zero fields, and `SCR_RObjectToLuaMerge` falls
   * through its `GetNumFields() > 0` arm to the trailing `GetLexical()`
   * stringify -- so `blueprint.Defense` reaches Lua as the string
   * "RPropBlueprintDefense at 0x...." instead of an indexable table.
   */
  class RPropBlueprintDefenseTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RPropBlueprintDefense`.
     */
    RPropBlueprintDefenseTypeInfo();

    ~RPropBlueprintDefenseTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets `RPropBlueprintDefense` size to 8 and publishes `MaxHealth`
     * and `Health`, both floats at version 3.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `RPropBlueprintDefenseTypeInfo`.
   */
  void register_RPropBlueprintDefenseTypeInfo();
} // namespace moho
