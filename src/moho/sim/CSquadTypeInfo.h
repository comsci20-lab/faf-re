// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the AI squad aggregate `moho::CSquad`.
   */
  class CSquadTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CSquad` RTTI so lookup resolves to this type helper.
     */
    CSquadTypeInfo();

    ~CSquadTypeInfo() override;

    /**
     * Returns the reflection type name literal for CSquad.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for CSquad, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `CSquad` type-info object and installs process-exit cleanup.
   */
  void register_CSquadTypeInfo();
} // namespace moho
