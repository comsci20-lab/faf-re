// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/terrain/water/WaterSurface.h"

namespace moho
{
  class ID3DRenderTarget;
  class CD3DIndexSheet;
  class CD3DVertexSheet;

  class LowFidelityWater : public WaterSurface
  {
  public:
    /**
     * Releases retained low-fidelity render sheets and clears the bound
     * terrain-resource lane.
     */
    ~LowFidelityWater() override;

    /**
     * Rebuilds one low-fidelity water quad vertex/index-sheet pair from the
     * current terrain map dimensions and water elevation.
     */
    bool InitVerts(IWldTerrainRes* terrainResource) override;

    /**
     * Releases retained low-fidelity water vertex/index sheet ownership and
     * clears the bound terrain-resource lane.
     */
    void Destroy() override;

    /**
     * No-op water alpha-mask lane retained for low-fidelity slot parity.
     */
    bool RenderWaterLayerAlphaMask(const GeomCamera3* camera) override;

    /**
     * Binds `water2/TWater`, updates water shader uniforms from camera and
     * properties, binds normal/water-map textures, and draws the retained quad.
     */
    bool RenderWaterSurface(
      std::int32_t tick,
      float tickLerp,
      const GeomCamera3* camera,
      const CWaterShaderProperties* shaderProperties,
      const std::shared_ptr<ID3DRenderTarget>& refractionTexture,
      const std::shared_ptr<ID3DRenderTarget>& reflectionTexture
    ) override;

    IWldTerrainRes* mTerrainRes = nullptr;
    float mWaterElevation = 0.0F;
    CD3DVertexSheet* mVertexSheet = nullptr;
    CD3DIndexSheet* mIndexSheet = nullptr;
  };
} // namespace moho
