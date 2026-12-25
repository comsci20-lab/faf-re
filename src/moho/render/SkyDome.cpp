// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/SkyDome.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>

#include "legacy/containers/Vector.h"
#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/BinaryWriter.h"
#include "scfa/gal/DrawContext.hpp"
#include "scfa/gal/DrawIndexedContext.hpp"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/IndexBufferContext.hpp"
#include "scfa/gal/VertexBufferContext.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/Effect.hpp"
#include "scfa/gal/EffectTechnique.hpp"
#include "scfa/gal/EffectVariable.hpp"
#include "scfa/gal/IndexBuffer.hpp"
#include "scfa/gal/VertexBuffer.hpp"
#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/camera/GeomCamera3.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DEffectTechnique.h"
#include "moho/render/d3d/CD3DVertexFormat.h"
#include "moho/render/d3d/RD3DTextureResource.h"
#include "moho/render/environment/Environment.h"
#include "moho/resource/CResourceWatcher.h"
#include "moho/resource/ResourceManager.h"
#include "moho/sim/MapFileLimits.h"
#include "scfa/core/utils/Logging.h"

namespace
{
  constexpr std::int32_t kDefaultDomeWidth = 16;
  constexpr std::int32_t kDefaultDomeHeight = 6;

  struct SkyDomeVertex
  {
    float x;
    float y;
    float z;
    float u;
    float v;
  };

  static_assert(sizeof(SkyDomeVertex) == 0x14, "SkyDomeVertex size must be 0x14");

  [[maybe_unused]] constexpr float kHalfPi = 1.5707964f;
  constexpr float kTwoPi = 6.2831855f;

  constexpr std::array<float, 8> kDecalBillboardQuadVertices = {
    -1.0f,
    1.0f,
    -1.0f,
    -1.0f,
    1.0f,
    1.0f,
    1.0f,
    -1.0f,
  };

  constexpr std::array<std::int16_t, 6> kDecalQuadIndices = {
    0,
    1,
    2,
    2,
    1,
    3,
  };

  // ---------------------------------------------------------------------------
  // Static cirrus runtime table (0x50 bytes / 20 float lanes) copied verbatim
  // into SkyDome::mCirrusData by SetupHorizonAndCirrus.
  constexpr std::array<float, 20> kSkyDomeCirrusRuntimeTable = {
    0.00428f,     0.0030100001f, 0.55000001f, 0.53288001f, -0.84618998f,  0.00191f,     0.00164f,
    0.090000004f, 0.96638f,      0.25713f,    0.00119f,    0.0060000001f, 0.15000001f,  0.15816f,
    0.98741001f,  0.0026400001f, 0.0011f,     0.30000001f, -0.59482002f,  -0.80386001f,
  };
} // namespace

namespace moho
{
  /**
   * Initializes all sky dome rendering state to defaults — horizon/sky colors, texture paths, zero-initialized
   * shared_ptr resource handles, and copies static cirrus data.
   */
  SkyDome::SkyDome()
    : mHorizonLookupPath("/textures/environment/horizonLookup.dds")
    , mCirrusTexPath("/textures/environment/cirrus000.dds")
  {}

  /**
   * Restores the cirrus multiplier lane to `1.8f`, copies direction components, drops any previous cirrus texture
   * reference, and records the new cirrus texture path.
   */
  void SkyDome::SetCirrusContext(
    const float speed,
    const moho::math::Vector3f& direction,
    const fa::string& texturePath
  )
  {
    (void)speed;
    mCirrusMultiplier = 1.8f;
    mCirrusColor_R = direction.x;
    mCirrusColor_G = direction.y;
    mCirrusColor_B = direction.z;
    mCirrusTex.reset();
    mCirrusTexPath.reset_and_assign(texturePath);
  }

  /**
   * Clears the retained dome vertex-buffer handle, writes the incoming dome origin/shape lanes, and restores default
   * tessellation lanes (`16x6`) plus the default start-angle lane (`1.2566371f`).
   */
  void SkyDome::ResetDomeShape(
    const moho::math::Vector3f& domeOrigin,
    const float domeHeight,
    const float domeRadius
  ) noexcept
  {
    mDomeVertBuf.reset();
    mDomeOrigin = domeOrigin;
    mDomeShapeParams.x = domeHeight;
    mDomeShapeParams.y = domeRadius;
    mDomeShapeParams.z = 1.2566371f;
    mWidth = kDefaultDomeWidth;
    mHeight = kDefaultDomeHeight;
  }

