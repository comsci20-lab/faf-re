// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the path-table registry handle `moho::PathTables`.
   */
  class PathTablesTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `PathTables` RTTI so lookup resolves to this type helper.
     */
    PathTablesTypeInfo();

    ~PathTablesTypeInfo() override;

    /**
     * Returns the reflection type name literal for PathTables.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for PathTables, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `PathTables` type-info object and installs process-exit cleanup.
   */
  void register_PathTablesTypeInfo();
} // namespace moho
