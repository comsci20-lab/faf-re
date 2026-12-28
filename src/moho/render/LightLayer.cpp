// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/LightLayer.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/GpuDriven.h"
#include "scfa/gal/RenderProfiler.h"
#include "moho/console/CConCommand.h"
#include "moho/math/VMatrix4.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/render/BounceLight.h"
#include "moho/render/BoundDepthSupport.h"
#include "moho/render/DynamicLights.h"
#include "moho/render/HdrRenderer.h"
#include "moho/render/LightLayerShader.h"
#include "moho/render/QuadShare.h"
#include "moho/render/RayPointsShader.h"
#include "moho/render/camera/EyeRelative.h"
#include "moho/render/camera/GeomCamera3.h"

namespace moho
{
  // Added in our engine implementation (ren_LightLayer): see LightLayer.h.
  int ren_LightLayer = 1;
  int ren_LightCopySkip = 2;
  int ren_LightLayerQuads = 1;

  extern bool ren_Terrain;

  namespace
  {
    TConVar<int> gTConVar_ren_LightLayer(
      "ren_LightLayer",
      "ren_RayAo, ren_DynamicLights and ren_RayBounce: 1 (the default) the light of those that are on is gathered in "
      "one layer of points (ren_RayPoints) and put on the frame by one pass; 0 each has its own full-size pass, as "
      "before. An effect that is on alone is drawn as before with both.",
      &ren_LightLayer
    );

    TConVar<int> gTConVar_ren_LightCopySkip(
      "ren_LightCopySkip",
      "Copies of the frame made for ren_DynamicLights and ren_RayBounce: 2 (the default) only when a lamp lights "
      "something in view and its light is put over the frame; 1 also for lamps out of view; 0 in every frame, for "
      "bounce light too, which else reads the frame itself.",
      &ren_LightCopySkip
    );

    TConVar<int> gTConVar_ren_LightLayerQuads(
      "ren_LightLayerQuads",
      "ren_LightLayer: 1 (the default) the four pixels of a 2x2 block share the points around them, each reading a "
      "quarter; 0 every pixel reads all sixteen, as before. The picture is the same. Only for a view and points at "
      "even pixels; others are drawn as with 0.",
      &ren_LightLayerQuads
    );

    /** Must match the cbuffer in LightLayerShader.h. */
    struct LayerConstants
    {
      VMatrix4 inverseViewProjection;
      float viewRect[4];
      float bufferSize[4];
      float params[4];
      float rayGrid[4];
      float lamps[8];
    };
    static_assert(sizeof(LayerConstants) == 160, "LayerConstants matches the shader's cbuffer");

    [[nodiscard]] LayerConstants ConstantsFor(
      const GeomCamera3& camera,
      const RayPointGrid& grid,
      const int x,
      const int y,
      const int width,
      const int height
    )
    {
      LayerConstants constants{};
      constants.inverseViewProjection = EyeRelativeInverseViewProjection(camera);
      constants.viewRect[0] = static_cast<float>(x);
      constants.viewRect[1] = static_cast<float>(y);
      constants.viewRect[2] = static_cast<float>(width);
      constants.viewRect[3] = static_cast<float>(height);
      constants.bufferSize[0] = static_cast<float>(grid.across);
      constants.bufferSize[1] = static_cast<float>(grid.down);
      constants.bufferSize[2] = 1.0f / static_cast<float>(grid.across);
      constants.bufferSize[3] = 1.0f / static_cast<float>(grid.down);
      constants.params[0] = HdrRenderer::Get().InView() ? 0.0f : 1.0f;
      std::copy(std::begin(grid.shader), std::end(grid.shader), constants.rayGrid);
      DynamicLights::OverLimits(constants.lamps);
      return constants;
    }
  } // namespace

  LightLayer& LightLayer::Get()
  {
    static LightLayer sLayer;
    return sLayer;
  }