  /**
   * Clears the retained horizon-lookup texture handle, writes the incoming horizon size lane, and stores the horizon
   * and sky colour vectors.
   */
  void SkyDome::ResetHorizonContext(
    const moho::math::Vector3f& skyColor,
    const float horizonSize,
    const moho::math::Vector3f& horizonColor,
    const fa::string& horizonLookupPath
  ) noexcept
  {
    (void)horizonLookupPath;

    mHorizonLookupTex.reset();
    mHorizonSize = horizonSize;
    mHorizonColor = horizonColor;
    mSkyColor = skyColor;
  }

  /**
   * Reconfigures the dome shape (origin/elevation/radius) and default tessellation, restores the horizon colour/size
   * and sky colour with a transient horizon-lookup path string, restores the fixed cirrus colour/texture context.
   */
  void SkyDome::SetupHorizonAndCirrus(
    const moho::math::Vector3f& domeOrigin,
    const float waterElevation,
    const float domeRadius
  )
  {
    ResetDomeShape(domeOrigin, waterElevation, domeRadius);

    // Horizon + sky colour context. The horizon-lookup path is built here (heap
    // side effect preserved) and released after the horizon lane is written; it
    // is not consumed by the horizon setup itself.
    {
      const fa::string horizonLookupPath("/textures/environment/horizonLookup.dds");
      ResetHorizonContext(
        moho::math::Vector3f{0.25999999f, 0.46000001f, 0.58999997f}, // sky colour
        domeRadius * 0.15360001f,                                    // horizon size
        moho::math::Vector3f{0.81000000f, 0.74000001f, 0.63999999f}, // horizon colour
        horizonLookupPath
      );
    }

    // Cirrus context: fixed colour vector + cirrus texture path.
    {
      const fa::string cirrusTexturePath("/textures/environment/cirrus001_512.dds");
      SetCirrusContext(
        0.0f,                                                        // speed lane (ignored)
        moho::math::Vector3f{1.39000000f, 0.75999999f, 0.49000001f}, // cirrus colour
        cirrusTexturePath
      );
    }

    // qmemcpy(0x50): install the static cirrus table.
    std::memcpy(mCirrusData, kSkyDomeCirrusRuntimeTable.data(), sizeof(mCirrusData));
  }

  /**
   * Loads all textures, creates the dome vertex format, builds dome and decal
   * vertex/index buffers from the current sky parameters.
   */
  void SkyDome::CreateRenderAbility()
  {
    CreateTextures();
    CreateDomeFormat();
    CreateDomeVertexBuffer(mDomeShapeParams.x, mDomeShapeParams.y, mDomeShapeParams.z, mWidth, mHeight);
    CreateDomeIndexBuffer(mWidth, mHeight);
    CreateDecalFormat();
    CreateDecalVertexBuffers();
    CreateDecalIndexBuffer();
  }

  /**
   * Tears the dome down: releases the sky resources through `Reset`, empties the decal upload list and frees its
   * sentinel.
   */
  SkyDome::~SkyDome()
  {
    Reset();
  }

  /**
   * Clears all retained sky-dome GPU resources, zeros dome index/vertex
   * counters, and marks the runtime for a full rebuild.
   */
  void SkyDome::Reset()
  {
    mCloudsTexture = {};
    mHorizonLookupTex = {};
    mCirrusTex = {};
    mDecalVertBuf3 = {};
    mDecalFormat2 = {};
    mDecalTex3 = {};
    mDecalTex2 = {};
    mDecalTex1 = {};
    mDecalVertBuf2 = {};
    mDecalFormat1 = {};
    mAtmosphereTex = {};
    mAtmosphereTex2 = {};
    mDecalIndexBuf = {};
    mDecalVertBuf1 = {};
    mDomeFormat = {};
    mDomeVertBuf = {};
    mDomeIndexBuf = {};
    mDomeVertexCount = 0;
    mDomeIndexCount = 0;
    mNeedsRebuild = true;
  }

