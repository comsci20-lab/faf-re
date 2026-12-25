// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/terrain/water/WaterSurface.h"

namespace moho
{
  /**
   * Allocates one low/high-fidelity water surface by `graphics_Fidelity`,
   * logs the selected path, and initializes water render sheets.
   */
  [[nodiscard]] WaterSurface* CreateWaterFidelity(IWldTerrainRes* terrainResource);
} // namespace moho
