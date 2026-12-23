// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/render/HdrRenderer.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/GpuDriven.h"
#include "scfa/gal/PipelineDefer.h"
#include "scfa/gal/RenderProfiler.h"
#include "moho/console/CConCommand.h"
#include "moho/render/HdrShader.h"
#include "moho/render/WideBloomRenderer.h"
#include "moho/render/WideBloomShader.h"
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

  int ren_HdrAutoExposure = 0;

  TConVar<int> gTConVar_ren_HdrAutoExposure(
    "ren_HdrAutoExposure",
    "With ren_Hdr: 1 meters each frame's brightness and eases the exposure toward ren_HdrAutoKey over about a second, "
    "within ren_HdrAutoMin to ren_HdrAutoMax, on top of ren_HdrExposure (Direct3D 11, 12 and Vulkan); 0 (the default) "
    "off.",
    &ren_HdrAutoExposure
  );

  float ren_HdrAutoKey = 0.1f;

  TConVar<float> gTConVar_ren_HdrAutoKey(
    "ren_HdrAutoKey",
    "ren_HdrAutoExposure: the linear brightness a frame's log average is brought to (0.1 the default), 0.01 to 0.5.",
    &ren_HdrAutoKey
  );

  float ren_HdrAutoMin = 1.0f;

  TConVar<float> gTConVar_ren_HdrAutoMin(
    "ren_HdrAutoMin",
    "ren_HdrAutoExposure: the lowest exposure it sets (1 the default: it only brightens murky frames and leaves bright "
    "maps, and snow tuned for the curve, as they are), 0.1 to 1.",
    &ren_HdrAutoMin
  );

  float ren_HdrAutoMax = 4.0f;

  TConVar<float> gTConVar_ren_HdrAutoMax(
    "ren_HdrAutoMax",
    "ren_HdrAutoExposure: the highest exposure it sets (4 the default), 1 to 8.",
    &ren_HdrAutoMax
  );

  float ren_HdrBloom = 0.0f;

  TConVar<float> gTConVar_ren_HdrBloom(
    "ren_HdrBloom",
    "With ren_Hdr and the wide bloom (ren_BloomWide, Direct3D 12 and Vulkan): the strength of the glow spread from the "
    "light above white, added before the tone curve, 0 to 4; 0 (the default) off. Options > Video > HDR bloom sets "
    "0.4.",
    &ren_HdrBloom
  );

  float ren_HdrBloomThreshold = 2.0f;

  TConVar<float> gTConVar_ren_HdrBloomThreshold(
    "ren_HdrBloomThreshold",
    "ren_HdrBloom: the linear light (1 is white before the exposure) above which a pixel spreads glow, ramped in over "
    "as "
    "much again (2 the default; sunlit ground under modern lighting reaches past 1), 1 to 16.",
    &ren_HdrBloomThreshold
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
    // The automatic exposure eases toward each frame's value at these rates per second: faster when the frame
    // turns brighter, as an eye does.
    constexpr float kExposureBrighten = 1.2f;
    constexpr float kExposureDarken = 2.5f;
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
        {
          scfa::gal::GpuProgramDesc bloom{};
          bloom.source = kWideBloomShaderSource;
          bloom.sourceBytes = sizeof(kWideBloomShaderSource) - 1U;
          bloom.vertexEntry = "WideVS";
          bloom.depthTest = false;
          bloom.depthWrite = false;
          bloom.cullBackFaces = false;
          bloom.sampler = scfa::gal::GpuSampler::LinearClamp;
          bloom.blend = scfa::gal::GpuBlend::Opaque;
          bloom.colorWriteMask = 0x0FU;
          bloom.name = "HdrBloomDown";
          bloom.pixelEntry = "DownHdrPS";
          mBloomDown = device->CreateGpuProgram(bloom);
          bloom.name = "HdrBloomHalve";
          bloom.pixelEntry = "DownPS";
          mBloomHalve = device->CreateGpuProgram(bloom);
          bloom.name = "HdrBloomUp";
          bloom.pixelEntry = "UpPS";
          bloom.blend = scfa::gal::GpuBlend::Additive; // src * weight + dst
          bloom.colorWriteMask = 0x07U;
          mBloomUp = device->CreateGpuProgram(bloom);
        }
        if ((device->GetGpuDrivenFeatures() & scfa::gal::kGpuFeatureCompute) != 0U) {
          scfa::gal::GpuProgramDesc compute{};
          compute.name = "HdrExposure";
          compute.source = kHdrShaderSource;
          compute.sourceBytes = sizeof(kHdrShaderSource) - 1U;
          compute.computeEntry = "ExposureCS";
          mExposureProgram = device->CreateGpuProgram(compute);
          if (mExposureProgram != nullptr) {
            scfa::gal::GpuBufferDesc state{};
            state.name = "HdrExposure";
            state.stride = 4U * sizeof(float);
            state.capacity = 1U;
            state.shaderWrite = true;
            mExposure[0] = device->CreateGpuBuffer(state);
            mExposure[1] = device->CreateGpuBuffer(state);
          }
        }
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

  bool HdrRenderer::MeterExposure(
    scfa::gal::RenderTarget* const scene,
    scfa::gal::RenderTarget* const mask,
    const float view[4]
  )
  {
    const auto now = std::chrono::steady_clock::now();
    const int head = mHead == 1 ? 1 : 0;
    const float seconds = std::chrono::duration<float>(now - mExposureTime[head]).count();
    mExposureTime[head] = now;
    if (ren_HdrAutoExposure == 0 || mExposureProgram == nullptr || mExposure[head] == nullptr) {
      mExposureRestart[head] = true;
      return false;
    }
    // A stall (loading, a dragged window) restarts at the frame's own value instead of easing from a stale one.
    const bool restart = mExposureRestart[head] || !(seconds >= 0.0f && seconds < 1.0f);
    mExposureRestart[head] = false;
    const float step = restart ? 0.0f : seconds;
    const float lowest = std::clamp(ren_HdrAutoMin, 0.1f, 1.0f);
    const float constants[16] = {
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      mask != nullptr ? 1.0f : 0.0f,
      1.0f,
      restart ? 1.0f : 0.0f,
      1.0f - std::exp(-kExposureDarken * step),
      view[0],
      view[1],
      view[2],
      view[3],
      std::clamp(ren_HdrAutoKey, 0.01f, 0.5f),
      lowest,
      std::max(std::clamp(ren_HdrAutoMax, 1.0f, 8.0f), lowest),
      1.0f - std::exp(-kExposureBrighten * step),
    };
    const scfa::gal::RenderProfileScope profile("HdrExposure"); // FAF instrumentation (scfa/gal/RenderProfiler.h)
    scfa::gal::GpuDispatch dispatch{};
    dispatch.program = mExposureProgram.get();
    dispatch.bindings.constants = constants;
    dispatch.bindings.constantBytes = sizeof(constants);
    dispatch.bindings.targets[0] = scene;
    dispatch.bindings.targets[1] = mask;
    dispatch.bindings.writeBuffers[0] = mExposure[head].get();
    dispatch.groupsX = 1U;
    dispatch.groupsY = 1U;
    dispatch.groupsZ = 1U;
    mDevice->DispatchGpuProgram(dispatch);
    return true;
  }

  bool HdrRenderer::EnsureBloomLevels()
  {
    const int halfWidth = std::max(mWidth / 2, 1);
    const int halfHeight = std::max(mHeight / 2, 1);
    if (mBloomLevels[0].target && mBloomLevels[0].width == halfWidth && mBloomLevels[0].height == halfHeight) {
      return true;
    }
    ID3DDeviceResources* const resources = D3D_GetDevice()->GetResources();
    int width = mWidth;
    int height = mHeight;
    for (BloomLevel& level : mBloomLevels) {
      width = std::max(width / 2, 1);
      height = std::max(height / 2, 1);
      level.width = width;
      level.height = height;
      level.target.reset();
      ID3DDeviceResources::RenderTargetHandle created{};
      resources->CreateRenderTarget(created, width, height, kFloatFrameFormat);
      level.target = created;
      if (!level.target) {
        scfa::Logf("Hdr: bloom target %dx%d could not be created; no HDR bloom on this device", width, height);
        mBloomLevels[0].target.reset();
        return false;
      }
    }
    return true;
  }

  scfa::gal::RenderTarget* HdrRenderer::Bloom(
    scfa::gal::RenderTarget* const scene
  )
  {
    const float strength = std::clamp(ren_HdrBloom, 0.0f, 4.0f);
    if (
      strength <= 0.0f || !WideBloomRenderer::Get(mHead).IsActive() || ren_HdrDebug != 0 || mBloomDown == nullptr ||
      mBloomHalve == nullptr || mBloomUp == nullptr || !EnsureBloomLevels()
    ) {
      return nullptr;
    }
    const scfa::gal::RenderProfileScope profile("HdrBloom"); // FAF instrumentation (scfa/gal/RenderProfiler.h)
    CD3DDevice* const device = D3D_GetDevice();
    std::shared_ptr<CD3DDepthStencil> activeDepthStencil;
    ID3DDepthStencil* const depthStencil = device->GetDepthStencil(activeDepthStencil).get();
    const auto pass = [&](
                        scfa::gal::GpuProgram* const program,
                        scfa::gal::RenderTarget* const source,
                        const int sourceWidth,
                        const int sourceHeight,
                        const BloomLevel& into,
                        const float threshold
                      ) {
      moho::math::Vector2i pos{0, 0};
      moho::math::Vector2i size{into.width, into.height};
      device->SetRenderTarget1(into.target.get(), depthStencil, false, 0, 1.0f, 0);
      device->SetViewport(&pos, &size, 0.0f, 1.0f);
      const float constants[12] = {
        1.0f / static_cast<float>(sourceWidth),
        1.0f / static_cast<float>(sourceHeight),
        static_cast<float>(sourceWidth),
        static_cast<float>(sourceHeight),
        1.0f / static_cast<float>(into.width),
        1.0f / static_cast<float>(into.height),
        static_cast<float>(into.width),
        static_cast<float>(into.height),
        1.0f,
        threshold,
        0.0f,
        0.0f,
      };
      scfa::gal::GpuDrawCall draw{};
      draw.program = program;
      draw.bindings.constants = constants;
      draw.bindings.constantBytes = sizeof(constants);
      draw.bindings.targets[0] = source;
      draw.vertexCountPerInstance = 3U;
      draw.instanceCount = 1U;
      mDevice->DrawGpuProgram(draw);
    };
    const auto surfaceOf = [](const BloomLevel& level) {
      ID3DRenderTarget::SurfaceHandle surface{};
      (void)level.target->GetSurface(surface);
      return surface;
    };
    // Down: the frame's light above white into the first level, then halved four more times.
    pass(mBloomDown.get(), scene, mWidth, mHeight, mBloomLevels[0], std::clamp(ren_HdrBloomThreshold, 1.0f, 16.0f));
    for (int index = 1; index < kBloomLevels; ++index) {
      const ID3DRenderTarget::SurfaceHandle source = surfaceOf(mBloomLevels[index - 1]);
      if (!source) {
        return nullptr;
      }
      pass(
        mBloomHalve.get(),
        source.get(),
        mBloomLevels[index - 1].width,
        mBloomLevels[index - 1].height,
        mBloomLevels[index],
        0.0f
      );
    }
    // Up: each level added into the next larger through a tent, so the first holds the sum.
    for (int index = kBloomLevels - 1; index > 0; --index) {
      const ID3DRenderTarget::SurfaceHandle source = surfaceOf(mBloomLevels[index]);
      if (!source) {
        return nullptr;
      }
      pass(
        mBloomUp.get(),
        source.get(),
        mBloomLevels[index].width,
        mBloomLevels[index].height,
        mBloomLevels[index - 1],
        0.0f
      );
    }
    ID3DRenderTarget::SurfaceHandle largest{};
    (void)mBloomLevels[0].target->GetSurface(largest);
    return largest.get();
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
    const float view[4] = {
      static_cast<float>(viewPos.x),
      static_cast<float>(viewPos.y),
      static_cast<float>(viewSize.x),
      static_cast<float>(viewSize.y),
    };
    const bool exposure = MeterExposure(scene.get(), mask.get(), view);
    scfa::gal::RenderTarget* const bloom = Bloom(scene.get());
    if (bloom != nullptr) {
      // the bloom drew into its own levels: the head again, over the view
      device->SetRenderTarget2(mHead, false, 0, 1.0f, 0);
      device->SetViewport(&viewPos, &viewSize, viewMinZ, viewMaxZ);
    }
    const float constants[16] = {
      std::clamp(ren_HdrExposure, 0.05f, 8.0f),
      static_cast<float>(std::clamp(ren_HdrCurve, 0, 2)),
      ren_HdrDebug != 0 ? 1.0f : 0.0f,
      std::clamp(ren_HdrKnee, 0.1f, 0.95f),
      mask ? 1.0f : 0.0f,
      exposure ? 1.0f : 0.0f,
      0.0f,
      0.0f,
      view[0],
      view[1],
      view[2],
      view[3],
      bloom != nullptr ? std::clamp(ren_HdrBloom, 0.0f, 4.0f) / static_cast<float>(kBloomLevels) : 0.0f,
      1.0f / static_cast<float>(std::max(mWidth, 1)),
      1.0f / static_cast<float>(std::max(mHeight, 1)),
      0.0f,
    };
    scfa::gal::GpuDrawCall draw{};
    draw.program = mProgram.get();
    draw.bindings.extraTarget = bloom;
    draw.bindings.constants = constants;
    draw.bindings.constantBytes = sizeof(constants);
    draw.bindings.targets[0] = scene.get();
    draw.bindings.targets[1] = mask.get();
    draw.bindings.readBuffers[0] = exposure ? mExposure[mHead == 1 ? 1 : 0].get() : nullptr;
    draw.vertexCountPerInstance = 3U;
    draw.instanceCount = 1U;
    mDevice->DrawGpuProgram(draw);
  }
} // namespace moho