  bool LightLayer::Wanted()
  {
    if (ren_LightLayer <= 0) {
      mPass.Finish();
      mBuffer.Rest();
      return false;
    }
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    if (device == nullptr) {
      return false;
    }
    if (device != mDevice) {
      *this = LightLayer();
      mDevice = device;
      // Without ray queries no two of the three effects share a grid: only the lamps would be left.
      constexpr std::uint32_t kNeeded =
        scfa::gal::kGpuFeatureVertexPulling | scfa::gal::kGpuFeatureCompute | scfa::gal::kGpuFeatureRayQuery;
      if (BackendReadsBoundDepth(*device) && (device->GetGpuDrivenFeatures() & kNeeded) == kNeeded) {
        const std::string source = std::string(kRayPointsShaderHelpers) + kLightLayerShaderHelpers +
          kQuadShareShaderHelpers + kLightLayerShaderSource;
        scfa::gal::GpuProgramDesc surface{};
        surface.name = "LightLayerSurface";
        surface.source = source.c_str();
        surface.sourceBytes = source.size();
        surface.computeEntry = "LayerSurfaceCS";
        mSurface = device->CreateGpuProgram(surface);

        scfa::gal::GpuProgramDesc draw{};
        draw.name = "LightLayerFactor";
        draw.source = source.c_str();
        draw.sourceBytes = source.size();
        draw.vertexEntry = "LayerVS";
        draw.pixelEntry = "LayerFactorPS";
        draw.blend = scfa::gal::GpuBlend::MultiplyDouble; // twice the output times the frame's colour
        draw.colorWriteMask = 0x07U;                      // alpha is the glow amount and the water mask
        draw.depthTest = false;
        draw.depthWrite = false;
        draw.cullBackFaces = false;
        mFactor = device->CreateGpuProgram(draw);
        draw.name = "LightLayerFactorInQuads";
        draw.pixelEntry = "LayerFactorInQuadsPS";
        mFactorInQuads = device->CreateGpuProgram(draw);

        draw.name = "LightLayerOver";
        draw.pixelEntry = "LayerOverPS";
        draw.blend = scfa::gal::GpuBlend::Opaque; // the copy's colour with the light on it
        mOver = device->CreateGpuProgram(draw);
        draw.name = "LightLayerOverInQuads";
        draw.pixelEntry = "LayerOverInQuadsPS";
        mOverInQuads = device->CreateGpuProgram(draw);
      }
      mSupported = mSurface != nullptr && mFactor != nullptr && mOver != nullptr;
      if (mSupported) {
        scfa::Logf("Light layer: on this renderer (ren_LightLayer)");
      }
    }
    // The lamps' check pictures compare their own pass's pixels.
    return mSupported && ren_DynamicLightTiles < 2;
  }

  bool LightLayer::BounceFollows()
  {
    return ren_Terrain && graphics_Fidelity >= 2 && BounceLight::Get().JoinsLayer();
  }

  bool LightLayer::Start(
    const GeomCamera3& camera,
    const int x,
    const int y,
    const int width,
    const int height
  )
  {
    mGrid = REN_RayPointGrid(camera, x, y, width, height, mFrame++);
    mPoints = mBuffer.Use(
      *mDevice, "LightLayer", 4U * sizeof(std::uint32_t), RayPointElements(mGrid.across * mGrid.down, mGrid.step)
    );
    if (mPoints == nullptr) {
      scfa::Logf("Light layer: no memory for its points, each effect draws its own pass (ren_LightLayer)");
      mSupported = false;
      return false;
    }
    mLog.Note("the light layer", mGrid, width, height);
    return true;
  }

  scfa::gal::GpuBuffer* LightLayer::TakeAmbient(
    const GeomCamera3& camera,
    const int x,
    const int y,
    const int width,
    const int height
  )
  {
    mPass.Finish();
    const LightLayerOwner owner = LightLayerOwnerOf({true, DynamicLights::Get().JoinsLayer(), BounceFollows()});
    if (owner == LightLayerOwner::None) {
      mBuffer.Rest();
      return nullptr;
    }
    if (!Start(camera, x, y, width, height)) {
      return nullptr;
    }
    mPass.HoldAmbient(owner);
    return mPoints;
  }

