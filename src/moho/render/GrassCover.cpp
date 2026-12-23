// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/GrassCover.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/GpuDriven.h"
#include "moho/console/CConCommand.h"
#include "moho/math/VMatrix4.h"
#include "scfa/gal/RenderProfiler.h"
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/math/IVector2.h"
#include "moho/render/BoundDepthSupport.h"
#include "moho/render/GrassCoverShader.h"
#include "moho/render/WRenViewport.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DRenderTarget.h"
#include "moho/render/camera/EyeRelative.h"
#include "moho/render/camera/GeomCamera3.h"
#include "moho/sim/CWldMap.h"
#include "moho/sim/STIMap.h"
#include "moho/terrain/StratumMaskRange.h"
#include "moho/terrain/StratumMaterial.h"
#include "moho/terrain/TerrainTessellation.h"
#include "moho/render/ID3DTextureSheet.h"

namespace moho
{
  // Added in our engine implementation (ren_Grass): see GrassCover.h.
  int ren_Grass = 0;
  float ren_GrassHeight = 0.3f;
  int ren_GrassDebug = 0;
  float ren_GrassDensity = 0.85f;
  float ren_GrassCell = 0.1f;
  float ren_GrassMinPixels = 2.0f;
  float ren_GrassWind = 0.35f;
  float ren_GrassCarpet = 0.7f;
  int ren_GrassStones = 1;

  namespace
  {
    TConVar<int> gTConVar_ren_Grass(
      "ren_Grass",
      "Direct3D 12 and Vulkan: tufts of grass blades on grassy ground near the camera, coloured from the ground, "
      "swaying in the wind. 1 on, 0 off (default).",
      &ren_Grass
    );
    TConVar<float> gTConVar_ren_GrassHeight(
      "ren_GrassHeight",
      "ren_Grass: the tallest tuft in world units (0.3 the default; a small tank is about 0.5 tall). Clamped to "
      "0.02-0.6.",
      &ren_GrassHeight
    );
    TConVar<int> gTConVar_ren_GrassStones(
      "ren_GrassStones",
      "ren_Grass: small stones on bare ground and, on snow, snow-capped stones and ice shards, drawn with the tufts "
      "(1 the default, 0 off).",
      &ren_GrassStones
    );
    TConVar<int> gTConVar_ren_GrassDebug(
      "ren_GrassDebug",
      "ren_Grass: 1 draws every tuft magenta (stones and ice shards cyan), to see where the pass puts them; 0 off "
      "(default).",
      &ren_GrassDebug
    );
    TConVar<float> gTConVar_ren_GrassDensity(
      "ren_GrassDensity",
      "ren_Grass: the share of cells on fully grassy ground that hold a tuft (0.85 the default, 0-1).",
      &ren_GrassDensity
    );
    TConVar<float> gTConVar_ren_GrassCell(
      "ren_GrassCell",
      "ren_Grass: the side of a grass cell, one tuft or none, nearest the camera, in world units (0.1 the default, at "
      "least 0.03); each ring further out has cells twice the size.",
      &ren_GrassCell
    );
    TConVar<float> gTConVar_ren_GrassMinPixels(
      "ren_GrassMinPixels",
      "ren_Grass: a tuft whose full height covers fewer pixels than this is not drawn (2 the default, at least 0.5); "
      "below 10 pixels a tuft fades to the ground's colour and below 14 grows sparser and wider; "
      "with the camera far enough that every tuft is under it, the pass does nothing.",
      &ren_GrassMinPixels
    );
    TConVar<float> gTConVar_ren_GrassCarpet(
      "ren_GrassCarpet",
      "ren_Grass: how strongly grassy ground past the tufts (too small to read, or the camera above them) is shaded as "
      "a meadow of lush and dry patches and clumps, so grass reads from high up; 0 off, 1 full (0.7 the default).",
      &ren_GrassCarpet
    );
    TConVar<float> gTConVar_ren_GrassWind(
      "ren_GrassWind",
      "ren_Grass: how far the wind bends the blades, as a share of their height (0.35 the default, 0 still).",
      &ren_GrassWind
    );

