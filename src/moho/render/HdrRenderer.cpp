// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/HdrRenderer.h"

#include <algorithm>
#include <utility>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/GpuDriven.h"
#include "scfa/gal/PipelineDefer.h"
#include "scfa/gal/RenderProfiler.h"
#include "moho/console/CConCommand.h"
#include "moho/render/HdrShader.h"
#include "moho/render/ID3DRenderTarget.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/math/IVector2.h"

namespace moho
{
  int ren_Hdr = 0;

  TConVar<int> gTConVar_ren_Hdr(
    "ren_Hdr",
    "Draw the main world view into a floating-point frame and map it to the screen with ren_HdrCurve, on Direct3D 11, "
    "12 and Vulkan: 1 on, 0 (the default) off.",
    &ren_Hdr
  );

  int ren_HdrCurve = 2;

  TConVar<int> gTConVar_ren_HdrCurve(
    "ren_HdrCurve",
    "Tone curve of ren_Hdr: 0 clamp (the 8-bit picture), 1 the ACES filmic fit, 2 (the default) roll-off (linear "
    "light below ren_HdrKnee unchanged, highlights compressed above it, so the interface drawn in the world keeps its "
    "colours).",
    &ren_HdrCurve
  );

  float ren_HdrExposure = 1.0f;

  TConVar<float> gTConVar_ren_HdrExposure(
    "ren_HdrExposure",
    "Multiplier on linear light before ren_HdrCurve, 0.05 to 8 (1 the default; the ACES fit adds its own 1.1, which "
    "keeps the mean brightness of land views about where the 8-bit picture has it).",
    &ren_HdrExposure
  );

  float ren_HdrKnee = 0.6f;

  TConVar<float> gTConVar_ren_HdrKnee(
    "ren_HdrKnee",
    "Linear light below which ren_HdrCurve 2 changes nothing (0.6 by default), 0.1 to 0.95.",
    &ren_HdrKnee
  );

  int ren_HdrUiExact = 1;

  TConVar<int> gTConVar_ren_HdrUiExact(
    "ren_HdrUiExact",
    "With ren_Hdr: the range rings, selection brackets and playable boundary keep the colours they have without "
    "ren_Hdr (1, the default), by a mask of the pixels those passes change; 0 lets them take the tone curve.",
    &ren_HdrUiExact
  );

  int ren_HdrDebug = 0;

  TConVar<int> gTConVar_ren_HdrDebug(
    "ren_HdrDebug",
    "Measuring view of ren_Hdr: 1 shows white where any channel of the frame is above 1 and black elsewhere; 0 (the "
    "default) off.",
    &ren_HdrDebug
  );

  namespace
  {
    // Render-target format token for R16G16B16A16_FLOAT (scfa/gal/backends/dxgi/DxgiFormats.cpp).
    constexpr int kFloatFrameFormat = 9;
    // B8G8R8A8_UNORM: the interface mask.
    constexpr int kMaskFormat = 2;
  } // namespace

  HdrRenderer& HdrRenderer::Get()
  {
    static HdrRenderer sRenderer;
    return sRenderer;
  }