  bool LightLayer::LampsWait()
  {
    if (!Wanted() || !DynamicLights::Get().JoinsLayer()) {
      return false;
    }
    if (mPass.HoldsAmbient()) {
      return mPass.Owner() == LightLayerOwner::Bounce;
    }
    if (!BounceFollows()) {
      mBuffer.Rest(); // the lamps draw themselves
      return false;
    }
    mPass.HoldLamps();
    return true;
  }

  bool LightLayer::NeedsFrameCopy(
    const GeomCamera3& camera,
    const int width,
    const int height
  )
  {
    return ren_LightCopySkip <= 0 ||
      (Wanted() && mPass.BounceNeedsFrameCopy(DynamicLights::Get().InView(camera, width, height)));
  }

  bool LightLayer::BounceCame()
  {
    if (!Wanted()) {
      return false;
    }
    const bool lightWaits = mPass.Owner() == LightLayerOwner::Bounce;
    if (!lightWaits) {
      mBuffer.Rest(); // bounce light draws itself
    }
    return lightWaits;
  }

  void LightLayer::EndView(
    const GeomCamera3& camera,
    const int x,
    const int y,
    const int width,
    const int height
  )
  {
    const LightLayerOwner owner = mPass.Owner();
    if (mPass.HoldsAmbient()) {
      Draw(camera, x, y, width, height, nullptr);
    }
    mPass.Finish();
    if (owner == LightLayerOwner::Bounce && DynamicLights::Get().JoinsLayer()) {
      DynamicLights::Get().Render(camera, x, y, width, height); // no copy of the frame here: blended onto it
    }
  }

  scfa::gal::GpuBuffer* LightLayer::TakeLamps(
    const GeomCamera3& camera,
    const int x,
    const int y,
    const int width,
    const int height
  )
  {
    if (mPass.HoldsAmbient()) {
      return mPoints;
    }
    if (!Start(camera, x, y, width, height)) {
      return nullptr;
    }
    const LayerConstants constants = ConstantsFor(camera, mGrid, x, y, width, height);
    scfa::gal::GpuDispatch dispatch{};
    dispatch.program = mSurface.get();
    dispatch.bindings.constants = &constants;
    dispatch.bindings.constantBytes = sizeof(constants);
    dispatch.bindings.writeBuffers[0] = mPoints;
    dispatch.bindings.readBoundDepth = true;
    dispatch.groupsX = (mGrid.across + 7U) / 8U;
    dispatch.groupsY = (mGrid.down + 7U) / 8U;
    const scfa::gal::RenderProfileScope scope("LayerSurface"); // render profile: the points' surfaces
    mDevice->DispatchGpuProgram(dispatch);
    return mPoints;
  }

  void LightLayer::Draw(
    const GeomCamera3& camera,
    const int x,
    const int y,
    const int width,
    const int height,
    scfa::gal::RenderTarget* const frame
  )
  {
    mPass.Finish();
    const LayerConstants constants = ConstantsFor(camera, mGrid, x, y, width, height);
    scfa::gal::GpuDrawCall draw{};
    const bool inQuads =
      ren_LightLayerQuads > 0 && mOverInQuads != nullptr && mFactorInQuads != nullptr &&
      QuadsShareSamples(
        x, y, static_cast<int>(mGrid.step), static_cast<int>(mGrid.shader[1]), static_cast<int>(mGrid.shader[2])
      );
    draw.program =
      (frame != nullptr) ? (inQuads ? mOverInQuads : mOver).get() : (inQuads ? mFactorInQuads : mFactor).get();
    draw.bindings.constants = &constants;
    draw.bindings.constantBytes = sizeof(constants);
    draw.bindings.readBuffers[0] = mPoints;
    draw.bindings.targets[0] = frame;
    draw.vertexCountPerInstance = 3U;
    draw.instanceCount = 1U;
    const scfa::gal::RenderProfileScope scope("LightLayer"); // render profile: the layer put on the frame
    mDevice->DrawGpuProgram(draw);
  }
} // namespace moho