    constexpr std::uint32_t kMaxRings = 8U;
    // A ring reaches this many of its cells out from the eye (its square is twice that and one across).
    constexpr std::uint32_t kRingCellsOut = 256U;
    // The most tufts in the list (32 bytes each).
    constexpr std::uint32_t kMaxTufts = 1U << 19U;
    // The heights are uploaded again at most this often while the field changes (craters, foundations).
    constexpr auto kHeightsInterval = std::chrono::milliseconds(500);
    // The most samples along a side of the field copy the cull reads.
    constexpr std::int32_t kMaxHeightSamples = 1025;

    struct GrassConstants
    {
      VMatrix4 inverseViewProjection;
      VMatrix4 viewProjection;
      float viewRect[4];
      float eye[4];
      float grid[4];
      float field[4];
      float tuft[4];
      float wind[4];
      float look[4];
      float rings[4];
      float strata[4];
      float layers[12];
      float sun[4];
    };
    static_assert(sizeof(GrassConstants) == 336, "GrassConstants matches the shader's cbuffer");

    std::chrono::steady_clock::time_point gHeightsAt{};
  } // namespace

  GrassCover& GrassCover::Get()
  {
    static GrassCover sGrassCover;
    return sGrassCover;
  }

  bool GrassCover::IsActive()
  {
    if (ren_Grass <= 0) {
      return false;
    }
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    if (device == nullptr) {
      return false;
    }
    if (device != mDevice) {
      *this = GrassCover();
      mDevice = device;
      constexpr std::uint32_t kNeeded =
        scfa::gal::kGpuFeatureVertexPulling | scfa::gal::kGpuFeatureCompute | scfa::gal::kGpuFeatureIndirectDraw;
      if (BackendReadsBoundDepth(*device) && (device->GetGpuDrivenFeatures() & kNeeded) == kNeeded) {
        scfa::gal::GpuProgramDesc compute{};
        compute.source = kGrassCoverShaderSource;
        compute.sourceBytes = sizeof(kGrassCoverShaderSource) - 1U;
        compute.name = "GrassClear";
        compute.computeEntry = "GrassClearCS";
        mClear = device->CreateGpuProgram(compute);
        compute.name = "GrassCull";
        compute.computeEntry = "GrassCullCS";
        mCull = device->CreateGpuProgram(compute);
        compute.name = "GrassDecalMask";
        compute.computeEntry = "GrassDecalMaskCS";
        mMaskProgram = device->CreateGpuProgram(compute);
        compute.name = "GrassCarpet";
        compute.computeEntry = "GrassCarpetCS";
        mCarpetProgram = device->CreateGpuProgram(compute);

        scfa::gal::GpuProgramDesc draw{};
        draw.name = "Grass";
        draw.source = kGrassCoverShaderSource;
        draw.sourceBytes = sizeof(kGrassCoverShaderSource) - 1U;
        draw.vertexEntry = "GrassVS";
        draw.pixelEntry = "GrassPS";
        draw.blend = scfa::gal::GpuBlend::Opaque;
        draw.colorWriteMask = 0x07U; // alpha is the glow amount and the water mask
        draw.depthTest = true;
        draw.depthWrite = true;
        draw.depthFunc = scfa::gal::GpuCompare::LessEqual;
        draw.cullBackFaces = false;
        mDraw = device->CreateGpuProgram(draw);

        scfa::gal::GpuProgramDesc carpet{};
        carpet.name = "GrassCarpetDraw";
        carpet.source = kGrassCoverShaderSource;
        carpet.sourceBytes = sizeof(kGrassCoverShaderSource) - 1U;
        carpet.vertexEntry = "GrassCarpetVS";
        carpet.pixelEntry = "GrassCarpetPS";
        carpet.blend = scfa::gal::GpuBlend::Multiply;
        carpet.colorWriteMask = 0x07U; // alpha is the glow amount and the water mask
        carpet.depthTest = false;
        carpet.depthWrite = false;
        carpet.cullBackFaces = false;
        mCarpetDraw = device->CreateGpuProgram(carpet);

        scfa::gal::GpuBufferDesc args{};
        args.name = "GrassDrawArgs";
        args.kind = scfa::gal::GpuBufferKind::IndirectArgs;
        args.stride = 16U;
        args.capacity = 1U;
        args.shaderWrite = true;
        mArgs = device->CreateGpuBuffer(args);
      }
      mSupported = mClear != nullptr && mCull != nullptr && mDraw != nullptr && mArgs != nullptr;
      if (mSupported) {
        scfa::Logf("Grass: on this renderer (ren_Grass)");
      } else {
        scfa::Logf("Grass: not on this renderer (ren_Grass needs Direct3D 12 or Vulkan)");
      }
    }
    return mSupported;
  }

