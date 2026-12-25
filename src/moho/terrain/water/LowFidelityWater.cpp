// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/terrain/water/LowFidelityWater.h"

#include <cstdint>

#include "scfa/gal/EffectVariable.hpp"
#include "scfa/core/utils/Global.h"
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/ID3DVertexStream.h"
#include "moho/render/camera/GeomCamera3.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DIndexSheet.h"
#include "moho/render/d3d/CD3DVertexSheet.h"
#include "moho/render/textures/CD3DDynamicTextureSheet.h"
#include "moho/render/environment/Environment.h"
#include "moho/sim/CWldMap.h"
#include "moho/sim/STIMap.h"
#include "moho/terrain/water/CWaterShaderProperties.h"
#include "moho/terrain/water/RiverFlowBind.h"
#include "moho/terrain/water/WaterBodySurfaces.h"
#include "moho/terrain/water/WaterShaderVars.h"

namespace moho
{
  namespace
  {
    constexpr float kDisabledWaterElevation = -10000.0f;
    constexpr int kLowFidelityWaterVertexFormatToken = 3;
    constexpr int kLowFidelityWaterVertexCount = 4;
    constexpr int kLowFidelityWaterIndexCount = 6;

    struct LowFidelityWaterVertex
    {
      float x;
      float y;
      float z;
      float u;
      float v;
    };

    static_assert(sizeof(LowFidelityWaterVertex) == 0x14, "LowFidelityWaterVertex size must be 0x14");

    struct WaterExtents2D
    {
      float x;
      float z;
    };

    [[nodiscard]] WaterExtents2D GetWaterMapExtents(
      const IWldTerrainRes& terrainResource
    )
    {
      const CHeightField* const field = terrainResource.mMap->mHeightField.get();
      const float halfWidth = static_cast<float>((field->width - 1) >> 1);
      const float halfHeight = static_cast<float>((field->height - 1) >> 1);
      return {halfWidth * 2.0f, halfHeight * 2.0f};
    }

    void SetShaderVarMem(
      ShaderVar& shaderVar,
      const std::uint32_t floatCount,
      const float* const values
    )
    {
      if (shaderVar.Exists()) {
        shaderVar.mEffectVariable->SetFloatArray(floatCount, values);
      }
    }

    void BindTextureShaderVar(
      ShaderVar& shaderVar,
      const std::shared_ptr<ID3DTextureSheet>& texture
    )
    {
      shaderVar.GetTexture(texture);
    }
  } // namespace

  /**
   * Releases retained low-fidelity render sheets and clears the bound
   * terrain-resource lane.
   */
  LowFidelityWater::~LowFidelityWater()
  {
    LowFidelityWater::Destroy();
  }

