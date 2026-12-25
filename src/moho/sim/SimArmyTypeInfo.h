// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SimArmyTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI preregistration state for SimArmy metadata.
     */
    SimArmyTypeInfo();

    /**
     * Scalar deleting destructor thunk for SimArmyTypeInfo.
     */
    ~SimArmyTypeInfo() override;

    /**
     * Returns the reflection type label for SimArmy.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets SimArmy size metadata, registers IArmy base subobject mapping,
     * and finalizes reflection type setup.
     */
    void Init() override;

  private:
    /**
     * Registers IArmy as a reflected base.
     */
    static void AddBase_IArmy(scfa::RType* typeInfo);
  };
} // namespace moho