  bool GrassCover::UploadHeights(
    CHeightField& field
  )
  {
    if (field.Width() < 2 || field.Height() < 2) {
      return false;
    }
    const std::uint64_t revision = HeightFieldRevision(&field);
    // A coarse copy of the field, at most about kMaxHeightSamples across and down: the cull needs the height only to
    // find the pixel under a tuft's foot (it then takes the drawn ground's own height from the depth) and the slope,
    // and a large map packed whole on the processor each time the ground moves would stall the frame.
    const std::int32_t larger = std::max(field.Width(), field.Height());
    const std::int32_t stride = std::max(1, (larger + kMaxHeightSamples - 1) / kMaxHeightSamples);
    const std::int32_t across = (field.Width() + stride - 1) / stride;
    const std::int32_t down = (field.Height() + stride - 1) / stride;
    const bool sameShape =
      &field == mHeightsField && across == mFieldWidth && down == mFieldHeight && stride == mFieldStride;
    if (sameShape && mHeights != nullptr) {
      if (revision == mHeightsRevision) {
        return true;
      }
      // moved ground (a crater, a foundation) is uploaded again at most every kHeightsInterval
      if (std::chrono::steady_clock::now() - gHeightsAt < kHeightsInterval) {
        return true;
      }
    }
    gHeightsAt = std::chrono::steady_clock::now();
    if (!sameShape) {
      mHeights.reset();
    }
    mHeightsField = &field;
    mHeightsRevision = revision;
    mFieldWidth = across;
    mFieldHeight = down;
    mFieldStride = stride;

    const std::size_t samples = static_cast<std::size_t>(across) * static_cast<std::size_t>(down);
    std::vector<std::uint32_t> packed((samples + 1U) / 2U, 0U);
    const std::uint16_t* const heights = field.GetArrayAt(0, 0);
    const auto rowLength = static_cast<std::size_t>(field.Width());
    std::size_t index = 0;
    for (std::int32_t z = 0; z < down; ++z) {
      const std::uint16_t* const row = heights + static_cast<std::size_t>(z * stride) * rowLength;
      for (std::int32_t x = 0; x < across; ++x, ++index) {
        packed[index >> 1U] |= static_cast<std::uint32_t>(row[x * stride]) << ((index & 1U) * 16U);
      }
    }
    if (mHeights == nullptr) {
      scfa::gal::GpuBufferDesc desc{};
      desc.name = "GrassHeights";
      desc.stride = sizeof(std::uint32_t);
      desc.capacity = static_cast<std::uint32_t>(packed.size());
      mHeights = mDevice->CreateGpuBuffer(desc);
      if (mHeights == nullptr) {
        return false;
      }
    }
    mDevice->UpdateGpuBuffer(*mHeights, 0U, static_cast<std::uint32_t>(packed.size()), packed.data());
    return true;
  }

  void GrassCover::BeginFrame(
    const int head,
    const int x,
    const int y,
    const int width,
    const int height
  )
  {
    mHead = head;
    mView[0] = x;
    mView[1] = y;
    mView[2] = width;
    mView[3] = height;
    mCapturedBefore = false;
    mMaskValid = false;
  }

  void GrassCover::ReleaseTargets()
  {
    mBeforeDecals.reset();
    mAfterDecals.reset();
    mCapturedBefore = false;
    mMaskValid = false;
  }