  /**
   * Rebuilds one low-fidelity water quad vertex/index-sheet pair from the
   * current terrain map dimensions and water elevation.
   */
  bool LowFidelityWater::InitVerts(
    IWldTerrainRes* const terrainRes
  )
  {
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device->GetResources();

    mTerrainRes = terrainRes;
    STIMap* const terrainMap = terrainRes->mMap;
    mWaterElevation = terrainMap->mWaterEnabled != 0 ? terrainMap->mWaterElevation : kDisabledWaterElevation;

    CD3DVertexFormat* const vertexFormat = resources->GetVertexFormat(kLowFidelityWaterVertexFormatToken);
    if (vertexFormat == nullptr) {
      scfa::Die("could not create vertex format for low fidelity water");
    }

    CD3DVertexSheet* const nextVertexSheet = resources->NewVertexSheet(0U, kLowFidelityWaterVertexCount, vertexFormat);
    if (nextVertexSheet != mVertexSheet && mVertexSheet != nullptr) {
      delete mVertexSheet;
    }
    mVertexSheet = nextVertexSheet;
    if (mVertexSheet == nullptr) {
      scfa::Die("could not create vertex sheet for low fidelity water");
    }

    const WaterExtents2D mapExtents = GetWaterMapExtents(*terrainRes);
    ID3DVertexStream* const vertexStream = mVertexSheet->GetVertStream(0U);
    const int vertexCount = mVertexSheet->Func5();
    auto* const vertices = static_cast<LowFidelityWaterVertex*>(vertexStream->Lock(0, vertexCount, false, false));

    vertices[0] = {0.0f, mWaterElevation, 0.0f, 0.0f, 0.0f};
    vertices[1] = {mapExtents.x, mWaterElevation, 0.0f, 1.0f, 0.0f};
    vertices[2] = {0.0f, mWaterElevation, mapExtents.z, 0.0f, 1.0f};
    vertices[3] = {mapExtents.x, mWaterElevation, mapExtents.z, 1.0f, 1.0f};

    vertexStream->Unlock();

    CD3DIndexSheet* const nextIndexSheet = resources->CreateIndexSheet(false, kLowFidelityWaterIndexCount);
    if (nextIndexSheet != mIndexSheet && mIndexSheet != nullptr) {
      delete mIndexSheet;
    }
    mIndexSheet = nextIndexSheet;
    if (mIndexSheet == nullptr) {
      scfa::Die("could not index sheet for low fidelity water");
    }

    const std::uint32_t indexCount = mIndexSheet->GetSize();
    std::int16_t* const indices = mIndexSheet->Lock(0U, indexCount, true, false);

    indices[0] = 0;
    indices[1] = 2;
    indices[2] = 1;
    indices[3] = 1;
    indices[4] = 2;
    indices[5] = 3;

    mIndexSheet->Unlock();
    return true;
  }

  /**
   * Releases retained low-fidelity water vertex/index sheet ownership and
   * clears the bound terrain-resource lane.
   */
  void LowFidelityWater::Destroy()
  {
    delete mVertexSheet;
    mVertexSheet = nullptr;

    delete mIndexSheet;
    mIndexSheet = nullptr;

    mTerrainRes = nullptr;
  }

  /**
   * No-op water alpha-mask lane retained for low-fidelity slot parity.
   */
  bool LowFidelityWater::RenderWaterLayerAlphaMask(
    const GeomCamera3* const /*camera*/
  )
  {
    return true;
  }

