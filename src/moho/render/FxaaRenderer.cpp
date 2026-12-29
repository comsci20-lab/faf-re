// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/FxaaRenderer.h"

#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/GpuDriven.h"
#include "scfa/gal/Head.hpp"
#include "moho/console/CConCommand.h"
#include "moho/render/FxaaShader.h"

namespace moho
{
  int ren_Fxaa = 1;

  TConVar<int> gTConVar_ren_Fxaa(
    "ren_Fxaa",
    "Anti-aliasing of the world views (Direct3D 11, 12 and Vulkan, which have no multisampled back buffer): 0 off, 1 "
    "(the default) FXAA, 2 SMAA 1x (a lightweight form, three passes). -1, the old automatic setting a saved option "
    "may still hold, means FXAA.",
    &ren_Fxaa
  );

  FxaaRenderer& FxaaRenderer::Get()
  {
    static FxaaRenderer sRenderer;
    return sRenderer;
  }

  bool FxaaRenderer::IsActive()
  {
    if (ren_Fxaa == 0 || ren_Fxaa == 2) { // 2 is SMAA (SmaaRenderer)
      return false;
    }
    scfa::gal::Device* const device = scfa::gal::Device::GetInstance();
    if (device == nullptr) {
      return false;
    }
    if (device != mDevice) {
      *this = FxaaRenderer();
      mDevice = device;
      scfa::gal::DeviceContext* const context = device->GetDeviceContext();
      const bool modern = context != nullptr &&
        (context->mDeviceType == scfa::gal::DeviceApi::Direct3D11 ||
         context->mDeviceType == scfa::gal::DeviceApi::Direct3D12 ||
         context->mDeviceType == scfa::gal::DeviceApi::Vulkan);
      if (modern && (device->GetGpuDrivenFeatures() & scfa::gal::kGpuFeatureVertexPulling) != 0U) {
        scfa::gal::GpuProgramDesc desc{};
        desc.name = "Fxaa";
        desc.source = kFxaaShaderSource;
        desc.sourceBytes = sizeof(kFxaaShaderSource) - 1U;
        desc.vertexEntry = "FxaaVS";
        desc.pixelEntry = "FxaaPS";
        desc.blend = scfa::gal::GpuBlend::Opaque;
        desc.colorWriteMask = 0x07U; // alpha is the glow amount the bloom pass reads
        desc.depthTest = false;
        desc.depthWrite = false;
        desc.cullBackFaces = false;
        desc.sampler = scfa::gal::GpuSampler::LinearClamp;
        mProgram = device->CreateGpuProgram(desc);
        desc.name = "FxaaWhole";
        desc.colorWriteMask = 0x0FU;
        mWholeProgram = device->CreateGpuProgram(desc);
      }
      mSupported = mProgram != nullptr;
      if (mSupported) {
        scfa::Logf("FXAA: available on this renderer (ren_Fxaa %d)", ren_Fxaa);
      }
    }
    return mSupported;
  }

  void FxaaRenderer::Render(
    scfa::gal::RenderTarget& copy,
    const int width,
    const int height
  )
  {
    Draw(mProgram.get(), copy, width, height);
  }

  void FxaaRenderer::RenderWhole(
    scfa::gal::RenderTarget& picture,
    const int width,
    const int height
  )
  {
    Draw(mWholeProgram.get(), picture, width, height);
  }

  void FxaaRenderer::Draw(
    scfa::gal::GpuProgram* const program,
    scfa::gal::RenderTarget& picture,
    const int width,
    const int height
  )
  {
    if (!mSupported || program == nullptr || width <= 0 || height <= 0) {
      return;
    }
    const float constants[4] = {
      1.0f / static_cast<float>(width),
      1.0f / static_cast<float>(height),
      static_cast<float>(width),
      static_cast<float>(height),
    };
    scfa::gal::GpuDrawCall draw{};
    draw.program = program;
    draw.bindings.constants = constants;
    draw.bindings.constantBytes = sizeof(constants);
    draw.bindings.targets[0] = &picture;
    draw.vertexCountPerInstance = 3U;
    draw.instanceCount = 1U;
    mDevice->DrawGpuProgram(draw);
  }
} // namespace moho