  bool HdrRenderer::IsSupported()
  {
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    if (device == nullptr) {
      return false;
    }
    if (device != mDevice) {
      *this = HdrRenderer();
      mDevice = device;
      scfa::gal::DeviceContext* const context = device->GetDeviceContext();
      const bool modern = context != nullptr &&
        (context->mDeviceType == scfa::gal::DeviceApi::Direct3D11 ||
         context->mDeviceType == scfa::gal::DeviceApi::Direct3D12 ||
         context->mDeviceType == scfa::gal::DeviceApi::Vulkan);
      if (modern && (device->GetGpuDrivenFeatures() & scfa::gal::kGpuFeatureVertexPulling) != 0U) {
        scfa::gal::GpuProgramDesc desc{};
        desc.name = "Hdr";
        desc.source = kHdrShaderSource;
        desc.sourceBytes = sizeof(kHdrShaderSource) - 1U;
        desc.vertexEntry = "HdrVS";
        desc.pixelEntry = "HdrPS";
        desc.blend = scfa::gal::GpuBlend::Opaque;
        desc.colorWriteMask = 0x0FU; // alpha too: the glow amount and the water mask the later passes read
        desc.depthTest = false;
        desc.depthWrite = false;
        desc.cullBackFaces = false;
        desc.sampler = scfa::gal::GpuSampler::LinearClamp;
        mProgram = device->CreateGpuProgram(desc);
        desc.name = "HdrMask";
        desc.pixelEntry = "HdrMaskPS";
        mMaskProgram = device->CreateGpuProgram(desc);
        desc.name = "HdrMaskCut";
        desc.colorWriteMask = 0x0EU; // green, blue, alpha: the cut factors; red, the frame's mask, stays
        mMaskCutProgram = device->CreateGpuProgram(desc);
        desc.name = "HdrMaskAdd";
        desc.pixelEntry = "HdrMaskAddPS";
        desc.blend = scfa::gal::GpuBlend::Additive;
        desc.colorWriteMask = 0x01U;
        mMaskAddProgram = device->CreateGpuProgram(desc);
        desc.blend = scfa::gal::GpuBlend::Opaque;
        desc.name = "HdrInterfaceClamp";
        desc.pixelEntry = "HdrClampPS";
        desc.blend = scfa::gal::GpuBlend::Multiply;
        desc.colorWriteMask = 0x07U; // the glow amount in alpha stays
        mClampProgram = device->CreateGpuProgram(desc);
        desc.name = "HdrInterfaceRecut";
        desc.pixelEntry = "HdrRecutPS";
        mRecutProgram = device->CreateGpuProgram(desc);
      }
      mSupported = mProgram != nullptr;
      if (mSupported) {
        scfa::Logf("Hdr: floating-point world frame available on this renderer (ren_Hdr %d)", ren_Hdr);
      }
    }
    return mSupported;
  }

  bool HdrRenderer::EnsureTargets(
    const int width,
    const int height
  )
  {
    if (width == mWidth && height == mHeight && mScene && mCopy) {
      return true;
    }
    mWidth = width;
    mHeight = height;
    mScene.reset();
    mCopy.reset();
    mMask.reset();
    ID3DDeviceResources* const resources = D3D_GetDevice()->GetResources();
    ID3DDeviceResources::RenderTargetHandle scene{};
    resources->CreateRenderTarget(scene, width, height, kFloatFrameFormat);
    ID3DDeviceResources::RenderTargetHandle copy{};
    resources->CreateRenderTarget(copy, width, height, kFloatFrameFormat);
    mScene = scene;
    mCopy = copy;
    // The interface mask; without it the interface takes the curve like the rest of the frame.
    ID3DDeviceResources::RenderTargetHandle mask{};
    resources->CreateRenderTarget(mask, width, height, kMaskFormat);
    mMask = mask;
    if (!mScene || !mCopy) {
      scfa::Logf("Hdr: float frame %dx%d could not be created; ren_Hdr off for this device", width, height);
      mScene.reset();
      mCopy.reset();
      mSupported = false;
      return false;
    }
    return true;
  }

