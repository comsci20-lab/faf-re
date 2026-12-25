// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/utils/SharedPtrUtils.h"
#include "moho/terrain/water/WaterSurface.h"

namespace moho
{
  /**
   * Added in our engine implementation: draw water_hd.fx's detailed water (Direct3D 12 and Vulkan;
   * CD3DEffectTechnique.cpp).
   */
  extern bool ren_WaterDetail;

  class ID3DRenderTarget;
  class CD3DIndexSheet;
  class CD3DVertexSheet;
  struct GeomCamera3;
  class ID3DTextureSheet;

  /**
   * Terrain-water owner for the high-fidelity rendering path.
   */
  class HighFidelityWater : public WaterSurface
  {
  public:
    /**
     * Initializes high-fidelity water runtime lanes to an empty state.
     */
    HighFidelityWater();

    /**
     * Releases retained shared-owner lanes, destroys owned render sheets, and
     * clears the bound terrain-resource lane.
     */
    ~HighFidelityWater() override;

    /**
     * Builds one high-fidelity water quad vertex/index-sheet pair from the
     * current terrain map extents and water elevation.
     */
    bool InitVerts(IWldTerrainRes* terrainResource) override;

    /**
     * Clears the cached runtime state used by the high-fidelity water render
     * path, including both shared texture handles and owned render sheets.
     */
    void Destroy() override;

    /**
     * Binds water2 alpha-mask shader camera textures, selects
     * `TWaterLayAlphaMask`, and draws the retained high-fidelity water sheet.
     */
    bool RenderWaterLayerAlphaMask(const GeomCamera3* camera) override;

    /**
     * Binds `water2/TWater`, updates all high-fidelity water shader lanes, refreshes/uses the cached Fresnel lookup
     * texture, and draws the water vertex/index sheet.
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
    float mCachedFresnelBias = 0.0F;
    float mCachedFresnelPower = 0.0F;
    float mCachedSunShininess = 0.0F;
    float mCachedSunReflectionAmount = 0.0F;
    std::shared_ptr<ID3DTextureSheet> mFresnelLookupTexture;
    CD3DVertexSheet* mVertexSheet = nullptr;
    CD3DIndexSheet* mIndexSheet = nullptr;
    std::shared_ptr<ID3DTextureSheet> mWaterMapTexture;
  };
} // namespace moho