  /**
   * Reads the sky block of a `.scmap`: dome placement and shape, the horizon and sky gradient, the three cloud-texture
   * paths, a run of packed cloud records that become the decal-upload list.
   */
  void SkyDome::Load(
    unsigned int,
    scfa::BinaryReader& reader
  )
  {
    Reset();

    mDomeOrigin = reader.ReadFloats<moho::math::Vector3f>();
    reader.ReadExact(mDomeShapeParams.x);
    reader.ReadExact(mDomeShapeParams.y);
    reader.ReadExact(mDomeShapeParams.z);
    reader.ReadExact(mWidth);
    reader.ReadExact(mHeight);
    if (!MAP_IsSkyMesh(mWidth, mHeight)) {
      scfa::Warnf("The map's sky says it has %d by %d parts; the usual ones are used", mWidth, mHeight);
      mWidth = kDefaultDomeWidth;
      mHeight = kDefaultDomeHeight;
    }
    reader.ReadExact(mHorizonSize);
    mHorizonColor = reader.ReadFloats<moho::math::Vector3f>();
    mSkyColor = reader.ReadFloats<moho::math::Vector3f>();
    reader.ReadExact(mHorizonBlend);

    fa::string scratch;
    reader.ReadString(&scratch);
    mAtmosphereTexPath.assign(scratch, 0u, 0xFFFFFFFFu);
    reader.ReadString(&scratch);
    mAtmosphereTexPath2.assign(scratch, 0u, 0xFFFFFFFFu);

    // Cumulus records, appended to the upload list in file order. The list is
    // the sentinel-headed one the constructor built, so each record links in
    // ahead of the sentinel and the count is the list size the decal draw
    // reads back.
    std::int32_t cloudRecordCount = 0;
    reader.ReadExact(cloudRecordCount);
    for (std::int32_t record = 0; record < cloudRecordCount; ++record) {
      SkyDomeDecalVertices vertices{};
      reader.Read(vertices.mBytes, sizeof(vertices.mBytes));
      if (mDecalUploads.size() < kMaxSkyClouds) {
        mDecalUploads.push_back(vertices);
      }
    }

    reader.ReadString(&scratch);
    mDecalTexPath1.assign(scratch, 0u, 0xFFFFFFFFu);
    reader.ReadString(&scratch);
    mDecalTexPath2.assign(scratch, 0u, 0xFFFFFFFFu);
    reader.ReadString(&scratch);
    mDecalTexPath3.assign(scratch, 0u, 0xFFFFFFFFu);

    reader.ReadExact(mCirrusMultiplier);
    reader.ReadExact(mCirrusColor_R);
    reader.ReadExact(mCirrusColor_G);
    reader.ReadExact(mCirrusColor_B);
    reader.ReadString(&scratch);
    mCirrusTexPath.assign(scratch, 0u, 0xFFFFFFFFu);

    // A layer count the reader consumes and ignores: the four cirrus layer
    // records that follow are a fixed-size block either way.
    std::int32_t discardedCirrusLayerCount = 0;
    reader.ReadExact(discardedCirrusLayerCount);

    constexpr std::size_t kCirrusLayerRecordSize = 20u;
    constexpr std::size_t kCirrusLayerCount = sizeof(mCirrusData) / kCirrusLayerRecordSize;
    for (std::size_t layer = 0; layer < kCirrusLayerCount; ++layer) {
      reader.Read(mCirrusData + layer * kCirrusLayerRecordSize, kCirrusLayerRecordSize);
    }
  }

  /**
   * Writes the sky block of a `.scmap` back out, field for field in the order `SkyDome::Load` reads it: dome placement
   * and shape, the horizon and sky gradient, the two atmosphere texture paths, the decal-upload run.
   */
  void SkyDome::Save(
    scfa::BinaryWriter& writer
  )
  {
    writer.WriteFloats(mDomeOrigin);
    writer.Write(mDomeShapeParams.x);
    writer.Write(mDomeShapeParams.y);
    writer.Write(mDomeShapeParams.z);
    writer.Write(mWidth);
    writer.Write(mHeight);
    writer.Write(mHorizonSize);
    writer.WriteFloats(mHorizonColor);
    writer.WriteFloats(mSkyColor);
    writer.Write(mHorizonBlend);

    writer.WriteString(mAtmosphereTexPath);
    writer.WriteString(mAtmosphereTexPath2);

    // The decal-upload run: the live list size, then each node's 40-byte vertex
    // payload in list order.
    writer.Write(static_cast<std::int32_t>(mDecalUploads.size()));
    for (const SkyDomeDecalVertices& vertices : mDecalUploads) {
      writer.Write(vertices.mBytes, sizeof(vertices.mBytes));
    }

    writer.WriteString(mDecalTexPath1);
    writer.WriteString(mDecalTexPath2);
    writer.WriteString(mDecalTexPath3);

    writer.Write(mCirrusMultiplier);
    writer.Write(mCirrusColor_R);
    writer.Write(mCirrusColor_G);
    writer.Write(mCirrusColor_B);
    writer.WriteString(mCirrusTexPath);

    constexpr std::size_t kCirrusLayerRecordSize = 20u;
    constexpr std::size_t kCirrusLayerCount = sizeof(mCirrusData) / kCirrusLayerRecordSize;
    writer.Write(static_cast<std::int32_t>(kCirrusLayerCount));
    for (std::size_t layer = 0; layer < kCirrusLayerCount; ++layer) {
      writer.Write(mCirrusData + layer * kCirrusLayerRecordSize, kCirrusLayerRecordSize);
    }
  }

