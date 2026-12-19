// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace moho
{
  class StratumMaterial;

  /**
   * Added in our engine implementation: Direct3D 12 and Vulkan terrain tessellation
   * (terrain_tess.fx); off by default.
   */
  extern bool ren_TerrainTessellation;

  /** Added in our engine implementation (ren_TerrainTessellation). */
  void TERRAIN_SetTessellationLayers(const StratumMaterial& strata);
} // namespace moho