  bool HdrRenderer::BeginView(
    const int head,
    std::shared_ptr<CD3DRenderTarget>& frameCopy
  )
  {
    // ren_PipelineSettle: the world draws into another format from this frame on, so every world pipeline is new.
    static bool lastWanted = false;
    if ((ren_Hdr != 0) != lastWanted) {
      lastWanted = ren_Hdr != 0;
      scfa::gal::SettlePipelines();
    }
    if (mInView || ren_Hdr == 0 || head < 0 || head > 1 || !frameCopy || !IsSupported()) {
      return false;
    }
    CD3DDevice* const device = D3D_GetDevice();
    std::shared_ptr<ID3DRenderTarget>& headLock = device->mRenderTargetLocks[head];
    const int width = device->GetHeadWidth(static_cast<unsigned int>(head));
    const int height = device->GetHeadHeight(static_cast<unsigned int>(head));
    if (!headLock || width <= 0 || height <= 0 || !EnsureTargets(width, height)) {
      return false;
    }

    moho::math::Vector2i viewPos{};
    moho::math::Vector2i viewSize{};
    float viewMinZ = 0.0f;
    float viewMaxZ = 1.0f;
    device->GetView(&viewPos, &viewSize, &viewMinZ, &viewMaxZ);

    const scfa::gal::RenderProfileScope profile("HdrBegin"); // FAF instrumentation (scfa/gal/RenderProfiler.h)
    // The float frame starts as what the head holds (its clear, the interface frames under the view), converted
    // by the backend's blit, so a pass that leaves pixels untouched shows what it would have shown.
    device->SetViewRect(headLock.get(), mScene.get(), nullptr, nullptr);
    std::swap(headLock, mScene);
    std::swap(frameCopy, mCopy);
    mCopySlot = &frameCopy;
    mHead = head;
    mInView = true;

    device->SetRenderTarget2(head, false, 0, 1.0f, 0);
    device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);
    return true;
  }

  void HdrRenderer::BeginInterface()
  {
    mInterfaceBegun = false;
    if (
      !mInView || ren_HdrUiExact == 0 || std::clamp(ren_HdrCurve, 0, 2) == 0 || ren_HdrDebug != 0 || !mMask ||
      mMaskProgram == nullptr || mClampProgram == nullptr || mMaskAddProgram == nullptr || mMaskCutProgram == nullptr
    ) {
      return;
    }
    const scfa::gal::RenderProfileScope profile("HdrInterfaceCopy"); // FAF instrumentation
    CD3DDevice* const device = D3D_GetDevice();
    moho::math::Vector2i viewPos{};
    moho::math::Vector2i viewSize{};
    float viewMinZ = 0.0f;
    float viewMaxZ = 1.0f;
    device->GetView(&viewPos, &viewSize, &viewMinZ, &viewMaxZ);
    // Inside the view the head's lock holds the float frame and mScene the head itself.
    device->SetViewRect(device->mRenderTargetLocks[mHead].get(), mScene.get(), nullptr, nullptr);
    device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
    device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);
    mInterfaceBegun = true;
  }

  void HdrRenderer::EndInterface()
  {
    if (!mInterfaceBegun || !mInView) {
      mInterfaceBegun = false;
      return;
    }
    mInterfaceBegun = false;
    const scfa::gal::RenderProfileScope profile("HdrInterfaceMask"); // FAF instrumentation
    CD3DDevice* const device = D3D_GetDevice();
    std::shared_ptr<ID3DRenderTarget>& lock = device->mRenderTargetLocks[mHead];
    ID3DRenderTarget::SurfaceHandle scene{};
    (void)lock->GetSurface(scene);
    ID3DRenderTarget::SurfaceHandle before{};
    (void)mScene->GetSurface(before);
    if (!scene || !before) {
      return;
    }
    moho::math::Vector2i viewPos{};
    moho::math::Vector2i viewSize{};
    float viewMinZ = 0.0f;
    float viewMaxZ = 1.0f;
    device->GetView(&viewPos, &viewSize, &viewMinZ, &viewMaxZ);
    // The mask is drawn with the head's lock swapped for it, as BeginView swaps in the float frame.
    std::swap(lock, mMask);
    device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
    device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);
    const float constants[8] = {};
    scfa::gal::GpuDrawCall draw{};
    draw.bindings.constants = constants;
    draw.bindings.constantBytes = sizeof(constants);
    draw.bindings.targets[0] = scene.get();
    draw.bindings.targets[1] = before.get();
    draw.vertexCountPerInstance = 3U;
    draw.instanceCount = 1U;
    if (!mMaskReady) {
      // The view's first interface pass writes the whole mask.
      draw.program = mMaskProgram.get();
      mDevice->DrawGpuProgram(draw);
    } else {
      draw.program = mMaskAddProgram.get();
      mDevice->DrawGpuProgram(draw);
      draw.program = mMaskCutProgram.get();
      mDevice->DrawGpuProgram(draw);
    }
    std::swap(lock, mMask);
    device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
    device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);

    // The interface's pixels cut to 1 in the float frame, as the 8-bit head held them.
    ID3DRenderTarget::SurfaceHandle mask{};
    (void)mMask->GetSurface(mask);
    if (mask) {
      scfa::gal::GpuDrawCall clamp{};
      clamp.program = mClampProgram.get();
      clamp.bindings.constants = constants;
      clamp.bindings.constantBytes = sizeof(constants);
      clamp.bindings.targets[0] = mask.get();
      clamp.vertexCountPerInstance = 3U;
      clamp.instanceCount = 1U;
      mDevice->DrawGpuProgram(clamp);
    }
    mMaskReady = true;
  }

  void HdrRenderer::CutInterface()
  {
    if (!mInView || !mMaskReady || !mMask || mCopySlot == nullptr || !*mCopySlot || mRecutProgram == nullptr) {
      return;
    }
    const scfa::gal::RenderProfileScope profile("HdrInterfaceCut"); // FAF instrumentation
    CD3DDevice* const device = D3D_GetDevice();
    moho::math::Vector2i viewPos{};
    moho::math::Vector2i viewSize{};
    float viewMinZ = 0.0f;
    float viewMaxZ = 1.0f;
    device->GetView(&viewPos, &viewSize, &viewMinZ, &viewMaxZ);
    device->SetViewRect(device->mRenderTargetLocks[mHead].get(), mCopySlot->get(), nullptr, nullptr);
    device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
    device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);
    ID3DRenderTarget::SurfaceHandle now{};
    (void)(*mCopySlot)->GetSurface(now);
    ID3DRenderTarget::SurfaceHandle mask{};
    (void)mMask->GetSurface(mask);
    if (!now || !mask) {
      return;
    }
    const float constants[8] = {};
    scfa::gal::GpuDrawCall draw{};
    draw.program = mRecutProgram.get();
    draw.bindings.constants = constants;
    draw.bindings.constantBytes = sizeof(constants);
    draw.bindings.targets[0] = now.get();
    draw.bindings.targets[1] = mask.get();
    draw.vertexCountPerInstance = 3U;
    draw.instanceCount = 1U;
    mDevice->DrawGpuProgram(draw);
  }

  void HdrRenderer::EndView()
  {
    if (!mInView) {
      return;
    }
    mInView = false;
    mInterfaceBegun = false;
    const bool maskReady = mMaskReady;
    mMaskReady = false;
    const scfa::gal::RenderProfileScope profile("HdrToneMap"); // FAF instrumentation (scfa/gal/RenderProfiler.h)
    CD3DDevice* const device = D3D_GetDevice();
    std::swap(device->mRenderTargetLocks[mHead], mScene);
    std::swap(*mCopySlot, mCopy);
    mCopySlot = nullptr;

    moho::math::Vector2i viewPos{};
    moho::math::Vector2i viewSize{};
    float viewMinZ = 0.0f;
    float viewMaxZ = 1.0f;
    device->GetView(&viewPos, &viewSize, &viewMinZ, &viewMaxZ);
    device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
    device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);

    ID3DRenderTarget::SurfaceHandle scene{};
    (void)mScene->GetSurface(scene);
    if (!scene) {
      return;
    }
    ID3DRenderTarget::SurfaceHandle mask{};
    if (maskReady && mMask) {
      (void)mMask->GetSurface(mask);
    }
    const float constants[8] = {
      std::clamp(ren_HdrExposure, 0.05f, 8.0f),
      static_cast<float>(std::clamp(ren_HdrCurve, 0, 2)),
      ren_HdrDebug != 0 ? 1.0f : 0.0f,
      std::clamp(ren_HdrKnee, 0.1f, 0.95f),
      mask ? 1.0f : 0.0f,
      0.0f,
      0.0f,
      0.0f,
    };
    scfa::gal::GpuDrawCall draw{};
    draw.program = mProgram.get();
    draw.bindings.constants = constants;
    draw.bindings.constantBytes = sizeof(constants);
    draw.bindings.targets[0] = scene.get();
    draw.bindings.targets[1] = mask.get();
    draw.vertexCountPerInstance = 3U;
    draw.instanceCount = 1U;
    mDevice->DrawGpuProgram(draw);
  }
} // namespace moho