  /**
   * Releases sky texture resource handles used by runtime sky layers.
   */
  void SkyDome::OnResourceChanged(
    const scfa::StrArg
  )
  {
    mDecalUploads.clear();
    mHorizonLookupTex = {};
    mCirrusTex = {};
    mDecalTex3 = {};
    mDecalTex1 = {};
    mDecalTex2 = {};
    mAtmosphereTex = {};
    mAtmosphereTex2 = {};
  }

  /**
   * Looks up the "sky" shader effect from the active D3D device resources.
   */
  std::shared_ptr<scfa::gal::Effect> SkyDome::GetEffect()
  {
    (void)D3D_GetDevice()->GetResources()->FindEffect("sky");
    return {};
  }

  /**
   * Loads all seven sky-dome textures (atmosphere albedo/glow, horizon lookup, cirrus, and the three cumulus/decal ramp
   * textures) from the active D3D device resources and stores each resolved base GAL texture into the matching texture.
   */
  void SkyDome::CreateTextures()
  {
    // Skip if all anchor texture lanes are already resolved.
    if (mAtmosphereTex && mAtmosphereTex2 && mCirrusTex && mHorizonLookupTex) {
      return;
    }

    // Drop the watches from the previous load before registering new ones.
    CResourceWatcher* const watcher = this;
    if (!mWatches.empty()) {
      RES_GetResourceManager()->DetachWatcher(watcher);
    }

    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device->GetResources();

    // Each texture: resolve the resource by path (with fallback), then extract
    // its base GAL texture into the destination lane.
    const auto loadTexture = [&](const fa::string& path, std::shared_ptr<scfa::gal::Texture>& lane) {
      ID3DDeviceResources::TextureResourceHandle textureResource;
      // Changed in our engine implementation: a map whose sky names no texture gets the fallback texture straight away.
      if (path.empty()) {
        resources->GetTexture(textureResource, "/textures/engine/b_fails_to_load.dds", nullptr, true);
      } else {
        resources->GetTexture(textureResource, path.c_str(), watcher, true);
      }
      textureResource->GetTexture(lane);
    };

    loadTexture(mAtmosphereTexPath, mAtmosphereTex);
    loadTexture(mHorizonLookupPath, mHorizonLookupTex);
    loadTexture(mAtmosphereTexPath2, mAtmosphereTex2);
    loadTexture(mDecalTexPath3, mDecalTex3);
    loadTexture(mDecalTexPath1, mDecalTex1);
    loadTexture(mDecalTexPath2, mDecalTex2);
    loadTexture(mCirrusTexPath, mCirrusTex);
  }

  /**
   * Creates one dome vertex-format descriptor (format token `3`) when it is
   * not already present.
   */
  void SkyDome::CreateDomeFormat()
  {
    if (!mDomeFormat) {
      mDomeFormat = std::shared_ptr<CD3DVertexFormat>(new CD3DVertexFormat(3U));
    }
  }

  /**
   * Creates the two sky-decal vertex-format descriptors (format tokens `20`
   * and `21`) when they are not already present.
   */
  void SkyDome::CreateDecalFormat()
  {
    if (!mDecalFormat1) {
      mDecalFormat1 = std::shared_ptr<CD3DVertexFormat>(new CD3DVertexFormat(20U));
      mDecalFormat2 = std::shared_ptr<CD3DVertexFormat>(new CD3DVertexFormat(21U));
    }
  }