  bool GrassCover::CopyHead(
    std::shared_ptr<CD3DRenderTarget>& into
  )
  {
    CD3DDevice* const device = D3D_GetDevice();
    if (device == nullptr || mHead < 0 || mView[2] < 8 || mView[3] < 8) {
      return false;
    }
    const int width = device->GetHeadWidth(static_cast<unsigned int>(mHead));
    const int height = device->GetHeadHeight(static_cast<unsigned int>(mHead));
    // made again when the head's size changed (another head, a window resized without a device reset)
    if (into != nullptr && (width != mCopyWidth || height != mCopyHeight)) {
      mBeforeDecals.reset();
      mAfterDecals.reset();
    }
    mCopyWidth = width;
    mCopyHeight = height;
    if (into == nullptr) {
      constexpr int kHeadTargetFormat = 2; // the viewport's own head copies' format
      if (ID3DDeviceResources* const resources = device->GetResources(); resources != nullptr) {
        resources->CreateRenderTarget(into, width, height, kHeadTargetFormat);
      }
      if (into == nullptr) {
        return false;
      }
    }
    std::shared_ptr<ID3DRenderTarget> headTarget{};
    device->GetWriterLock1(headTarget, mHead);
    device->SetViewRect(headTarget.get(), into.get(), nullptr, nullptr);
    // the copy rebinds targets: the head and its view back, as the terrain pass had them
    device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
    device->SetColorWriteState(true, false);
    math::Vector2i position(mView[0], mView[1]);
    math::Vector2i size(mView[2], mView[3]);
    device->SetViewport(&position, &size, 0.0f, 1.0f);
    return true;
  }

  void GrassCover::CaptureBeforeDecals()
  {
    if (ren_Grass <= 0 || !mSupported || mMaskProgram == nullptr) {
      return;
    }
    mCapturedBefore = CopyHead(mBeforeDecals);
  }

  void GrassCover::CaptureAfterDecals()
  {
    if (!mCapturedBefore || ren_Grass <= 0 || !mSupported || mMaskProgram == nullptr) {
      return;
    }
    mCapturedBefore = false;
    if (!CopyHead(mAfterDecals)) {
      return;
    }
    const auto across = static_cast<std::uint32_t>(mView[2] + 1) / 2U;
    const auto down = static_cast<std::uint32_t>(mView[3] + 1) / 2U;
    const std::uint32_t needed = across * down;
    if (mMask == nullptr || needed > mMaskCapacity) {
      scfa::gal::GpuBufferDesc desc{};
      desc.name = "GrassDecalMask";
      desc.stride = sizeof(float);
      desc.capacity = needed;
      desc.shaderWrite = true;
      mMask = mDevice->CreateGpuBuffer(desc);
      mMaskCapacity = (mMask != nullptr) ? needed : 0U;
      if (mMask == nullptr) {
        return;
      }
    }
    ID3DRenderTarget::SurfaceHandle before{};
    ID3DRenderTarget::SurfaceHandle after{};
    (void)mBeforeDecals->GetSurface(before);
    (void)mAfterDecals->GetSurface(after);
    if (!before || !after) {
      return;
    }
    GrassConstants constants{};
    constants.viewRect[0] = static_cast<float>(mView[0]);
    constants.viewRect[1] = static_cast<float>(mView[1]);
    constants.viewRect[2] = static_cast<float>(mView[2]);
    constants.viewRect[3] = static_cast<float>(mView[3]);
    scfa::gal::GpuDispatch mask{};
    mask.program = mMaskProgram.get();
    mask.bindings.constants = &constants;
    mask.bindings.constantBytes = sizeof(constants);
    mask.bindings.writeBuffers[0] = mMask.get();
    mask.bindings.targets[0] = before.get();
    mask.bindings.targets[1] = after.get();
    mask.groupsX = (across + 7U) / 8U;
    mask.groupsY = (down + 7U) / 8U;
    mDevice->DispatchGpuProgram(mask);
    mMaskValid = true;
  }

