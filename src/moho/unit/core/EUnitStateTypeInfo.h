// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/unit/core/IUnit.h"

namespace moho
{
  class EUnitStateTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the enum type descriptor for `EUnitState` with the reflection registry.
     */
    EUnitStateTypeInfo();

    ~EUnitStateTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  [[nodiscard]] scfa::REnumType* preregister_EUnitStateTypeInfo();
} // namespace moho