  /**
   * Creates and fills the sky dome vertex buffer from polar rings and one apex
   * vertex, using the serialized dome origin/shape parameters.
   */
  void SkyDome::CreateDomeVertexBuffer(
    const float verticalOffset,
    const float domeRadius,
    const float startAngleRadians,
    const int widthSegments,
    const int heightSegments
  )
  {
    if (mDomeVertBuf) {
      return;
    }

    const float invWidth = 1.0f / static_cast<float>(widthSegments);
    const float verticalStep = (kHalfPi - startAngleRadians) / static_cast<float>(heightSegments);
    const float radiusDivCos = domeRadius / std::cos(startAngleRadians);
    const float baseHeight = radiusDivCos * std::sin(startAngleRadians);

    auto* const device = scfa::gal::Device::GetInstance();
    const int widthPlusOne = widthSegments + 1;
    mDomeVertexCount = (heightSegments * widthPlusOne) + 1;

    scfa::gal::VertexBufferContext context{};
    context.vertexCount_ = static_cast<std::uint32_t>(mDomeVertexCount);
    context.stride_ = sizeof(SkyDomeVertex);
    context.type_ = 1u;
    context.usage_ = 1u;
    mDomeVertBuf = device->CreateVertexBuffer(&context);

    auto* const vertices =
      static_cast<SkyDomeVertex*>(mDomeVertBuf->Lock(0u, 0u, static_cast<scfa::gal::MohoD3DLockFlags>(0)));

    int vertexWriteIndex = 0;
    for (int row = 0; row < heightSegments; ++row) {
      const float rowAngle = startAngleRadians + (static_cast<float>(row) * verticalStep);
      const float ringRadius = std::cos(rowAngle) * radiusDivCos;
      const float ringHeight = (std::sin(rowAngle) * radiusDivCos) - baseHeight;

      for (int column = 0; column < widthPlusOne; ++column) {
        const float azimuth = (static_cast<float>(column) * invWidth) * kTwoPi;
        SkyDomeVertex& vertex = vertices[vertexWriteIndex++];
        vertex.x = (std::cos(azimuth) * ringRadius) + mDomeOrigin.x;
        vertex.y = ringHeight + mDomeOrigin.y + verticalOffset;
        vertex.z = (std::sin(azimuth) * ringRadius) + mDomeOrigin.z;
        vertex.u = azimuth;
        vertex.v = 0.0f;
      }
    }

    SkyDomeVertex& apex = vertices[vertexWriteIndex];
    apex.x = mDomeOrigin.x;
    apex.y = (radiusDivCos - baseHeight) + mDomeOrigin.y + verticalOffset;
    apex.z = mDomeOrigin.z;
    apex.u = 0.0f;
    apex.v = 0.0f;

    mDomeVertBuf->Unlock();
  }

  /**
   * Creates one 16-bit index buffer for dome strips and one apex fan.
   */
  void SkyDome::CreateDomeIndexBuffer(
    const int widthSegments,
    const int heightSegments
  )
  {
    if (mDomeIndexBuf) {
      return;
    }

    auto* const device = scfa::gal::Device::GetInstance();
    mDomeIndexCount = widthSegments * ((6 * (heightSegments - 1)) + 3);

    scfa::gal::IndexBufferContext context{};
    context.size_ = static_cast<std::uint32_t>(mDomeIndexCount);
    context.format_ = 1u;
    context.type_ = 1u;
    mDomeIndexBuf = device->CreateIndexBuffer(&context);

    std::int16_t* const indices = mDomeIndexBuf->Lock(0u, 0u, static_cast<scfa::gal::MohoD3DLockFlags>(0));
    int writeIndex = 0;

    for (int ring = 0; ring < heightSegments - 1; ++ring) {
      const int base = ring * (widthSegments + 1);
      std::int16_t topLeft = static_cast<std::int16_t>(base + 1);
      std::int16_t topRight = static_cast<std::int16_t>(base + widthSegments + 1);
      std::int16_t bottomRight = static_cast<std::int16_t>(base + widthSegments + 2);

      for (int column = 0; column < widthSegments; ++column) {
        const std::int16_t bottomLeft = static_cast<std::int16_t>(base + column);
        indices[writeIndex++] = topLeft;
        indices[writeIndex++] = topRight;
        indices[writeIndex++] = bottomLeft;
        indices[writeIndex++] = topRight;
        indices[writeIndex++] = topLeft;
        indices[writeIndex++] = bottomRight;
        ++topLeft;
        ++topRight;
        ++bottomRight;
      }
    }

    const int capBase = (heightSegments - 1) * (widthSegments + 1);
    for (int column = 0; column < widthSegments; ++column) {
      indices[writeIndex++] = static_cast<std::int16_t>(capBase + column + 1);
      indices[writeIndex++] = static_cast<std::int16_t>(mDomeVertexCount - 1);
      indices[writeIndex++] = static_cast<std::int16_t>(capBase + column);
    }

    mDomeIndexBuf->Unlock();
  }

  /**
   * Creates three decal vertex buffers and seeds the first one with the static
   * billboard quad coordinates used by sky decal rendering.
   */
  void SkyDome::CreateDecalVertexBuffers()
  {
    if (mDecalVertBuf1 && mDecalVertBuf2) {
      return;
    }

    auto* const device = scfa::gal::Device::GetInstance();

    scfa::gal::VertexBufferContext quadContext{};
    quadContext.vertexCount_ = 4u;
    quadContext.stride_ = 8u;
    quadContext.type_ = 2u;
    quadContext.usage_ = 1u;
    mDecalVertBuf1 = device->CreateVertexBuffer(&quadContext);

    void* const quadVertices = mDecalVertBuf1->Lock(0u, 0u, static_cast<scfa::gal::MohoD3DLockFlags>(0));
    // Raw GPU upload: static billboard quad vertex blob into the locked buffer.
    std::copy(
      kDecalBillboardQuadVertices.begin(), kDecalBillboardQuadVertices.end(), static_cast<float*>(quadVertices)
    );
    mDecalVertBuf1->Unlock();

    scfa::gal::VertexBufferContext cumulusContext{};
    cumulusContext.vertexCount_ = static_cast<std::uint32_t>(kMaxSkyClouds);
    cumulusContext.stride_ = 40u;
    cumulusContext.type_ = 3u;
    cumulusContext.usage_ = 2u;
    mDecalVertBuf2 = device->CreateVertexBuffer(&cumulusContext);

    scfa::gal::VertexBufferContext cirrusContext{};
    cirrusContext.vertexCount_ = 10000u;
    cirrusContext.stride_ = 60u;
    cirrusContext.type_ = 3u;
    cirrusContext.usage_ = 2u;
    mDecalVertBuf3 = device->CreateVertexBuffer(&cirrusContext);
  }

