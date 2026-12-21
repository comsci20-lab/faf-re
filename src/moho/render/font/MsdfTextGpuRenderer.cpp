// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation (see MsdfTextGpuRenderer.h).

#include "moho/render/font/MsdfTextGpuRenderer.h"

#include "moho/render/d3d/PrimClip.h"
#include "scfa/gal/RenderProfiler.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <string>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/Effect.hpp"
#include "scfa/gal/EffectTechnique.hpp"
#include "scfa/gal/GpuDriven.h"
#include "scfa/gal/Texture.hpp"
#include "moho/console/CConCommand.h"
#include "moho/render/GpuPathSettings.h"
#include "moho/render/ID3DRenderTarget.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DEffectTechnique.h"
#include "moho/render/d3d/CD3DTextureBatcher.h"
#include "moho/render/textures/CD3DDynamicTextureSheet.h"
#include "moho/ui/UiVecLuaPictures.h"
#include "moho/ui/UiVecPack.h"

namespace moho
{
  int ren_GpuText = -1;
  bool ren_GpuUiQuads = true;
  bool ren_UiRasterCache = true;
  bool ren_UiStreamBuffers = true;
  bool ren_UiSlimShader = true;
  bool ren_GpuUiRgbaQuads = true;
  bool ren_UiSvgPictures = true;
  bool gMsdfTextPending = false;

  TConVar<bool> gTConVar_ren_UiSvgPictures(
    "ren_UiSvgPictures",
    "A bitmap showing a picture drawn from one of the design's SVG files draws that file from the vector pack on the "
    "GPU (1, the default) instead of the texture the CPU drew; 0 shows the texture.",
    &ren_UiSvgPictures
  );

  TConVar<bool> gTConVar_ren_GpuUiRgbaQuads(
    "ren_GpuUiRgbaQuads",
    "With ren_GpuUiQuads, quads of the uncompressed pictures' atlas join the interface's instanced draw too (1, the "
    "default), so they no longer break it into prim batcher draws; 0 draws them through the prim batcher.",
    &ren_GpuUiRgbaQuads
  );

  TConVar<bool> gTConVar_ren_UiStreamBuffers(
    "ren_UiStreamBuffers",
    "The interface's quads and shapes are written where the GPU reads them (1, the default; Direct3D 12 and Vulkan), "
    "with no copy and wait before each of its draws; 0 copies each draw's into GPU memory first. Read when the "
    "renderer starts.",
    &ren_UiStreamBuffers
  );
  TConVar<bool> gTConVar_ren_UiSlimShader(
    "ren_UiSlimShader",
    "Interface draws with no shape or picture worked out directly use a shader without that code (1, the default), "
    "which runs more pixels at once; 0 uses the full one for every draw.",
    &ren_UiSlimShader
  );

  TConVar<bool> gTConVar_ren_UiRasterCache(
    "ren_UiRasterCache",
    "Vector shapes and pictures of the interface that look the same frame to frame are drawn once into a texture by "
    "the GPU and read from it after (1, the default); 0 works each one out again every frame.",
    &ren_UiRasterCache
  );

  TConVar<int> gTConVar_ren_GpuText(
    "ren_GpuText",
    "Draw MSDF text with instanced draws from a GPU buffer instead of the prim batcher. -1 (auto, the default) "
    "turns it on where the backend has verified this path, 1 wherever it can, 0 never.",
    &ren_GpuText
  );
  TConVar<bool> gTConVar_ren_GpuUiQuads(
    "ren_GpuUiQuads",
    "With ren_GpuText, the interface's image quads join the text's instanced draw (1, the default), so a pass of the "
    "interface is one draw; 0 sends them through the prim batcher, and each change between text and images is a draw.",
    &ren_GpuUiQuads
  );

  namespace
  {
    constexpr std::uint32_t kVerticesPerQuad = 6u;
    // A ring of quads: each upload goes after the last one, so a range the GPU may still read isn't
    // overwritten until the ring comes around. 6 MB; a screen of interface is a few thousand quads.
    constexpr std::uint32_t kBufferQuads = 65536u;
    constexpr std::size_t kMaxPendingQuads = 16384u;
    // Shapes ride a ring of their own.
    constexpr std::uint32_t kBufferShapes = 16384u; // 160 bytes each: 2.5 MB
    constexpr std::size_t kMaxPendingShapes = 4096u;
    constexpr const char* kUiTechnique = "TAlphaBlendLinearSampleNoDepth";

