// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <d3d10.h>

#include "scfa/gal/PipelineState.hpp"

namespace scfa::gal
{
  class PipelineStateD3D10 : public PipelineState
  {
  public:
    /**
     * Initializes one pipeline-state bundle from a native D3D10 device and
     * builds both startup state packs.
     */
    explicit PipelineStateD3D10(ID3D10Device* device);

    /**
     * Creates the primary rasterizer/depth-stencil/blend/sampler state pack.
     */
    void CreateState1();

    /**
     * Creates the secondary rasterizer/depth-stencil/blend state pack.
     */
    void CreateState2();

    /**
     * Applies the primary pipeline-state pack onto the native D3D10 device.
     */
    void SetDeviceState();

    /**
     * Unbinds all 128 pixel-shader resource slots, one `PSSetShaderResources`
     * call per slot. `DeviceD3D10::ClearTextures` tail-calls it.
     */
    void ClearTextures();

    /**
     * Binds the secondary state pack: rasterizer, depth-stencil (stencil ref 0) and blend (no blend factor, full sample
     * mask). `DeviceD3D10::BeginTechnique` tail-calls it.
     */
    void BeginTechnique();

    /**
     * Nothing. `DeviceD3D10::EndTechnique` tail-calls it.
     */
    void EndTechnique();

    /**
     * Releases the device and both state packs.
     */
    ~PipelineStateD3D10() override;

  public:
    ID3D10Device* device_ = nullptr;
    std::uint32_t samplerFilterToken_ = 15U;
    ID3D10RasterizerState* rasterizerState1_ = nullptr;
    ID3D10DepthStencilState* depthStencilState1_ = nullptr;
    ID3D10BlendState* blendState1_ = nullptr;
    ID3D10SamplerState* samplerState1_ = nullptr;
    ID3D10RasterizerState* rasterizerState2_ = nullptr;
    ID3D10DepthStencilState* depthStencilState2_ = nullptr;
    ID3D10BlendState* blendState2_ = nullptr;
  };
} // namespace scfa::gal
