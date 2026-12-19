// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation (see MsdfTextGpuRenderer.h).

#include "moho/render/font/MsdfTextGpuRenderer.h"
#include "scfa/gal/RenderProfiler.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/Effect.hpp"
#include "scfa/gal/EffectTechnique.hpp"
#include "scfa/gal/GpuDriven.h"
#include "scfa/gal/Texture.hpp"
#include "moho/console/CConCommand.h"
#include "moho/render/GpuPathSettings.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DEffectTechnique.h"
#include "moho/render/d3d/CD3DTextureBatcher.h"
#include "moho/render/textures/CD3DDynamicTextureSheet.h"

namespace moho
{
  int ren_GpuText = -1;
  bool ren_GpuUiQuads = true;
  bool gMsdfTextPending = false;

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
    float Unused;
};

struct QuadInstance
{
    float x[4];
    float y[4];
    float u[4];
    float v[4];
    uint color[4]; // ARGB
    float z;
    float pixelRange; // screen pixels covered by the distance range; 0 for an image quad
    uint kind;        // 0 image or glyph, 1 vector shape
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
    float4 image = ImageAtlas.Sample(LinearSampler, input.uv);
    float3 field = MsdfPage.Sample(LinearSampler, input.uv).rgb;
    float median = max(min(field.r, field.g), min(max(field.r, field.g), field.b));
    // A shape's uv is its local pixels; outside the branch, as derivatives need every pixel of the quad.
    float2 footprint = fwidth(input.uv);
    float4 color = input.color;
    if (input.kind == 1u)
    {
        float aa = max(length(footprint) * 0.70710678, 0.0001);
        color *= UiShapeShade(Shapes[input.shape + FirstShape], input.uv, aa);
    }
    else if (input.pixelRange > 0.0)
    {
        color.a *= saturate(input.pixelRange * (median - 0.5) + 0.5);
    }
    else
    {
        color *= image;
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
      float unused;
    };
    static_assert(sizeof(DrawConstants) % 16 == 0, "constant blocks are whole float4s");

    scfa::gal::Device* sDeviceOfResources = nullptr;
  } // namespace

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
        static const std::string source = std::string(kUiShapeHlsl) + kMsdfTextShaderSource;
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

        scfa::gal::GpuBufferDesc bufferDesc{};
        bufferDesc.name = "MsdfUiQuads";
        bufferDesc.stride = sizeof(MsdfUiQuad);
        bufferDesc.capacity = kBufferQuads;
        mBuffer = device->CreateGpuBuffer(bufferDesc);

        scfa::gal::GpuBufferDesc shapeDesc{};
        shapeDesc.name = "UiShapes";
        shapeDesc.stride = sizeof(UiShapeGpu);
        shapeDesc.capacity = kBufferShapes;
        mShapeBuffer = device->CreateGpuBuffer(shapeDesc);
      }
      mSupported = mProgram != nullptr && mBuffer != nullptr && mShapeBuffer != nullptr;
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
    const MsdfUiQuad& glyph
  )
  {
    Push(glyph);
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

    PrepareFor(batcher);
    MsdfUiQuad quad;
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
    // Quads in the batcher came first, and its Flush draws the pending list before them.
    if (!batcher.mVertices.empty()) {
      batcher.Flush();
    }
    if (mPending.size() >= kMaxPendingQuads || mPendingShapes.size() >= kMaxPendingShapes) {
      SCFA_PROFILE_COUNT("msdf.flush.cap", 1);
      Flush();
    }
    PrepareFor(batcher);

    MsdfUiQuad quad;
    const float xs[4] = {shape.mLeft, shape.mRight, shape.mRight, shape.mLeft};
    const float ys[4] = {shape.mTop, shape.mTop, shape.mBottom, shape.mBottom};
    for (int corner = 0; corner < 4; ++corner) {
      quad.mX[corner] = xs[corner];
      quad.mY[corner] = ys[corner];
      quad.mU[corner] = xs[corner] - shape.mLeft;
      quad.mV[corner] = ys[corner] - shape.mTop;
      quad.mColor[corner] = color;
    }
    quad.mKind = 1u;
    quad.mShape = static_cast<std::uint32_t>(mPendingShapes.size());
    mPendingShapes.push_back(shape.mShape);
    Push(quad);
    return true;
  }

  void MsdfTextGpuRenderer::Flush()
  {
    gMsdfTextPending = false;
    if (mPending.empty()) {
      return;
    }
    const auto count = static_cast<std::uint32_t>(mPending.size());
    // SCFA_GPU_PROFILE: one instanced draw and its quads.
    scfa::gal::CpuProfileScope profileFlush("MsdfFlush");
    SCFA_PROFILE_COUNT("msdf.quads", count);
    if (mNextQuad + count > kBufferQuads) {
      mNextQuad = 0u;
    }
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    device->UpdateGpuBuffer(*mBuffer, mNextQuad, count, mPending.data());
    const auto shapeCount = static_cast<std::uint32_t>(mPendingShapes.size());
    if (shapeCount != 0u) {
      SCFA_PROFILE_COUNT("ui.shapes", shapeCount);
      if (mNextShape + shapeCount > kBufferShapes) {
        mNextShape = 0u;
      }
      device->UpdateGpuBuffer(*mShapeBuffer, mNextShape, shapeCount, mPendingShapes.data());
    }

    // The prim batcher's atlas, with what was added to it since its last upload.
    ID3DTextureSheet::TextureHandle imageAtlas;
    if (mBatcher != nullptr && mBatcher->mTextureBatcher != nullptr) {
      const std::shared_ptr<ID3DTextureSheet> sheet = mBatcher->mTextureBatcher->GetCompositeTexture();
      if (sheet) {
        (void)sheet->GetTexture(imageAtlas);
      }
    }

    DrawConstants constants{};
    constants.composite = mComposite;
    constants.alphaMultiplier = mAlphaMultiplier;
    constants.firstInstance = mNextQuad;
    constants.firstShape = mNextShape;

    scfa::gal::GpuDrawCall call{};
    call.program = mProgram.get();
    call.bindings.constants = &constants;
    call.bindings.constantBytes = sizeof(constants);
    call.bindings.readBuffers[0] = mBuffer.get();
    call.bindings.readBuffers[1] = mShapeBuffer.get();
    // Both slots hold something: a frame can have no text yet, or no image yet.
    call.bindings.textures[0] = mPage ? mPage.get() : imageAtlas.get();
    call.bindings.textures[1] = imageAtlas ? imageAtlas.get() : mPage.get();
    call.vertexCountPerInstance = kVerticesPerQuad;
    call.instanceCount = count;
    device->DrawGpuProgram(call);

    mNextQuad += count;
    mNextShape += shapeCount;
    mPending.clear();
    mPendingShapes.clear();
  }

  void MSDF_FlushPendingTextSlow()
  {
    MsdfTextGpuRenderer::Get().Flush();
  }
} // namespace moho