  /**
   * Creates and fills the static six-index quad list used by decal rendering.
   */
  void SkyDome::CreateDecalIndexBuffer()
  {
    if (mDecalIndexBuf) {
      return;
    }

    auto* const device = scfa::gal::Device::GetInstance();

    scfa::gal::IndexBufferContext context{};
    context.size_ = 6u;
    context.format_ = 1u;
    context.type_ = 1u;
    mDecalIndexBuf = device->CreateIndexBuffer(&context);

    std::int16_t* const indices = mDecalIndexBuf->Lock(0u, 0u, static_cast<scfa::gal::MohoD3DLockFlags>(0));
    // Raw GPU upload: static quad index blob into the locked buffer.
    std::copy(kDecalQuadIndices.begin(), kDecalQuadIndices.end(), indices);
    mDecalIndexBuf->Unlock();
  }

  /**
   * Uploads queued sky-decal vertex records to the dynamic decal vertex
   * buffer and clears the pending rebuild latch.
   */
  void SkyDome::UpdateDecalBuffer()
  {
    if (!mNeedsRebuild) {
      return;
    }

    std::uint8_t* writeCursor =
      static_cast<std::uint8_t*>(mDecalVertBuf2->Lock(0u, 0u, static_cast<scfa::gal::MohoD3DLockFlags>(0)));

    for (const SkyDomeDecalVertices& vertices : mDecalUploads) {
      // Raw GPU upload: per-decal vertex blob into the locked dynamic buffer.
      std::copy(std::begin(vertices.mBytes), std::end(vertices.mBytes), writeCursor);
      writeCursor += sizeof(vertices.mBytes);
    }

    mDecalVertBuf2->Unlock();
    mNeedsRebuild = false;
  }

  namespace
  {
    /**
     * Resolves the concrete D3D9 "sky" effect the render passes drive. This is the body of `SkyDome::GetEffect`:
     * `D3D_GetDevice()->GetResources()->FindEffect("sky")->GetBaseEffect()`.
     */
    [[nodiscard]] std::shared_ptr<scfa::gal::Effect> ResolveSkyEffect()
    {
      moho::CD3DEffect* const skyEffect = moho::D3D_GetDevice()->GetResources()->FindEffect("sky");
      return skyEffect->GetBaseEffect();
    }
  } // namespace

  /**
   * Binds the dome vertex format/vertex buffer/index buffer on the active GAL device, then iterates each pass of the
   * supplied technique issuing one indexed dome draw per pass.
   */
  void SkyDome::RenderDomeUsing(
    std::shared_ptr<scfa::gal::EffectTechnique> technique
  )
  {
    auto* const device = scfa::gal::Device::GetInstance();
    scfa::gal::EffectTechnique* const techniqueImpl = technique.get();

    device->SetVertexDeclaration(mDomeFormat->mFormat);
    device->SetVertexBuffer(0u, mDomeVertBuf, 1, 0);
    device->SetBufferIndices(mDomeIndexBuf);

    const unsigned int passCount = static_cast<unsigned int>(techniqueImpl->BeginTechnique());
    for (unsigned int pass = 0; pass < passCount; ++pass) {
      techniqueImpl->BeginPass(static_cast<int>(pass));
      scfa::gal::DrawIndexedContext drawContext(
        scfa::gal::DrawContext::TOPOLOGY_TRIANGLELIST, mDomeVertexCount, mDomeIndexCount, 0, 0
      );
      device->DrawIndexedPrimitive(&drawContext);
      techniqueImpl->EndPass();
    }
    techniqueImpl->EndTechnique();
  }