    // TAlphaBlendLinearSampleNoDepth's pass: src-alpha/inv-src-alpha into RGB, no depth, no culling and
    // D3D9's alpha test.
    // Follows UiShape.h's kUiShapeHlsl, which declares UiShape and UiShapeShade.
    constexpr char kMsdfTextShaderSource[] = R"hlsl(
cbuffer MsdfTextConstants : register(b0)
{
    row_major float4x4 Composite; // CD3DPrimBatcher's view * projection
    float AlphaMultiplier;        // the batcher's alpha multiplier
    uint FirstInstance;           // where this draw's quads start: SV_InstanceID doesn't count a start offset
    uint FirstShape;              // where this draw's shapes start in the shape buffer
    uint CacheMode;               // 1: drawing pieces into the raster cache, as they are, nothing tinted or dropped
};

#ifdef __spirv__
[[vk::binding(11, 0)]]
#endif
Texture2D RasterCache : register(t7); // pieces drawn once (UiRasterCache.h)

#ifdef __spirv__
[[vk::binding(12, 0)]]
#endif
Texture2D RgbaAtlas : register(t8); // the prim batcher's atlas of uncompressed pictures

struct QuadInstance
{
    float x[4];
    float y[4];
    float u[4];
    float v[4];
    uint color[4]; // ARGB
    float z;
    float pixelRange; // screen pixels covered by the distance range; 0 for an image quad
    uint kind;        // 0 image or glyph, 1 vector shape, 2 vector picture, 3 a shape and 4 a picture from the cache,
                      // 5 an image from the uncompressed atlas
    uint shape;       // the shape's place among this draw's shapes
};

StructuredBuffer<QuadInstance> Instances : register(t0);
StructuredBuffer<UiShape> Shapes : register(t1);
Texture2D MsdfPage : register(t4);
Texture2D ImageAtlas : register(t5);
SamplerState LinearSampler : register(s0);

struct QuadVertex
{
    float4 position : SV_Position;
    float4 color : COLOR0;
    float2 uv : TEXCOORD0;
    float pixelRange : TEXCOORD1;
    nointerpolation uint kind : TEXCOORD2;
    nointerpolation uint shape : TEXCOORD3;
};

QuadVertex MsdfTextVS(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    // DrawQuad's two triangles: corners 0,1,2 and 2,3,0.
    static const uint kCornerOfVertex[6] = { 0, 1, 2, 2, 3, 0 };

    QuadInstance quad = Instances[instanceId + FirstInstance];
    uint corner = kCornerOfVertex[vertexId];
    uint color = quad.color[corner];

    QuadVertex output;
    output.position = mul(float4(quad.x[corner], quad.y[corner], quad.z, 1.0), Composite);
    output.color = float4((color >> 16) & 255, (color >> 8) & 255, color & 255, color >> 24) / 255.0;
    output.uv = float2(quad.u[corner], quad.v[corner]);
    output.pixelRange = quad.pixelRange;
    output.kind = quad.kind;
    output.shape = quad.shape;
    return output;
}

float4 MsdfTextPS(QuadVertex input) : SV_Target
{
    // A shape's uv is its local pixels; outside the branch, as derivatives need every pixel of the quad.
    float2 footprint = fwidth(input.uv);
    float4 color = input.color;
#ifndef SCFA_UI_SLIM
    if (input.kind == 1u)
    {
        float aa = max(length(footprint) * 0.70710678, 0.0001);
        float4 shade = UiShapeShade(Shapes[input.shape + FirstShape], input.uv, aa);
        if (CacheMode != 0u)
        {
            return shade;
        }
        color *= shade;
    }
    else if (input.kind == 2u)
    {
        // a picture's uv is in its own units, so the footprint is how many of them one pixel spans
        float aa = max(length(footprint) * 0.70710678, 0.00001);
        // a picture's pixelRange carries its stroke scale (Bitmap:SetPicture)
        float4 picture = UiVecShade(input.shape, input.uv, aa, input.color, input.pixelRange > 0.0 ? input.pixelRange : 1.0);
        if (CacheMode != 0u)
        {
            return picture;
        }
        color = float4(picture.rgb, picture.a * input.color.a);
    }
    else
#endif
    if (input.kind == 5u)
    {
        // one level, sampled the same way across the quad (kind is constant over it)
        color *= RgbaAtlas.SampleLevel(LinearSampler, input.uv, 0.0);
    }
    else if (input.kind == 3u)
    {
        // a shape as the cache holds it: its pixel centres fall on the texels' (UiRasterCache.h)
        color *= RasterCache.SampleLevel(LinearSampler, input.uv, 0.0);
    }
    else if (input.kind == 4u)
    {
        float4 cached = RasterCache.SampleLevel(LinearSampler, input.uv, 0.0);
        color = float4(cached.rgb, cached.a * input.color.a);
    }
    // Both atlases have one level and the sampler is linear without anisotropy, so SampleLevel reads what Sample
    // would; read only by the quads that use them (a glyph's or an image's), not by every pixel.
    else if (input.pixelRange > 0.0)
    {
        float3 field = MsdfPage.SampleLevel(LinearSampler, input.uv, 0.0).rgb;
        float median = max(min(field.r, field.g), min(max(field.r, field.g), field.b));
        color.a *= saturate(input.pixelRange * (median - 0.5) + 0.5);
    }
    else
    {
        color *= ImageAtlas.SampleLevel(LinearSampler, input.uv, 0.0);
    }
    color.a *= AlphaMultiplier;
    // D3D9 alpha test, AlphaFunc Greater, AlphaRef 0, on the 8-bit alpha.
    if ((uint)round(saturate(color.a) * 255.0) <= 0u)
    {
        discard;
    }
    return color;
}
)hlsl";

    struct DrawConstants
    {
      VMatrix4 composite;
      float alphaMultiplier;
      std::uint32_t firstInstance;
      std::uint32_t firstShape;
      std::uint32_t cacheMode;
    };
    static_assert(sizeof(DrawConstants) % 16 == 0, "constant blocks are whole float4s");

    scfa::gal::Device* sDeviceOfResources = nullptr;

    // B8G8R8A8_UNORM (scfa/gal/backends/dxgi/DxgiFormats.cpp): the raster cache's texture.
    constexpr int kCacheFormat = 2;

    /** The quads that cover a shape: one, one turned along a line, or four strips around a hollow frame's middle. */
    int ShapeQuads(
      const UiShapeQuad& shape,
      float (&xs)[4][4],
      float (&ys)[4][4]
    )
    {
      int count = 0;
      const auto AddRect = [&](const float l, const float t, const float r, const float b) {
        if (r > l && b > t) {
          const float x[4] = {l, r, r, l};
          const float y[4] = {t, t, b, b};
          std::copy(std::begin(x), std::end(x), xs[count]);
          std::copy(std::begin(y), std::end(y), ys[count]);
          ++count;
        }
      };
      if (shape.mOriented) {
        for (int corner = 0; corner < 4; ++corner) {
          xs[0][corner] = shape.mCorners[corner * 2];
          ys[0][corner] = shape.mCorners[corner * 2 + 1];
        }
        count = 1;
      } else if (shape.mHasHole) {
        // sharing edges, so no pixel is drawn twice or skipped
        const float* hole = shape.mHole;
        AddRect(shape.mLeft, shape.mTop, shape.mRight, hole[1]);
        AddRect(shape.mLeft, hole[3], shape.mRight, shape.mBottom);
        AddRect(shape.mLeft, hole[1], hole[0], hole[3]);
        AddRect(hole[2], hole[1], shape.mRight, hole[3]);
      } else {
        AddRect(shape.mLeft, shape.mTop, shape.mRight, shape.mBottom);
      }
      return count;
    }

    void AppendBytes(
      std::string& key,
      const void* data,
      const std::size_t bytes
    )
    {
      key.append(static_cast<const char*>(data), bytes);
    }

    void AppendFloat(
      std::string& key,
      const float value
    )
    {
      AppendBytes(key, &value, sizeof(value));
    }

    // Texels to the cache texture's clip space with the interface's own half-pixel offset (CD3DPrimBatcher::
    // SetToViewport): pixel centres fall the same way on the coordinates in both, so a piece's pixels map to texels.
    VMatrix4 CacheComposite()
    {
      const float size = static_cast<float>(UiRasterCache::kSize);
      VMatrix4 m{};
      m.r[0].x = 2.0f / size;
      m.r[1].y = -2.0f / size;
      m.r[2].z = 1.0f;
      m.r[3].x = -1.0f - 1.0f / size;
      m.r[3].y = 1.0f + 1.0f / size;
      m.r[3].w = 1.0f;
      return m;
    }

