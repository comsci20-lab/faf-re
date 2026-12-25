// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <d3d10.h>

#include "scfa/gal/DepthStencilTarget.hpp"
#include "scfa/gal/DepthStencilTargetContext.hpp"

namespace scfa::gal
{
  class DepthStencilTargetD3D10 : public DepthStencilTarget
  {
  public:
    /**
     * Initializes one D3D10 depth-stencil wrapper from context + texture/DSV/SRV lanes.
     */
    DepthStencilTargetD3D10(
      const DepthStencilTargetContext* context,
      ID3D10Texture2D* depthStencilTexture,
      ID3D10DepthStencilView* depthStencilView,
      ID3D10ShaderResourceView* shaderResourceView
    );

    ~DepthStencilTargetD3D10() override;

    /**
     * Returns the embedded depth-stencil context lane.
     */
    DepthStencilTargetContext* GetContext() override;

    /**
     * Releases retained depth-stencil texture/view pointers and resets context lanes.
     */
    void DestroyState();

    /**
     * Validates and returns the retained depth-stencil-view lane.
     */
    ID3D10DepthStencilView* GetDepthStencilViewOrThrow();

    /**
     * Validates and returns the retained shader-resource-view lane.
     */
    ID3D10ShaderResourceView* GetShaderResourceViewOrThrow();

  public:
    DepthStencilTargetContext context_{};
    ID3D10Texture2D* depthStencilTexture_ = nullptr;
    ID3D10DepthStencilView* depthStencilView_ = nullptr;
    ID3D10ShaderResourceView* shaderResourceView_ = nullptr;
  };
} // namespace scfa::gal
