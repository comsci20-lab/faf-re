// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/terrain/water/WaterFactory.h"

#include "scfa/core/utils/Logging.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/terrain/water/HighFidelityWater.h"
#include "moho/terrain/water/LowFidelityWater.h"

namespace moho
{
  /**
   * Initializes one water-surface base interface object -- which for an abstract base with no data members is just the
   * vptr store the compiler emits.
   */
  WaterSurface::WaterSurface() = default;

  /**
   * The base half of the water-surface teardown: the same seven bytes as the constructor above, re-seating the vptr as
   * the derived destructor unwinds into its base.
   */
  WaterSurface::~WaterSurface() = default;

  /**
   * Allocates one low/high-fidelity water surface by `graphics_Fidelity`,
   * logs the selected path, and initializes water render sheets.
   */
  WaterSurface* CreateWaterFidelity(
    IWldTerrainRes* const terrainResource
  )
  {
    WaterSurface* result = nullptr;
    if (graphics_Fidelity < 0) {
      return nullptr;
    }

    if (graphics_Fidelity <= 1) {
      result = new LowFidelityWater();
      scfa::Logf("building low fidelity water");
    } else {
      if (graphics_Fidelity != 2) {
        return nullptr;
      }

      result = new HighFidelityWater();
      scfa::Logf("building high fidelity water");
    }

    if (result != nullptr) {
      result->InitVerts(terrainResource);
    }
    return result;
  }
} // namespace moho
