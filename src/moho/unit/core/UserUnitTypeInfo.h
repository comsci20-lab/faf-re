// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the client-side unit view `moho::UserUnit`.
   */
  class UserUnitTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `UserUnit` RTTI so lookup resolves to this type helper.
     */
    UserUnitTypeInfo();

    ~UserUnitTypeInfo() override;

    /**
     * Returns the reflection type name literal for UserUnit.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for UserUnit, registers the `CScriptObject` reflected base, runs base-init, registers the `IUnit`
     * reflected base, then finalizes the descriptor.
     */
    void Init() override;

  private:
    /**
     * Resolves (and caches) the `CScriptObject` reflection type, then appends
     * it as a reflected base at the `CScriptObject` sub-object offset.
     */
    void AddBaseCScriptObject();

    /**
     * Resolves (and caches) the `IUnit` reflection type, then appends it as a
     * reflected base at the `IUnit` sub-object offset.
     */
    void AddBaseIUnit();
  };

  /**
   * Registers the `UserUnit` type-info object and installs process-exit cleanup.
   */
  void register_UserUnitTypeInfo();
} // namespace moho
