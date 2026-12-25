// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/terrain/TerrainCommon.h"

namespace moho
{
  /**
   * Terrain factory entrypoint used by world-view render paths.
   */
  class IRenTerrain
  {
  public:
    /**
     * Allocates one terrain renderer variant from `graphics_Fidelity`,
     * logs the selected fidelity path, and returns the constructed base pointer.
     */
    [[nodiscard]] static TerrainCommon* Create();

    /**
     * Runs the IRenTerrain destructor lane and conditionally frees the object
     * storage when the delete flag requests heap release.
     */
    static IRenTerrain* DeleteWithFlag(IRenTerrain* object, std::uint8_t deleteFlags) noexcept;
  };
} // namespace moho
