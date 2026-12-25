// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <d3d10.h>

#include "scfa/gal/RenderTarget.hpp"
#include "scfa/gal/RenderTargetContext.hpp"

namespace scfa::gal
{
  class RenderTargetD3D10 : public RenderTarget
  {
  public:
    /**
     * Initializes default context lanes and clears retained D3D10 pointers.
     */
    RenderTargetD3D10();

    /**
     * Initializes one render-target wrapper from retained texture/view pointers and
     * derives context width/height/format from the source texture descriptor.
     */
    RenderTargetD3D10(
      ID3D10Texture2D* renderTexture,
      ID3D10RenderTargetView* renderTargetView,
      ID3D10ShaderResourceView* shaderResourceView
    );

    /**
     * Initializes one render-target wrapper from caller-provided context metadata and
     * retained texture/view pointers.
     */
    RenderTargetD3D10(
      const RenderTargetContext* context,
      ID3D10Texture2D* renderTexture,
      ID3D10RenderTargetView* renderTargetView,
      ID3D10ShaderResourceView* shaderResourceView
    );

    ~RenderTargetD3D10() override;

    /**
     * Returns the embedded render-target context lane.
     */
    RenderTargetContext* GetContext() override;

    /**
     * D3D10 has no GDI-compatible surface to hand out: always null.
     */
    HDC GetDC() override;

    /**
     * Releases retained D3D10 resource/view pointers and resets context lanes.
     */
    void DestroyState();

    /**
     * Reinitializes state from retained texture/view pointers and rebuilds context
     * width/height/format from texture descriptor lanes.
     */
    void InitializeFromResource(
      ID3D10Texture2D* renderTexture,
      ID3D10RenderTargetView* renderTargetView,
      ID3D10ShaderResourceView* shaderResourceView
    );

    /**
     * Validates and returns the retained render-texture lane.
     */
    ID3D10Texture2D* GetRenderTextureOrThrow();

    /**
     * Validates and returns the retained render-target-view lane.
     */
    ID3D10RenderTargetView* GetRenderTargetViewOrThrow();

    /**
     * Validates and returns the retained shader-resource-view lane.
     */
    ID3D10ShaderResourceView* GetShaderResourceViewOrThrow();

  public:
    RenderTargetContext context_{};
    ID3D10Texture2D* renderTexture_ = nullptr;
    ID3D10RenderTargetView* renderTargetView_ = nullptr;
    ID3D10ShaderResourceView* shaderResourceView_ = nullptr;
  };
} // namespace scfa::gal