  void GrassCover::Render(
    const GeomCamera3& camera,
    scfa::gal::RenderTarget& frame,
    CHeightField& field,
    StratumMaterial* const strata,
    const float waterLevel,
    const int x,
    const int y,
    const int width,
    const int height
  )
  {
    if (!mSupported || width < 8 || height < 8) {
      return;
    }
    const float tallest = std::clamp(ren_GrassHeight, 0.02f, 0.6f);
    const float minPixels = std::max(ren_GrassMinPixels, 0.5f);
    const float density = std::clamp(ren_GrassDensity, 0.0f, 1.0f);
    if (density <= 0.0f) {
      return;
    }
    // Pixels per world unit at distance 1, and from it how far a tuft still covers minPixels.
    const float pixelsPerUnit = camera.projection.r[1].y * static_cast<float>(height) * 0.5f;
    const float reach = tallest * pixelsPerUnit / minPixels;
    const float eyeX = camera.inverseView.r[3].x;
    const float eyeY = camera.inverseView.r[3].y;
    const float eyeZ = camera.inverseView.r[3].z;
    if (!std::isfinite(reach) || reach <= 0.0f || !UploadHeights(field)) {
      return;
    }
    // The square round the eye within reach of it over the ground below; no tufts with the camera higher than that
    // (the carpet still shades the meadow).
    const std::int32_t sampleX = std::clamp(static_cast<std::int32_t>(eyeX), 0, field.Width() - 1);
    const std::int32_t sampleZ = std::clamp(static_cast<std::int32_t>(eyeZ), 0, field.Height() - 1);
    const float ground = static_cast<float>(*field.GetArrayAt(sampleX, sampleZ)) * (1.0f / 128.0f);
    const float above = std::max(eyeY - std::max(ground, waterLevel), 0.0f);
    const float carpetStrength = std::clamp(ren_GrassCarpet, 0.0f, 1.0f);
    bool tufts = above < reach;
    if (!tufts && (carpetStrength <= 0.0f || mCarpetProgram == nullptr || mCarpetDraw == nullptr)) {
      return;
    }
    const float half = tufts ? std::sqrt(reach * reach - above * above) : 0.0f;
    if (tufts && mTufts == nullptr) {
      scfa::gal::GpuBufferDesc desc{};
      desc.name = "GrassTufts";
      desc.stride = 8U * sizeof(float);
      desc.capacity = kMaxTufts;
      desc.shaderWrite = true;
      mTufts = mDevice->CreateGpuBuffer(desc);
      mTuftCapacity = (mTufts != nullptr) ? desc.capacity : 0U;
      tufts = mTufts != nullptr;
    }
    const float baseCell = std::max(ren_GrassCell, 0.03f);

    GrassConstants constants{};
    constants.inverseViewProjection = EyeRelativeInverseViewProjection(camera);
    constants.viewProjection = camera.viewProjection;
    constants.viewRect[0] = static_cast<float>(x);
    constants.viewRect[1] = static_cast<float>(y);
    constants.viewRect[2] = static_cast<float>(width);
    constants.viewRect[3] = static_cast<float>(height);
    constants.eye[0] = eyeX;
    constants.eye[1] = eyeY;
    constants.eye[2] = eyeZ;
    constants.eye[3] = pixelsPerUnit;
    constants.field[0] = static_cast<float>(mFieldWidth);
    constants.field[1] = static_cast<float>(mFieldHeight);
    constants.field[2] = waterLevel;
    constants.field[3] = static_cast<float>(mTuftCapacity);
    constants.tuft[0] = tallest;
    constants.tuft[1] = density;
    constants.tuft[2] = reach;
    // the wind's clock: wall time, so the grass sways with the game paused as trees do in a breeze
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    constants.tuft[3] = static_cast<float>(std::fmod(seconds, 3600.0));
    constants.wind[0] = 0.866f; // the snow's wind (Weather::RenderGroundSnow)
    constants.wind[1] = 0.5f;
    constants.wind[2] = std::max(ren_GrassWind, 0.0f);
    constants.wind[3] = minPixels;
    constants.look[0] = ren_GrassDebug > 0 ? 1.0f : 0.0f;
    // the map's sun, so stones and ice shards (GrassVS) are shaded on their facets; w: whether they are drawn
    if (IWldTerrainRes* const terrain = REN_GetTerrainRes(); terrain != nullptr) {
      moho::math::Vector3f sun = terrain->GetSunDirection();
      sun.Normalize();
      constants.sun[0] = sun.X();
      constants.sun[1] = sun.Y();
      constants.sun[2] = sun.Z();
    } else {
      constants.sun[1] = 1.0f;
    }
    constants.sun[3] = ren_GrassStones > 0 ? 1.0f : 0.0f;
    constants.rings[0] = baseCell;
    constants.rings[1] = half;
    constants.rings[3] = static_cast<float>(mFieldStride);
    // the decal marks only when they are this view's: same head and the same rectangle
    const bool maskHere =
      mMaskValid && mMask != nullptr && mView[0] == x && mView[1] == y && mView[2] == width && mView[3] == height;
    constants.rings[2] = maskHere ? 1.0f : 0.0f;

    // The map's layer masks and what each layer is, so a tuft grows where the paint is grass and not where the lit
    // colour looks green (a shadow over a meadow would take the grass away).
    ID3DTextureSheet::TextureHandle maskA{};
    ID3DTextureSheet::TextureHandle maskB{};
    if (strata != nullptr && strata->mStratumMask0 != nullptr) {
      (void)strata->mStratumMask0->GetTexture(maskA);
      if (strata->mStratumMask1 != nullptr) {
        (void)strata->mStratumMask1->GetTexture(maskB);
      }
    }
    if (maskA != nullptr) {
      const CStratumMaterial* const layers[9] = {
        &strata->mLowerAlbedoTexture,
        &strata->mStratum0AlbedoTexture,
        &strata->mStratum1AlbedoTexture,
        &strata->mStratum2AlbedoTexture,
        &strata->mStratum3AlbedoTexture,
        &strata->mStratum4AlbedoTexture,
        &strata->mStratum5AlbedoTexture,
        &strata->mStratum6AlbedoTexture,
        &strata->mStratum7AlbedoTexture,
      };
      for (std::size_t index = 0U; index < 9U; ++index) {
        const float relief = layers[index]->mPath.empty() ? 0.5f : TERRAIN_LayerRelief(layers[index]->mPath);
        constants.layers[index] = relief <= 0.0f ? 1.0f : (relief >= 1.0f ? 0.0f : -1.0f);
      }
      constants.strata[0] = 1.0f;
      constants.strata[1] = static_cast<float>(std::max(field.Width() - 1, 1));
      constants.strata[2] = static_cast<float>(std::max(field.Height() - 1, 1));
      const std::string_view shader(strata->mShaderName.c_str());
      constants.strata[3] = static_cast<float>(TERRAIN_RemappedStrata(shader));
      constants.layers[9] = TERRAIN_EighthStratumIsLayer(shader) ? 1.0f : 0.0f;
      constants.layers[10] = maskB != nullptr ? 1.0f : 0.0f;
      // Once per map: how the grass reads the layers (1 grass, 0 bare, -1 the lit colour decides).
      char summary[160]{};
      (void)std::snprintf(
        summary,
        sizeof(summary),
        "shader %s, remapped 0x%02X, eighth stratum %s, layers %g %g %g %g %g %g %g %g %g",
        strata->mShaderName.c_str(),
        static_cast<unsigned>(TERRAIN_RemappedStrata(shader)),
        constants.layers[9] > 0.5f ? "a layer" : "roughness",
        constants.layers[0],
        constants.layers[1],
        constants.layers[2],
        constants.layers[3],
        constants.layers[4],
        constants.layers[5],
        constants.layers[6],
        constants.layers[7],
        constants.layers[8]
      );
      static std::string sLoggedLayers;
      if (sLoggedLayers != summary) {
        sLoggedLayers = summary;
        scfa::Logf("Grass: grows by the map's layers: %s", summary);
      }
    }

    if (tufts) {
      scfa::gal::GpuDispatch clear{};
      clear.program = mClear.get();
      clear.bindings.constants = &constants;
      clear.bindings.constantBytes = sizeof(constants);
      clear.bindings.writeBuffers[0] = mTufts.get();
      clear.bindings.writeBuffers[1] = mArgs.get();
      mDevice->DispatchGpuProgram(clear);

      // Rings round the eye, each twice as wide as the one inside it with cells twice the size, so the tufts lie about
      // as many pixels apart near and far; each ring takes the cells between the inner ring's radius and its own.
      float inner = 0.0f;
      std::uint32_t rings = 0U;
      for (std::uint32_t ring = 0U; ring < kMaxRings && inner < half; ++ring) {
        const float cell = baseCell * static_cast<float>(1U << ring);
        const float outer = std::min(cell * static_cast<float>(kRingCellsOut), half);
        const std::uint32_t side = static_cast<std::uint32_t>(std::ceil(2.0f * outer / cell)) + 1U;
        constants.grid[0] = std::floor((eyeX - outer) / cell);
        constants.grid[1] = std::floor((eyeZ - outer) / cell);
        constants.grid[2] = static_cast<float>(side);
        constants.grid[3] = cell;
        constants.look[1] = inner;
        constants.look[2] = outer;
        constants.look[3] = static_cast<float>(ring);

        scfa::gal::GpuDispatch cull{};
        cull.program = mCull.get();
        cull.bindings.constants = &constants;
        cull.bindings.constantBytes = sizeof(constants);
        cull.bindings.writeBuffers[0] = mTufts.get();
        cull.bindings.writeBuffers[1] = mArgs.get();
        cull.bindings.readBuffers[1] = mHeights.get();
        cull.bindings.readBuffers[2] = maskHere ? mMask.get() : mHeights.get();
        cull.bindings.targets[0] = &frame;
        cull.bindings.textures[1] = maskA.get();
        cull.bindings.extraTexture = maskB != nullptr ? maskB.get() : maskA.get();
        cull.bindings.readBoundDepth = true;
        cull.groupsX = (side + 7U) / 8U;
        cull.groupsY = (side + 7U) / 8U;
        mDevice->DispatchGpuProgram(cull);
        inner = outer;
        ++rings;
      }

      if (ren_GrassDebug > 0) {
        static auto sLoggedAt = std::chrono::steady_clock::time_point{};
        if (const auto now = std::chrono::steady_clock::now(); now - sLoggedAt > std::chrono::seconds(1)) {
          sLoggedAt = now;
          scfa::Logf(
            "Grass: reach %.1f, eye %.1f above the ground, %u rings out to %.1f, cells from %.3f, %.0f pixels a unit "
            "at "
            "1",
            reach,
            above,
            rings,
            inner,
            baseCell,
            pixelsPerUnit
          );
        }
      }

      scfa::gal::GpuDrawCall draw{};
      draw.program = mDraw.get();
      draw.bindings.constants = &constants;
      draw.bindings.constantBytes = sizeof(constants);
      draw.bindings.readBuffers[0] = mTufts.get();
      draw.indirectArgs = mArgs.get();
      mDevice->DrawGpuProgram(draw);
    }

    // The meadow past the tufts: a factor per pixel from the depth, the layers and the frame, then multiplied in.
    if (carpetStrength <= 0.0f || mCarpetProgram == nullptr || mCarpetDraw == nullptr) {
      return;
    }
    // one factor per 2x2 pixels
    const std::uint32_t pixels =
      ((static_cast<std::uint32_t>(width) + 1U) / 2U) * ((static_cast<std::uint32_t>(height) + 1U) / 2U);
    if (mCarpet == nullptr || mCarpetCapacity < pixels) {
      scfa::gal::GpuBufferDesc desc{};
      desc.name = "GrassCarpet";
      desc.stride = sizeof(std::uint32_t);
      desc.capacity = pixels;
      desc.shaderWrite = true;
      mCarpet = mDevice->CreateGpuBuffer(desc);
      mCarpetCapacity = (mCarpet != nullptr) ? pixels : 0U;
      if (mCarpet == nullptr) {
        return;
      }
    }
    constants.look[1] = carpetStrength;
    const scfa::gal::RenderProfileScope profile("GrassCarpet"); // FAF instrumentation
    scfa::gal::GpuDispatch carpet{};
    carpet.program = mCarpetProgram.get();
    carpet.bindings.constants = &constants;
    carpet.bindings.constantBytes = sizeof(constants);
    carpet.bindings.writeBuffers[0] = mCarpet.get();
    carpet.bindings.readBuffers[1] = mHeights.get();
    carpet.bindings.readBuffers[2] = maskHere ? mMask.get() : mHeights.get();
    carpet.bindings.targets[0] = &frame;
    carpet.bindings.textures[1] = maskA.get();
    carpet.bindings.extraTexture = maskB != nullptr ? maskB.get() : maskA.get();
    carpet.bindings.readBoundDepth = true;
    carpet.groupsX = (static_cast<std::uint32_t>(width) + 15U) / 16U; // a thread per 2x2 pixels
    carpet.groupsY = (static_cast<std::uint32_t>(height) + 15U) / 16U;
    mDevice->DispatchGpuProgram(carpet);

    scfa::gal::GpuDrawCall apply{};
    apply.program = mCarpetDraw.get();
    apply.bindings.constants = &constants;
    apply.bindings.constantBytes = sizeof(constants);
    apply.bindings.readBuffers[0] = mCarpet.get();
    apply.vertexCountPerInstance = 3U;
    apply.instanceCount = 1U;
    mDevice->DrawGpuProgram(apply);
  }
} // namespace moho
