// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the path-graph cell handle `moho::HPathCell`.
   */
  class HPathCellTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `HPathCell` RTTI so lookup resolves to this type helper.
     */
    HPathCellTypeInfo();

    ~HPathCellTypeInfo() override;

    /**
     * Returns the reflection type name literal for HPathCell.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for HPathCell, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `HPathCell` type-info object and installs process-exit cleanup.
   */
  void register_HPathCellTypeInfo();
} // namespace moho