  /**
   * Binds `water2/TWater`, updates water shader uniforms from camera/properties, binds the normal maps and the water
   * map (as UtilityTextureC), and draws the retained water sheet.
   */
  bool LowFidelityWater::RenderWaterSurface(
    const std::int32_t tick,
    const float tickLerp,
    const GeomCamera3* const camera,
    const CWaterShaderProperties* const shaderProperties,
    const std::shared_ptr<ID3DRenderTarget>& refractionTexture,
    const std::shared_ptr<ID3DRenderTarget>& reflectionTexture
  )
  {
    (void)refractionTexture;
    (void)reflectionTexture;

    CD3DDevice* const device = D3D_GetDevice();
    device->SelectFxFile("water2");
    device->SelectTechnique("TWater");

    const float viewPosition[3] = {
      camera->inverseView.r[3].x,
      camera->inverseView.r[3].y,
      camera->inverseView.r[3].z,
    };
    SetShaderVarMem(GetWater2ViewPositionShaderVar(), 3U, viewPosition);
    GetWater2WaterElevationShaderVar().SetFloat(mWaterElevation);
    GetWater2TimeShaderVar().SetFloat(static_cast<float>(tick) + tickLerp);

    const WaterShaderNumericState& shaderState = shaderProperties->mNumericState;

    const float* const hourTint = Environment::Get().DisplayTint();
    const float waterColor[3] = {
      shaderState.mWaterColor[0] * hourTint[0],
      shaderState.mWaterColor[1] * hourTint[1],
      shaderState.mWaterColor[2] * hourTint[2],
    };
    SetShaderVarMem(GetWater2WaterColorShaderVar(), 3U, waterColor);
    SetShaderVarMem(GetWater2WaterLerpShaderVar(), 2U, shaderState.mWaterLerp);
    GetWater2SunShininessShaderVar().SetFloat(shaderState.mSunShininess);
    GetWater2SunReflectionAmountShaderVar().SetFloat(shaderState.mSunReflectionAmount);
    // Added in our engine implementation (docs/modding/MAP_ENVIRONMENT.md): while a day runs, the water's sun
    // moves and dims with the map's, and its own colour takes the hour's light as the ground does.
    float sunDirection[3] = {shaderState.mSunDirection[0], shaderState.mSunDirection[1], shaderState.mSunDirection[2]};
    float sunColor[3] = {
      shaderState.mSunColor[0] * shaderState.mSunReflectionAmount,
      shaderState.mSunColor[1] * shaderState.mSunReflectionAmount,
      shaderState.mSunColor[2] * shaderState.mSunReflectionAmount,
    };
    Environment::Get().WaterSun(sunDirection, sunColor);
    SetShaderVarMem(GetWater2SunDirectionShaderVar(), 3U, sunDirection);
    SetShaderVarMem(GetWater2SunColorShaderVar(), 3U, sunColor);

    GetWater2WorldToViewShaderVar().SetMatrix4x4(&camera->view);
    GetWater2ProjectionShaderVar().SetMatrix4x4(&camera->projection);

    SetShaderVarMem(GetWater2NormalRepeatRateShaderVar(), 4U, shaderState.mNormalRepeatRate);
    SetShaderVarMem(GetWater2Normal1MovementShaderVar(), 2U, shaderState.mNormal1Movement);
    SetShaderVarMem(GetWater2Normal2MovementShaderVar(), 2U, shaderState.mNormal2Movement);
    SetShaderVarMem(GetWater2Normal3MovementShaderVar(), 2U, shaderState.mNormal3Movement);
    SetShaderVarMem(GetWater2Normal4MovementShaderVar(), 2U, shaderState.mNormal4Movement);

    BindTextureShaderVar(GetWater2NormalMap0ShaderVar(), shaderProperties->GetNormalMap(0));
    BindTextureShaderVar(GetWater2NormalMap1ShaderVar(), shaderProperties->GetNormalMap(1));
    BindTextureShaderVar(GetWater2NormalMap2ShaderVar(), shaderProperties->GetNormalMap(2));
    BindTextureShaderVar(GetWater2NormalMap3ShaderVar(), shaderProperties->GetNormalMap(3));

    // The water map goes to `UtilityTextureC`: the low/medium water shaders read their
    // depth mask and wave-crest alpha from UtilitySamplerC. Bound to FresnelLookup,
    // which they never sample, the water drew transparent and without wave crests.
    IWldTerrainRes* const terrainRes = mTerrainRes;
    BindTextureShaderVar(GetWater2UtilityTextureCShaderVar(), terrainRes->GetWaterMap());

    std::int32_t primitiveType = 4;
    // Added in our engine implementation (water bodies): each water at its own
    // level.
    water::BindRiverFlow(terrainRes);
    if (const auto* const levels = WaterBodySurfaces::For(terrainRes); levels != nullptr) {
      bool drawn = true;
      for (const WaterBodySurfaces::Level& level : *levels) {
        GetWater2WaterElevationShaderVar().SetFloat(level.elevation);
        water::BindRiverMesh(level.river); // a river's mesh keeps the heights of its vertices
        for (const WaterBodySurfaces::Chunk& chunk : level.chunks) {
          drawn = device->DrawIndexedSheetPrimitive(chunk.vertices, chunk.indices, &primitiveType) && drawn;
        }
      }
      water::BindRiverMesh(false);
      return drawn;
    }
    return device->DrawIndexedSheetPrimitive(mVertexSheet, mIndexSheet, &primitiveType);
  }
} // namespace moho