  /**
   * Selects the "Atmosphere" technique on the sky effect, feeds the camera view position/projection plus the horizon
   * begin/end, horizon/sky colors, and horizon lookup texture, then renders the dome with that technique.
   */
  void SkyDome::RenderAtmosphere(
    const GeomCamera3& cam
  )
  {
    std::shared_ptr<scfa::gal::Effect> effect = ResolveSkyEffect();
    std::shared_ptr<scfa::gal::EffectTechnique> technique = effect->GetTechnique("Atmosphere");

    const Vector4f& cameraPosition = cam.inverseView.r[3];
    const float viewPosition[3] = {cameraPosition.x, cameraPosition.y, cameraPosition.z};
    effect->GetVariable("viewPosition")->SetValue(viewPosition, sizeof(viewPosition));
    effect->GetVariable("viewProjMatrix")->SetMatrix4x4(&cam.viewProjection);
    effect->GetVariable("horizonBegin")->SetFloat(mDomeShapeParams.x);
    effect->GetVariable("horizonEnd")->SetFloat(mHorizonSize + mDomeShapeParams.x);
    // Added in our engine implementation (docs/modding/MAP_ENVIRONMENT.md): the sky takes the hour's light too.
    const float* const hour = Environment::Get().DisplayTint();
    const float horizonColor[3] = {mHorizonColor.x * hour[0], mHorizonColor.y * hour[1], mHorizonColor.z * hour[2]};
    const float skyColor[3] = {mSkyColor.x * hour[0], mSkyColor.y * hour[1], mSkyColor.z * hour[2]};
    effect->GetVariable("horizonColor")->SetValue(horizonColor, sizeof(horizonColor));
    effect->GetVariable("skyColor")->SetValue(skyColor, sizeof(skyColor));
    effect->GetVariable("horizonLookup")->SetTexture(mHorizonLookupTex);

    RenderDomeUsing(technique);
  }

  /**
   * Selects the "Cirrus" technique, feeds the animation tick/interpolant lanes, the camera position/projection, cirrus
   * multiplier/color, cirrus texture, and the packed cirrus parameter block, then renders the dome with that technique.
   */
  void SkyDome::RenderCirrus(
    const int tick,
    const float interpolant,
    const GeomCamera3& cam
  )
  {
    std::shared_ptr<scfa::gal::Effect> effect = ResolveSkyEffect();
    std::shared_ptr<scfa::gal::EffectTechnique> technique = effect->GetTechnique("Cirrus");

    effect->GetVariable("tick")->SetInt(tick);
    effect->GetVariable("interpolant")->SetFloat(interpolant);

    const Vector4f& cameraPosition = cam.inverseView.r[3];
    const float viewPosition[3] = {cameraPosition.x, cameraPosition.y, cameraPosition.z};
    effect->GetVariable("viewPosition")->SetValue(viewPosition, sizeof(viewPosition));
    effect->GetVariable("viewProjMatrix")->SetMatrix4x4(&cam.viewProjection);
    effect->GetVariable("cirrusMultiplier")->SetFloat(mCirrusMultiplier);
    const float* const hour = Environment::Get().DisplayTint();
    const float cirrusColor[3] = {mCirrusColor_R * hour[0], mCirrusColor_G * hour[1], mCirrusColor_B * hour[2]};
    effect->GetVariable("cirrusColor")->SetValue(cirrusColor, sizeof(cirrusColor));
    effect->GetVariable("cirrusTexture")->SetTexture(mCirrusTex);
    effect->GetVariable("aCirrus")->SetValue(mCirrusData, sizeof(mCirrusData));

    RenderDomeUsing(technique);
  }