    // The cache holds pieces at their screen size: not for one a transition is scaling or moving (the batcher's
    // view matrix, UiEffectBatch), which is worked out directly.
    bool CacheableView(
      const CD3DPrimBatcher& batcher
    )
    {
      const VMatrix4 identity = VMatrix4::Identity();
      return std::memcmp(&batcher.mViewMatrix, &identity, sizeof(identity)) == 0;
    }
  } // namespace

  bool ui_RetainedDraw = true;

  TConVar<bool> gTConVar_ui_RetainedDraw(
    "ui_RetainedDraw",
    "Interface: 1 (default) queues a control's vector pieces read from the raster cache again as they were while "
    "nothing they are made from changed; 0 works them out and looks them up every frame.",
    &ui_RetainedDraw
  );

  void MsdfTextGpuRenderer::BeginRetain(
    MsdfRetained& into,
    const CD3DPrimBatcher& batcher,
    const bool fromCache
  )
  {
    into.quads.clear();
    into.tickets.clear();
    into.valid = false;
    into.clipped = batcher.HasClipRect();
    into.clip = into.clipped ? batcher.GetClipRect() : scfa::Rect2f{};
    mRetaining = &into;
    // glyphs read the atlas page, not the raster cache
    mRetainCached = !fromCache || (ren_UiRasterCache && !mCacheFailed && CacheableView(batcher));
  }

  void MsdfTextGpuRenderer::EndRetain(
    const bool drawn
  )
  {
    if (mRetaining != nullptr) {
      mRetaining->valid = drawn && mRetainCached;
    }
    mRetaining = nullptr;
  }

  bool MsdfTextGpuRenderer::Replay(
    CD3DPrimBatcher& batcher,
    MsdfRetained& retained
  )
  {
    if (!retained.valid || !IsActive() || !TechniqueAllowsQuads() || !ren_UiRasterCache || mCacheFailed) {
      return false;
    }
    if (
      !CacheableView(batcher) || batcher.HasClipRect() != retained.clipped ||
      (retained.clipped && std::memcmp(&batcher.GetClipRect(), &retained.clip, sizeof(retained.clip)) != 0)
    ) {
      return false;
    }
    for (const UiRasterCache::Ticket& ticket : retained.tickets) {
      if (!mCache.Touch(ticket)) {
        retained.valid = false;
        return false;
      }
    }
    if (retained.quads.empty()) {
      return true; // clipped or culled away when recorded, and the clip is the same
    }
    // as QueueShape and QueuePicture: what the batcher holds came first, and one record lands in one flush
    if (!batcher.mVertices.empty()) {
      batcher.Flush();
    }
    if (mPending.size() + retained.quads.size() > kMaxPendingQuads) {
      SCFA_PROFILE_COUNT("msdf.flush.cap", 1);
      Flush();
    }
    PrepareFor(batcher);
    for (const MsdfUiQuad& quad : retained.quads) {
      Push(quad);
    }
    SCFA_PROFILE_COUNT("ui.retained.quads", static_cast<double>(retained.quads.size()));
    return true;
  }

  bool MsdfTextGpuRenderer::ReplayText(
    CD3DPrimBatcher& batcher,
    const std::shared_ptr<CD3DDynamicTextureSheet>& page,
    MsdfRetained& retained
  )
  {
    if (!retained.valid || !page || !IsActive()) {
      return false;
    }
    if (
      batcher.HasClipRect() != retained.clipped ||
      (retained.clipped && std::memcmp(&batcher.GetClipRect(), &retained.clip, sizeof(retained.clip)) != 0)
    ) {
      return false;
    }
    // as RenderMsdfText: the page bound, what the batcher holds drawn first, the batcher's matrices taken
    if (!BeginString(batcher, page)) {
      return false;
    }
    for (const MsdfUiQuad& quad : retained.quads) {
      Push(quad);
    }
    SCFA_PROFILE_COUNT("ui.retained.glyphs", static_cast<double>(retained.quads.size()));
    return true;
  }

  MsdfTextGpuRenderer& MsdfTextGpuRenderer::Get()
  {
    static MsdfTextGpuRenderer sRenderer;
    return sRenderer;
  }

  bool MsdfTextGpuRenderer::IsActive()
  {
    if (!GpuPathEnabled(ren_GpuText, scfa::gal::kGpuPathMsdfText, scfa::gal::kGpuFeatureVertexPulling)) {
      return false;
    }
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    if (device == nullptr) {
      return false;
    }
    if (mInitialized && device != sDeviceOfResources) {
      // A new device: everything built on the old one is gone, and so is what was pending.
      *this = MsdfTextGpuRenderer();
      gMsdfTextPending = false;
    }
    if (!mInitialized) {
      mInitialized = true;
      sDeviceOfResources = device;
      if ((device->GetGpuDrivenFeatures() & scfa::gal::kGpuFeatureVertexPulling) != 0u) {
        static const std::string source = std::string(kUiShapeHlsl) + kUiVecHlsl + kMsdfTextShaderSource;
        scfa::gal::GpuProgramDesc desc{};
        desc.name = "MsdfText";
        desc.source = source.c_str();
        desc.sourceBytes = source.size();
        desc.vertexEntry = "MsdfTextVS";
        desc.pixelEntry = "MsdfTextPS";
        desc.blend = scfa::gal::GpuBlend::AlphaBlend;
        desc.colorWriteMask = 0x07u;
        desc.depthTest = false;
        desc.depthWrite = false;
        desc.cullBackFaces = false;
        desc.sampler = scfa::gal::GpuSampler::LinearClamp;
        mProgram = device->CreateGpuProgram(desc);
        // without the shapes' and pictures' own shading, for draws that have none worked out directly (text,
        // images and the raster cache): far fewer registers per pixel
        static const std::string slim = std::string("#define SCFA_UI_SLIM 1\n") + source;
        desc.name = "MsdfTextSlim";
        desc.source = slim.c_str();
        desc.sourceBytes = slim.size();
        mSlimProgram = device->CreateGpuProgram(desc);
        // the raster cache's: the shaders' CacheMode output written as it is, alpha too
        desc.name = "MsdfTextCache";
        desc.source = source.c_str();
        desc.sourceBytes = source.size();
        desc.blend = scfa::gal::GpuBlend::Opaque;
        desc.colorWriteMask = 0x0Fu;
        mCacheProgram = device->CreateGpuProgram(desc);

        scfa::gal::GpuBufferDesc bufferDesc{};
        bufferDesc.name = "MsdfUiQuads";
        bufferDesc.stride = sizeof(MsdfUiQuad);
        bufferDesc.capacity = kBufferQuads;
        // written each flush into the ring's next range, read in place: no copy and wait before every draw
        bufferDesc.cpuStreamed = ren_UiStreamBuffers;
        mBuffer = device->CreateGpuBuffer(bufferDesc);

        scfa::gal::GpuBufferDesc shapeDesc{};
        shapeDesc.name = "UiShapes";
        shapeDesc.stride = sizeof(UiShapeGpu);
        shapeDesc.capacity = kBufferShapes;
        shapeDesc.cpuStreamed = ren_UiStreamBuffers;
        mStreamed = ren_UiStreamBuffers;
        mShapeBuffer = device->CreateGpuBuffer(shapeDesc);

        scfa::gal::GpuBufferDesc standInDesc{};
        standInDesc.name = "UiVecStandIn";
        standInDesc.stride = sizeof(std::uint32_t);
        standInDesc.capacity = 8u;
        mVecStandIn = device->CreateGpuBuffer(standInDesc);
        if (mVecStandIn != nullptr) {
          const std::uint32_t empty[8] = {};
          device->UpdateGpuBuffer(*mVecStandIn, 0u, 8u, empty);
        }
      }
      mSupported = mProgram != nullptr && mBuffer != nullptr && mShapeBuffer != nullptr && mVecStandIn != nullptr;
      if (mSupported) {
        scfa::Logf("MSDF text: GPU-instanced path (ren_GpuText)");
      }
    }
    return mSupported;
  }

  void MsdfTextGpuRenderer::PrepareFor(
    CD3DPrimBatcher& batcher
  )
  {
    if (!mPending.empty() && (mBatcher != &batcher || mAlphaMultiplier != batcher.mAlphaMultiplier)) {
      SCFA_PROFILE_COUNT("msdf.flush.switch", 1);
      Flush();
    }
    if (mPending.empty()) {
      // The batcher's matrix setters flush what's pending, so these hold for everything added until then.
      mBatcher = &batcher;
      mComposite = VMatrix4::Multiply(batcher.mViewMatrix, batcher.mProjectionMatrix);
      mAlphaMultiplier = batcher.mAlphaMultiplier;
    }
  }

  void MsdfTextGpuRenderer::Push(
    const MsdfUiQuad& quad
  )
  {
    if (mPending.size() >= kMaxPendingQuads) {
      SCFA_PROFILE_COUNT("msdf.flush.cap", 1);
      Flush();
    }
    mPending.push_back(quad);
    if (mRetaining != nullptr) {
      mRetaining->quads.push_back(quad);
    }
    gMsdfTextPending = true;
  }

  bool MsdfTextGpuRenderer::BeginString(
    CD3DPrimBatcher& batcher,
    const std::shared_ptr<CD3DDynamicTextureSheet>& page
  )
  {
    ID3DTextureSheet::TextureHandle texture;
    (void)page->GetTexture(texture);
    if (texture.get() == nullptr) {
      return false;
    }

    // Quads in the batcher came after the pending ones, and its Flush draws those first. With no quads
    // the pending ones stay, so neighbouring strings merge.
    if (!batcher.mVertices.empty()) {
      batcher.Flush();
    }
    if (mPage.get() != texture.get()) {
      SCFA_PROFILE_COUNT("msdf.flush.switch", 1);
      Flush(); // a device reset made a new page
      mPage = texture;
    }
    PrepareFor(batcher);
    return true;
  }

  void MsdfTextGpuRenderer::AddGlyph(
    const MsdfUiQuad& glyph,
    const scfa::Rect2f* const clip
  )
  {
    if (clip == nullptr) {
      Push(glyph);
      return;
    }
    MsdfUiQuad clipped = glyph;
    if (ClipMsdfQuad(clipped, *clip)) {
      Push(clipped);
    }
  }

  bool MsdfTextGpuRenderer::QueueImageQuad(
    CD3DPrimBatcher& batcher,
    const CD3DPrimBatcher::Vertex& topLeft,
    const CD3DPrimBatcher::Vertex& topRight,
    const CD3DPrimBatcher::Vertex& bottomRight,
    const CD3DPrimBatcher::Vertex& bottomLeft
  )
  {
    if (!ren_GpuUiQuads) {
      return false;
    }
    // The record holds one Z: a world quad lying on the ground (a build footprint) would flatten to nothing.
    if (topLeft.mZ != topRight.mZ || topLeft.mZ != bottomRight.mZ || topLeft.mZ != bottomLeft.mZ) {
      return false;
    }
    if (!TechniqueAllowsQuads()) {
      return false;
    }

    // Changed in our engine implementation: the BC3 atlas (no sheet bound) or the uncompressed pictures' atlas.
    const bool rgba = batcher.mDynamicTexSheet != nullptr;
    if (
      rgba &&
      (!ren_GpuUiRgbaQuads || !batcher.mRgbaAtlas || batcher.mDynamicTexSheet != batcher.mRgbaAtlas->mDynTexSheet)
    ) {
      return false;
    }

    PrepareFor(batcher);
    MsdfUiQuad quad;
    quad.mKind = rgba ? 5u : 0u;
    const CD3DPrimBatcher::Vertex* const corners[4] = {&topLeft, &topRight, &bottomRight, &bottomLeft};
    for (int corner = 0; corner < 4; ++corner) {
      const CD3DPrimBatcher::Vertex& vertex = *corners[corner];
      quad.mX[corner] = vertex.mX;
      quad.mY[corner] = vertex.mY;
      quad.mU[corner] = batcher.mP2x + batcher.mP1x * vertex.mU;
      quad.mV[corner] = batcher.mP2y + batcher.mP1y * vertex.mV;
      quad.mColor[corner] = vertex.mColor;
    }
    quad.mZ = topLeft.mZ;
    Push(quad);
    return true;
  }

  bool MsdfTextGpuRenderer::TechniqueAllowsQuads()
  {
    CD3DDevice* const device = D3D_GetDevice();
    CD3DEffect* const effect = device != nullptr ? device->GetCurEffect() : nullptr;
    if (effect == nullptr) {
      return false;
    }
    if (mCheckedTechnique.get() != effect->mCurrentTechnique.get()) {
      mCheckedTechnique = effect->mCurrentTechnique;
      mCheckedTechniqueAllowsQuads = mCheckedTechnique && IsActive() &&
        std::strcmp(effect->mName.c_str(), "primbatcher") == 0 &&
        std::strcmp(mCheckedTechnique->GetName()->c_str(), kUiTechnique) == 0;
    }
    return mCheckedTechniqueAllowsQuads;
  }

  bool MsdfTextGpuRenderer::QueueShape(
    CD3DPrimBatcher& batcher,
    const UiShapeQuad& shape,
    const std::uint32_t color
  )
  {
    if (!IsActive() || !TechniqueAllowsQuads()) {
      return false;
    }
    float xs[4][4];
    float ys[4][4];
    const int quads = ShapeQuads(shape, xs, ys);
    // culled by the batcher's clip rectangle: done, so DrawShapeLayers doesn't fall back to pictures
    bool shown = quads != 0 && !batcher.HasClipRect();
    for (int q = 0; q < quads && !shown; ++q) {
      MsdfUiQuad probe;
      for (int corner = 0; corner < 4; ++corner) {
        probe.mX[corner] = xs[q][corner];
        probe.mY[corner] = ys[q][corner];
      }
      shown = ClipMsdfQuad(probe, batcher.GetClipRect());
    }
    if (!shown) {
      return true;
    }
    // Quads in the batcher came first, and its Flush draws the pending list before them.
    if (!batcher.mVertices.empty()) {
      batcher.Flush();
    }
    // up to four quads for one shape: they must all land in the same flush as the shape they read
    if (mPending.size() + 4u > kMaxPendingQuads || mPendingShapes.size() >= kMaxPendingShapes) {
      SCFA_PROFILE_COUNT("msdf.flush.cap", 1);
      Flush();
    }
    PrepareFor(batcher);
    float minX = xs[0][0], minY = ys[0][0], maxX = minX, maxY = minY;
    float area = 0.0f; // the screen area the pixel shader runs over
    for (int q = 0; q < quads; ++q) {
      for (int corner = 0; corner < 4; ++corner) {
        minX = std::min(minX, xs[q][corner]);
        maxX = std::max(maxX, xs[q][corner]);
        minY = std::min(minY, ys[q][corner]);
        maxY = std::max(maxY, ys[q][corner]);
      }
      // half the cross product of the diagonals: any quad's area, turned or not
      area +=
        0.5f * std::fabs((xs[q][2] - xs[q][0]) * (ys[q][3] - ys[q][1]) - (xs[q][3] - xs[q][1]) * (ys[q][2] - ys[q][0]));
    }
    const float originX = std::floor(minX);
    const float originY = std::floor(minY);

    // The raster cache: the shape as the shader reads it and where its quads fall against whole pixels name it.
    UiRasterCache::Slot slot;
    UiRasterCache::Ticket ticket;
    bool queue = false;
    bool cached = false;
    if (ren_UiRasterCache && !mCacheFailed && CacheableView(batcher)) {
      mCacheKey.assign(1, 's');
      AppendBytes(mCacheKey, &shape.mShape, sizeof(shape.mShape));
      AppendFloat(mCacheKey, shape.mLeft - originX);
      AppendFloat(mCacheKey, shape.mTop - originY);
      for (int q = 0; q < quads; ++q) {
        for (int corner = 0; corner < 4; ++corner) {
          AppendFloat(mCacheKey, xs[q][corner] - originX);
          AppendFloat(mCacheKey, ys[q][corner] - originY);
        }
      }
      const int w = static_cast<int>(std::ceil(maxX) - originX);
      const int h = static_cast<int>(std::ceil(maxY) - originY);
      cached = mCache.Find(mCacheKey, w, h, slot, queue, mRetaining != nullptr ? &ticket : nullptr);
    }
    if (mRetaining != nullptr) {
      if (cached) {
        mRetaining->tickets.push_back(ticket);
      } else {
        mRetainCached = false;
      }
    }

    const auto shapeIndex = static_cast<std::uint32_t>(mPendingShapes.size());
    const float texel = 1.0f / static_cast<float>(UiRasterCache::kSize);
    for (int q = 0; q < quads; ++q) {
      MsdfUiQuad quad;
      for (int corner = 0; corner < 4; ++corner) {
        quad.mX[corner] = xs[q][corner];
        quad.mY[corner] = ys[q][corner];
        if (cached) {
          // the same pixel of the piece in the cache, whole texels away: both passes put a pixel's centre half way
          // across a coordinate (CacheComposite), as a texel's is
          quad.mU[corner] = (xs[q][corner] - originX + static_cast<float>(slot.x)) * texel;
          quad.mV[corner] = (ys[q][corner] - originY + static_cast<float>(slot.y)) * texel;
        } else {
          quad.mU[corner] = xs[q][corner] - shape.mLeft;
          quad.mV[corner] = ys[q][corner] - shape.mTop;
        }
        quad.mColor[corner] = color;
      }
      quad.mKind = cached ? 3u : 1u;
      quad.mShape = shapeIndex;
      // cut to the clip rectangle, its uv with it (both the shape's and the cache's are linear in the position)
      if (!batcher.HasClipRect() || ClipMsdfQuad(quad, batcher.GetClipRect())) {
        Push(quad);
      }
    }
    if (cached) {
      SCFA_PROFILE_COUNT("ui.cache.hits", 1);
      return true;
    }
    mPendingShapes.push_back(shape.mShape);
    mPendingDirect = true;
    // SCFA_GPU_PROFILE: the area worked out directly (overdraw included), lines apart
    SCFA_PROFILE_COUNT("ui.shapes.pixels", area);
    if ((shape.mShape.mKind & 255u) == static_cast<std::uint32_t>(UiShapeKind::Line)) {
      SCFA_PROFILE_COUNT("ui.shapes.linepixels", area);
    }
    if (queue) {
      CacheJob job;
      job.shape = shape;
      job.color = color;
      job.originX = originX;
      job.originY = originY;
      mCache.QueueDraw(mCacheKey, static_cast<std::uint32_t>(mCacheJobs.size()));
      mCacheJobs.push_back(job);
    }
    return true;
  }

  bool MsdfTextGpuRenderer::UploadVecPacks(
    const UiVecPack& pack
  )
  {
    // one buffer: the file pack as it is, its header's spare word naming where the Lua-made pictures' pack starts
    // after it; that second pack is rewritten in place when it changes, the buffer made again when it outgrows it
    const std::uint32_t luaGeneration = UI_LuaVecGeneration();
    const bool fileChanged = mVecGeneration != UI_VecPackGeneration() || !mVecBuffer;
    if (!fileChanged && luaGeneration == mLuaGeneration) {
      return true;
    }
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    const std::span<const std::uint8_t> bytes = pack.Bytes();
    const auto fileWords = static_cast<std::uint32_t>(bytes.size() / sizeof(std::uint32_t));
    std::shared_ptr<const UiVecPack> lua = UI_LuaVecPack();
    const auto luaWords = lua ? static_cast<std::uint32_t>(lua->Bytes().size() / sizeof(std::uint32_t)) : 0u;
    Flush(); // pending pictures read the old packs
    if (fileChanged || fileWords + luaWords > mVecCapacity) {
      scfa::gal::GpuBufferDesc desc{};
      desc.name = "UiVecPack";
      desc.stride = sizeof(std::uint32_t);
      desc.capacity = fileWords + std::max<std::uint32_t>(luaWords * 2u, 16384u);
      mVecBuffer = device->CreateGpuBuffer(desc);
      if (!mVecBuffer) {
        mVecCapacity = 0u;
        return false;
      }
      mVecCapacity = desc.capacity;
      // one upload of the whole region (overlapping updates of one buffer needn't land in the order they're made)
      std::vector<std::uint32_t> words(fileWords);
      std::memcpy(words.data(), bytes.data(), static_cast<std::size_t>(fileWords) * sizeof(std::uint32_t));
      words[7] = fileWords;
      device->UpdateGpuBuffer(*mVecBuffer, 0u, fileWords, words.data());
      mVecGeneration = UI_VecPackGeneration();
      SCFA_PROFILE_COUNT("ui.vecpack.uploads", 1);
    }
    if (luaWords > 0u) {
      device->UpdateGpuBuffer(*mVecBuffer, fileWords, luaWords, lua->Bytes().data());
      SCFA_PROFILE_COUNT("ui.vecpack.lua.uploads", 1);
    }
    mLuaPack = std::move(lua);
    mLuaGeneration = luaGeneration;
    return true;
  }

  namespace
  {
    // A picture quad's corners (top left, top right, bottom right, bottom left) in picture units: the part `uv` of
    // its view box. Added in our engine implementation.
    void PictureCorners(
      const float box[4],
      const float uv[4],
      float us[4],
      float vs[4]
    )
    {
      const float u0 = box[0] + box[2] * uv[0];
      const float u1 = box[0] + box[2] * uv[2];
      const float v0 = box[1] + box[3] * uv[1];
      const float v1 = box[1] + box[3] * uv[3];
      us[0] = u0;
      us[1] = u1;
      us[2] = u1;
      us[3] = u0;
      vs[0] = v0;
      vs[1] = v0;
      vs[2] = v1;
      vs[3] = v1;
    }
  } // namespace

  bool MsdfTextGpuRenderer::QueuePicture(
    CD3DPrimBatcher& batcher,
    const std::uint32_t picture,
    const float left,
    const float top,
    const float right,
    const float bottom,
    const std::uint32_t color,
    const float strokeScale,
    const std::uint32_t luaSerial,
    const float* const uv
  )
  {
    static constexpr float kWhole[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const float* const part = uv != nullptr ? uv : kWhole;
    if (!IsActive() || !TechniqueAllowsQuads() || !(right > left) || !(bottom > top)) {
      return false;
    }
    const std::shared_ptr<const UiVecPack> pack = UI_GetVecPack();
    if (!pack || (luaSerial == 0u && picture >= pack->Pictures().size()) || !UploadVecPacks(*pack)) {
      return false;
    }
    // a Lua-made picture: its index in their pack as it is on the GPU now; cached under its serial, never reused
    const UiVecPicture* record = nullptr;
    std::uint32_t shaderPicture = picture;
    std::uint32_t cacheId = picture;
    if (luaSerial != 0u) {
      const int index = mLuaPack ? UI_LuaVecIndex(luaSerial) : -1;
      if (index < 0 || static_cast<std::size_t>(index) >= mLuaPack->Pictures().size()) {
        return false;
      }
      record = &mLuaPack->Pictures()[static_cast<std::size_t>(index)];
      shaderPicture = kUiVecLuaBit | static_cast<std::uint32_t>(index);
      cacheId = kUiVecLuaBit | luaSerial;
    } else {
      record = &pack->Pictures()[picture];
    }
    if (!batcher.mVertices.empty()) {
      batcher.Flush();
    }
    if (mPending.size() >= kMaxPendingQuads) {
      SCFA_PROFILE_COUNT("msdf.flush.cap", 1);
      Flush();
    }
    PrepareFor(batcher);

    const float originX = std::floor(left);
    const float originY = std::floor(top);
    UiRasterCache::Slot slot;
    UiRasterCache::Ticket ticket;
    bool queue = false;
    bool cached = false;
    if (ren_UiRasterCache && !mCacheFailed && CacheableView(batcher)) {
      // the picture, its colour (not its alpha, which is applied when it is read) and where it falls on the pixels
      mCacheKey.assign(1, 'p');
      const std::uint32_t rgb = color & 0x00FFFFFFu;
      AppendBytes(mCacheKey, &cacheId, sizeof(cacheId));
      AppendBytes(mCacheKey, &rgb, sizeof(rgb));
      AppendFloat(mCacheKey, strokeScale);
      AppendFloat(mCacheKey, left - originX);
      AppendFloat(mCacheKey, top - originY);
      AppendFloat(mCacheKey, right - originX);
      AppendFloat(mCacheKey, bottom - originY);
      for (int k = 0; k < 4; ++k) {
        AppendFloat(mCacheKey, part[k]);
      }
      const int w = static_cast<int>(std::ceil(right) - originX);
      const int h = static_cast<int>(std::ceil(bottom) - originY);
      cached = mCache.Find(mCacheKey, w, h, slot, queue, mRetaining != nullptr ? &ticket : nullptr);
    }
    if (mRetaining != nullptr) {
      if (cached) {
        mRetaining->tickets.push_back(ticket);
      } else {
        mRetainCached = false;
      }
    }

    MsdfUiQuad quad;
    const float xs[4] = {left, right, right, left};
    const float ys[4] = {top, top, bottom, bottom};
    float us[4];
    float vs[4];
    PictureCorners(record->mViewBox, part, us, vs);
    const float texel = 1.0f / static_cast<float>(UiRasterCache::kSize);
    for (int corner = 0; corner < 4; ++corner) {
      quad.mX[corner] = xs[corner];
      quad.mY[corner] = ys[corner];
      quad.mU[corner] = cached ? (xs[corner] - originX + static_cast<float>(slot.x)) * texel : us[corner];
      quad.mV[corner] = cached ? (ys[corner] - originY + static_cast<float>(slot.y)) * texel : vs[corner];
      quad.mColor[corner] = color;
    }
    quad.mKind = cached ? 4u : 2u;
    quad.mShape = shaderPicture;
    quad.mPixelRange = strokeScale;
    if (batcher.HasClipRect() && !ClipMsdfQuad(quad, batcher.GetClipRect())) {
      return true; // clipped away, but drawn as far as the caller is concerned
    }
    mPendingDirect = mPendingDirect || !cached;
    if (cached) {
      SCFA_PROFILE_COUNT("ui.cache.pictures", 1);
    } else {
      SCFA_PROFILE_COUNT("ui.pictures", 1);
    }
    Push(quad);
    if (queue) {
      CacheJob job;
      job.picture = true;
      job.pictureIndex = shaderPicture;
      job.luaSerial = luaSerial;
      job.strokeScale = strokeScale;
      job.color = color | 0xFF000000u; // drawn opaque into the cache: the alpha is the bitmap's, applied on reading
      job.rect[0] = left;
      job.rect[1] = top;
      job.rect[2] = right;
      job.rect[3] = bottom;
      std::copy_n(part, 4, job.uv);
      job.originX = originX;
      job.originY = originY;
      mCache.QueueDraw(mCacheKey, static_cast<std::uint32_t>(mCacheJobs.size()));
      mCacheJobs.push_back(job);
    }
    return true;
  }

  void MsdfTextGpuRenderer::Flush()
  {
    gMsdfTextPending = false;
    if (mPending.empty()) {
      return;
    }
    // the slim shader when nothing pending works a shape or picture out (a failed slim build: the full one)
    scfa::gal::GpuProgram* const program =
      (mPendingDirect || mSlimProgram == nullptr || !ren_UiSlimShader) ? mProgram.get() : mSlimProgram.get();
    if (program == mSlimProgram.get()) {
      SCFA_PROFILE_COUNT("msdf.flush.slim", 1);
    }
    DrawPending(program, mComposite, mAlphaMultiplier, 0u);
  }

  void MsdfTextGpuRenderer::DrawPending(
    scfa::gal::GpuProgram* const program,
    const VMatrix4& composite,
    const float alpha,
    const std::uint32_t cacheMode
  )
  {
    const auto count = static_cast<std::uint32_t>(mPending.size());
    const auto shapeCount = static_cast<std::uint32_t>(mPendingShapes.size());
    // SCFA_GPU_PROFILE: one instanced draw and its quads.
    scfa::gal::CpuProfileScope profileFlush("MsdfFlush");
    SCFA_PROFILE_COUNT("msdf.quads", count);
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();

    // Streamed rings are written in place, so a write must not reach what this frame or one still in flight
    // reads: what those frames used (with a tail skipped at a wrap) plus this write has to fit in the ring.
    // Otherwise this draw goes through rings copied into GPU memory, which the GPU orders itself.
    const std::uint32_t skipQuads = mNextQuad + count > kBufferQuads ? kBufferQuads - mNextQuad : 0u;
    const std::uint32_t skipShapes = mNextShape + shapeCount > kBufferShapes ? kBufferShapes - mNextShape : 0u;
    std::uint64_t usedQuads = static_cast<std::uint64_t>(count) + skipQuads;
    std::uint64_t usedShapes = static_cast<std::uint64_t>(shapeCount) + skipShapes;
    for (int frame = 0; frame < kStreamFrames; ++frame) {
      usedQuads += mFrameQuads[frame];
      usedShapes += mFrameShapes[frame];
    }
    const bool stream = !mStreamed || (usedQuads <= kBufferQuads && usedShapes <= kBufferShapes);
    if (!stream && !mCopiedBuffer) {
      scfa::gal::GpuBufferDesc desc{};
      desc.name = "MsdfUiQuadsCopied";
      desc.stride = sizeof(MsdfUiQuad);
      desc.capacity = kBufferQuads;
      mCopiedBuffer = device->CreateGpuBuffer(desc);
      desc.name = "UiShapesCopied";
      desc.stride = sizeof(UiShapeGpu);
      desc.capacity = kBufferShapes;
      mCopiedShapeBuffer = device->CreateGpuBuffer(desc);
    }
    const bool copied = !stream && mCopiedBuffer && mCopiedShapeBuffer;
    if (!stream) {
      SCFA_PROFILE_COUNT("msdf.stream.full", 1);
    }
    scfa::gal::GpuBuffer& quadBuffer = copied ? *mCopiedBuffer : *mBuffer;
    scfa::gal::GpuBuffer& shapeBuffer = copied ? *mCopiedShapeBuffer : *mShapeBuffer;
    std::uint32_t& nextQuad = copied ? mCopiedNextQuad : mNextQuad;
    std::uint32_t& nextShape = copied ? mCopiedNextShape : mNextShape;
    if (!copied && mStreamed) {
      mFrameQuads[mFrameSlot] += count + skipQuads;
      mFrameShapes[mFrameSlot] += shapeCount + skipShapes;
    }
    if (nextQuad + count > kBufferQuads) {
      nextQuad = 0u;
    }
    device->UpdateGpuBuffer(quadBuffer, nextQuad, count, mPending.data());
    if (shapeCount != 0u) {
      SCFA_PROFILE_COUNT("ui.shapes", shapeCount);
      if (nextShape + shapeCount > kBufferShapes) {
        nextShape = 0u;
      }
      device->UpdateGpuBuffer(shapeBuffer, nextShape, shapeCount, mPendingShapes.data());
    }

    // The prim batcher's atlases, with what was added to them since their last upload; the cache's pieces read none.
    ID3DTextureSheet::TextureHandle imageAtlas;
    ID3DTextureSheet::TextureHandle rgbaAtlas;
    if (cacheMode == 0u && mBatcher != nullptr && mBatcher->mTextureBatcher != nullptr) {
      const std::shared_ptr<ID3DTextureSheet> sheet = mBatcher->mTextureBatcher->GetCompositeTexture();
      if (sheet) {
        (void)sheet->GetTexture(imageAtlas);
      }
      if (mBatcher->mRgbaAtlas && mBatcher->mRgbaAtlas->mDynTexSheet) {
        if (const std::shared_ptr<ID3DTextureSheet> rgbaSheet = mBatcher->mRgbaAtlas->GetCompositeTexture()) {
          (void)rgbaSheet->GetTexture(rgbaAtlas);
        }
      }
    }

    DrawConstants constants{};
    constants.composite = composite;
    constants.alphaMultiplier = alpha;
    constants.firstInstance = nextQuad;
    constants.firstShape = nextShape;
    constants.cacheMode = cacheMode;

    scfa::gal::GpuDrawCall call{};
    call.program = program;
    call.bindings.constants = &constants;
    call.bindings.constantBytes = sizeof(constants);
    call.bindings.readBuffers[0] = &quadBuffer;
    call.bindings.readBuffers[1] = &shapeBuffer;
    call.bindings.readBuffers[2] = mVecBuffer ? mVecBuffer.get() : mVecStandIn.get();
    // Both slots hold something: a frame can have no text yet, or no image yet.
    call.bindings.textures[0] = mPage ? mPage.get() : imageAtlas.get();
    call.bindings.textures[1] = imageAtlas ? imageAtlas.get() : mPage.get();
    // the cache is read by the interface's draws, never by the one drawing into it
    call.bindings.extraTarget = cacheMode == 0u ? mCacheSurface.get() : nullptr;
    call.bindings.extraTexture = rgbaAtlas.get();
    call.vertexCountPerInstance = kVerticesPerQuad;
    call.instanceCount = count;
    device->DrawGpuProgram(call);

    nextQuad += count;
    nextShape += shapeCount;
    mPending.clear();
    mPendingShapes.clear();
    mPendingDirect = false;
  }

  void MsdfTextGpuRenderer::DrawRasterCache(
    const int head
  )
  {
    // IsActive starts afresh on a new device, so nothing made on the old one is drawn with
    if (!mInitialized || !IsActive()) {
      return;
    }
    bool startedOver = false;
    const std::vector<UiRasterCache::Queued>& queued = mCache.Place(startedOver);
    if (startedOver) {
      SCFA_PROFILE_COUNT("ui.cache.startover", 1);
    }
    if (queued.empty() || !ren_UiRasterCache || mCacheFailed || mCacheProgram == nullptr) {
      mCache.Drawn();
      mCacheJobs.clear();
      if (!ren_UiRasterCache && mCache.Size() != 0u) {
        mCache.Clear(); // turned off: what it held may be stale when it is turned on again
      }
      return;
    }
    const scfa::gal::CpuProfileScope profile("UiCacheDraw");
    Flush();
    // the packs as they are now, before any job looks a Lua-made picture up (an upload draws what is pending)
    if (const std::shared_ptr<const UiVecPack> pack = UI_GetVecPack()) {
      (void)UploadVecPacks(*pack);
    }
    bool fresh = false;
    if (!mCacheTarget) {
      ID3DDeviceResources::RenderTargetHandle created{};
      D3D_GetDevice()->GetResources()->CreateRenderTarget(
        created, UiRasterCache::kSize, UiRasterCache::kSize, kCacheFormat
      );
      mCacheTarget = created;
      if (mCacheTarget) {
        (void)mCacheTarget->GetSurface(mCacheSurface);
      }
      if (!mCacheSurface) {
        scfa::Logf(
          "UI raster cache: its %dx%d texture could not be made; pieces are drawn directly",
          UiRasterCache::kSize,
          UiRasterCache::kSize
        );
        mCacheFailed = true;
        mCacheTarget.reset();
        mCache.Clear();
        mCacheJobs.clear();
        return;
      }
      fresh = true;
    }

    CD3DDevice* const d3d = D3D_GetDevice();
    moho::math::Vector2i savedPos{};
    moho::math::Vector2i savedSize{};
    float savedMinZ = 0.0f;
    float savedMaxZ = 1.0f;
    d3d->GetView(&savedPos, &savedSize, &savedMinZ, &savedMaxZ);
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    const std::shared_ptr<scfa::gal::DepthStencilTarget> noDepth;
    const scfa::gal::OutputContext target(mCacheSurface, noDepth);
    device->ClearTarget(&target);
    if (fresh) {
      device->Clear(true, false, false, 0u, 1.0f, 0);
    }
    moho::math::Vector2i origin{0, 0};
    moho::math::Vector2i size{UiRasterCache::kSize, UiRasterCache::kSize};
    d3d->SetViewport(&origin, &size, 0.0f, 1.0f);

    const VMatrix4 composite = CacheComposite();
    std::uint32_t drawn = 0u;
    for (const UiRasterCache::Queued& item : queued) {
      if (item.slot.w <= 0 || item.payload >= mCacheJobs.size()) {
        continue;
      }
      if (mPending.size() + 4u > kMaxPendingQuads || mPendingShapes.size() >= kMaxPendingShapes) {
        DrawPending(mCacheProgram.get(), composite, 1.0f, 1u);
      }
      const CacheJob& job = mCacheJobs[item.payload];
      // the piece's pixels moved by whole texels into its slot; its shading reads what it read on the screen
      const float dx = static_cast<float>(item.slot.x) - job.originX;
      const float dy = static_cast<float>(item.slot.y) - job.originY;
      if (job.picture) {
        const std::shared_ptr<const UiVecPack> pack = UI_GetVecPack();
        // a Lua-made picture is found again by its serial: its index may have moved since the job was queued
        std::uint32_t shaderPicture = job.pictureIndex;
        const UiVecPicture* record = nullptr;
        if (job.luaSerial != 0u) {
          const int index = mLuaPack ? UI_LuaVecIndex(job.luaSerial) : -1;
          if (index < 0 || static_cast<std::size_t>(index) >= mLuaPack->Pictures().size()) {
            continue;
          }
          record = &mLuaPack->Pictures()[static_cast<std::size_t>(index)];
          shaderPicture = kUiVecLuaBit | static_cast<std::uint32_t>(index);
        } else if (pack && job.pictureIndex < pack->Pictures().size()) {
          record = &pack->Pictures()[job.pictureIndex];
        } else {
          continue;
        }
        const float xs[4] = {job.rect[0], job.rect[2], job.rect[2], job.rect[0]};
        const float ys[4] = {job.rect[1], job.rect[1], job.rect[3], job.rect[3]};
        float us[4];
        float vs[4];
        PictureCorners(record->mViewBox, job.uv, us, vs);
        MsdfUiQuad quad;
        for (int corner = 0; corner < 4; ++corner) {
          quad.mX[corner] = xs[corner] + dx;
          quad.mY[corner] = ys[corner] + dy;
          quad.mU[corner] = us[corner];
          quad.mV[corner] = vs[corner];
          quad.mColor[corner] = job.color;
        }
        quad.mKind = 2u;
        quad.mShape = shaderPicture;
        quad.mPixelRange = job.strokeScale;
        mPending.push_back(quad);
      } else {
        float xs[4][4];
        float ys[4][4];
        const int quads = ShapeQuads(job.shape, xs, ys);
        const auto shapeIndex = static_cast<std::uint32_t>(mPendingShapes.size());
        mPendingShapes.push_back(job.shape.mShape);
        for (int q = 0; q < quads; ++q) {
          MsdfUiQuad quad;
          for (int corner = 0; corner < 4; ++corner) {
            quad.mX[corner] = xs[q][corner] + dx;
            quad.mY[corner] = ys[q][corner] + dy;
            quad.mU[corner] = xs[q][corner] - job.shape.mLeft;
            quad.mV[corner] = ys[q][corner] - job.shape.mTop;
            quad.mColor[corner] = 0xFFFFFFFFu;
          }
          quad.mKind = 1u;
          quad.mShape = shapeIndex;
          mPending.push_back(quad);
        }
      }
      ++drawn;
    }
    if (!mPending.empty()) {
      DrawPending(mCacheProgram.get(), composite, 1.0f, 1u);
    }
    SCFA_PROFILE_COUNT("ui.cache.drawn", drawn);

    d3d->SetRenderTarget2(head, false, 0, 1.0f, 0);
    d3d->SetViewport(&savedPos, &savedSize, savedMinZ, savedMaxZ);
    mCache.Drawn();
    mCacheJobs.clear();
  }

  void MSDF_FlushPendingTextSlow()
  {
    MsdfTextGpuRenderer::Get().Flush();
  }

  void MsdfTextGpuRenderer::FramePresented()
  {
    mFrameSlot = (mFrameSlot + 1) % kStreamFrames;
    mFrameQuads[mFrameSlot] = 0u;
    mFrameShapes[mFrameSlot] = 0u;
  }

  void MSDF_FramePresented()
  {
    MsdfTextGpuRenderer::Get().FramePresented();
  }

  void MSDF_DrawRasterCache(
    const int head
  )
  {
    MsdfTextGpuRenderer::Get().DrawRasterCache(head);
  }
} // namespace moho
