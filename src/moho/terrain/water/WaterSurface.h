// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>

namespace scfa::gal
{
  class Texture;
}

namespace moho
{
  class ID3DRenderTarget;
  class CWaterShaderProperties;
  struct GeomCamera3;
  class IWldTerrainRes;

  /**
   * Common water-render interface used by terrain fidelity factory lanes.
   */
  class WaterSurface
  {
  public:
    /**
     * Initializes one water-surface base interface object.
     */
    WaterSurface();

    /**
     * Vtable slot 0. Defined in WaterFactory.cpp alongside the constructor.
     */
    virtual ~WaterSurface();

    /**
     * Rebuilds render sheets from the current terrain map dimensions.
     */
    virtual bool InitVerts(IWldTerrainRes* terrainResource) = 0;

    /**
     * It pairs with InitVerts exactly as TerrainCommon pairs Init (slot 3) with Destroy (slot 4). Releases every render
     * resource the surface owns and unbinds the terrain resource, leaving the object reusable by a later InitVerts.
     */
    virtual void Destroy() = 0;

    /**
     * Vtable slot 3.
     *
     * Executes one water-layer alpha-mask draw lane for the current camera.
     */
    virtual bool RenderWaterLayerAlphaMask(const GeomCamera3* camera) = 0;

    /**
     * Vtable slot 4. Executes one full water-surface draw pass using the active camera, runtime water shader
     * properties, and reflection/refraction inputs.
     */
    virtual bool RenderWaterSurface(
      std::int32_t tick,
      float tickLerp,
      const GeomCamera3* camera,
      const CWaterShaderProperties* shaderProperties,
      const std::shared_ptr<ID3DRenderTarget>& refractionTexture,
      const std::shared_ptr<ID3DRenderTarget>& reflectionTexture
    ) = 0;
  };
} // namespace moho