  /**
   * When cumulus instance records exist, uploads them to the instanced cumulus vertex stream, selects the "Cumulus"
   * technique, binds the quad/instance/ index streams plus the cumulus dispersion/light ramp and cumulus textures.
   */
  void SkyDome::RenderCumulus(
    const int head,
    const float deltaFrame,
    const GeomCamera3& cam,
    const fa::vector<CumulusVertex>& cumulusVertices
  )
  {
    (void)head;
    (void)deltaFrame;

    const std::size_t cloudCount = cumulusVertices.size();
    if (cloudCount == 0) {
      return;
    }

    auto* const device = scfa::gal::Device::GetInstance();
    std::shared_ptr<scfa::gal::Effect> effect = ResolveSkyEffect();
    std::shared_ptr<scfa::gal::EffectTechnique> technique = effect->GetTechnique("Cumulus");

    // Upload the per-cloud instance records into the instanced cumulus stream.
    void* const instanceData = mDecalVertBuf3->Lock(0u, 0u, static_cast<scfa::gal::MohoD3DLockFlags>(0));
    // Raw GPU upload: instance vertex blob into the locked stream.
    std::copy_n(cumulusVertices.data(), cloudCount, static_cast<CumulusVertex*>(instanceData));
    mDecalVertBuf3->Unlock();

    device->SetVertexDeclaration(mDecalFormat2->mFormat);
    device->SetVertexBuffer(0u, mDecalVertBuf1, static_cast<int>(cloudCount), 0);
    device->SetVertexBuffer(1u, mDecalVertBuf3, 1, 0);
    device->SetBufferIndices(mDecalIndexBuf);

    const float viewRightVec[3] = {cam.view.r[0].x, cam.view.r[1].x, cam.view.r[2].x};
    effect->GetVariable("viewRight")->SetValue(viewRightVec, sizeof(viewRightVec));

    const float viewUpVec[3] = {cam.view.r[0].y, cam.view.r[1].y, cam.view.r[2].y};
    effect->GetVariable("viewUp")->SetValue(viewUpVec, sizeof(viewUpVec));

    const Vector4f& cameraPosition = cam.inverseView.r[3];
    const float viewPosition[3] = {cameraPosition.x, cameraPosition.y, cameraPosition.z};
    effect->GetVariable("viewPosition")->SetValue(viewPosition, sizeof(viewPosition));
    effect->GetVariable("viewProjMatrix")->SetMatrix4x4(&cam.viewProjection);

    effect->GetVariable("cumulusDispersionRamp")->SetTexture(mDecalTex2);
    effect->GetVariable("cumulusLightRamp")->SetTexture(mDecalTex1);
    effect->GetVariable("cumulusTexture")->SetTexture(mDecalTex3);

    const unsigned int passCount = static_cast<unsigned int>(technique->BeginTechnique());
    for (unsigned int pass = 0; pass < passCount; ++pass) {
      technique->BeginPass(static_cast<int>(pass));
      scfa::gal::DrawIndexedContext drawContext(scfa::gal::DrawContext::TOPOLOGY_TRIANGLELIST, 4, 6, 0, 0);
      device->DrawIndexedPrimitive(&drawContext);
      technique->EndPass();
    }
    technique->EndTechnique();
  }

  /**
   * When decal records and both decal textures exist, flushes the decal upload buffer, selects the "Decal" technique,
   * binds the decal billboard/instance/ index streams plus albedo/glow textures and the glow multiplier.
   */
  void SkyDome::RenderDecals(
    const GeomCamera3& cam
  )
  {
    if (mDecalUploads.empty() || !mAtmosphereTex || !mAtmosphereTex2) {
      return;
    }

    UpdateDecalBuffer();

    auto* const device = scfa::gal::Device::GetInstance();
    std::shared_ptr<scfa::gal::Effect> effect = ResolveSkyEffect();
    std::shared_ptr<scfa::gal::EffectTechnique> technique = effect->GetTechnique("Decal");

    device->SetVertexDeclaration(mDecalFormat1->mFormat);
    device->SetVertexBuffer(0u, mDecalVertBuf1, static_cast<int>(mDecalUploads.size()), 0);
    device->SetVertexBuffer(1u, mDecalVertBuf2, 1, 0);
    device->SetBufferIndices(mDecalIndexBuf);

    const float viewRightVec[3] = {cam.view.r[0].x, cam.view.r[1].x, cam.view.r[2].x};
    effect->GetVariable("viewRight")->SetValue(viewRightVec, sizeof(viewRightVec));

    const float viewUpVec[3] = {cam.view.r[0].y, cam.view.r[1].y, cam.view.r[2].y};
    effect->GetVariable("viewUp")->SetValue(viewUpVec, sizeof(viewUpVec));

    const Vector4f& cameraPosition = cam.inverseView.r[3];
    const float viewPosition[3] = {cameraPosition.x, cameraPosition.y, cameraPosition.z};
    effect->GetVariable("viewPosition")->SetValue(viewPosition, sizeof(viewPosition));
    effect->GetVariable("viewProjMatrix")->SetMatrix4x4(&cam.viewProjection);
    effect->GetVariable("decalGlowMultiplier")->SetFloat(mHorizonBlend);
    effect->GetVariable("decalAlbedoTexture")->SetTexture(mAtmosphereTex);
    effect->GetVariable("decalGlowTexture")->SetTexture(mAtmosphereTex2);

    const unsigned int passCount = static_cast<unsigned int>(technique->BeginTechnique());
    for (unsigned int pass = 0; pass < passCount; ++pass) {
      technique->BeginPass(static_cast<int>(pass));
      scfa::gal::DrawIndexedContext drawContext(scfa::gal::DrawContext::TOPOLOGY_TRIANGLELIST, 4, 6, 0, 0);
      device->DrawIndexedPrimitive(&drawContext);
      technique->EndPass();
    }
    technique->EndTechnique();
  }
} // namespace moho
