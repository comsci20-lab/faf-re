// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/EAirCombatState.h"

namespace moho
{
  class EAirCombatStateTypeInfo : public scfa::REnumType
  {
  public:
    ~EAirCombatStateTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAirCombatState.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width and finalizes metadata.
     */
    void Init() override;
  };
} // namespace moho
