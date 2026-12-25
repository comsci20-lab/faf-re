// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{
  namespace
  {

    int MapDxgiToGalRenderTargetFormat(
      const int dxgiFormat
    )
    {
      for (const DXGIFormatPair& pair : kRenderTargetDxgiGalPairs) {
        if (pair.dxgi == dxgiFormat) {
          return pair.gal;
        }
      }

      return 8;
    }

    /**
     * Executes the non-deleting destructor body lanes for `RenderTargetD3D10`.
     */
    void DestroyRenderTargetD3D10Body(
      RenderTargetD3D10* const renderTarget
    )
    {
      renderTarget->DestroyState();
    }
  } // namespace

  /**
   * Initializes default render-target context lanes and null resource pointers.
   */
  RenderTargetD3D10::RenderTargetD3D10()
    : context_()
    , renderTexture_(nullptr)
    , renderTargetView_(nullptr)
    , shaderResourceView_(nullptr)
  {}

  /**
   * Initializes one render-target wrapper from retained texture/view pointers and
   * derives context width/height/format from the source texture descriptor.
   */
  RenderTargetD3D10::RenderTargetD3D10(
    ID3D10Texture2D* const renderTexture,
    ID3D10RenderTargetView* const renderTargetView,
    ID3D10ShaderResourceView* const shaderResourceView
  )
    : context_()
    , renderTexture_(nullptr)
    , renderTargetView_(nullptr)
    , shaderResourceView_(nullptr)
  {
    InitializeFromResource(renderTexture, renderTargetView, shaderResourceView);
  }

  /**
   * Initializes one render-target wrapper from caller-provided context metadata and
   * retained texture/view pointers.
   */
  RenderTargetD3D10::RenderTargetD3D10(
    const RenderTargetContext* const context,
    ID3D10Texture2D* const renderTexture,
    ID3D10RenderTargetView* const renderTargetView,
    ID3D10ShaderResourceView* const shaderResourceView
  )
    : context_()
    , renderTexture_(nullptr)
    , renderTargetView_(nullptr)
    , shaderResourceView_(nullptr)
  {
    DestroyState();
    context_.width_ = context->width_;
    context_.height_ = context->height_;
    context_.format_ = context->format_;
    renderTexture_ = renderTexture;
    renderTargetView_ = renderTargetView;
    shaderResourceView_ = shaderResourceView;
  }

  /**
   * Reinitializes state from retained texture/view pointers and rebuilds context
   * width/height/format from texture descriptor lanes.
   */
  void RenderTargetD3D10::InitializeFromResource(
    ID3D10Texture2D* const renderTexture,
    ID3D10RenderTargetView* const renderTargetView,
    ID3D10ShaderResourceView* const shaderResourceView
  )
  {
    DestroyState();

    D3D10_TEXTURE2D_DESC textureDesc{};
    renderTexture->GetDesc(&textureDesc);
    context_.format_ = static_cast<std::uint32_t>(MapDxgiToGalRenderTargetFormat(static_cast<int>(textureDesc.Format)));
    context_.width_ = textureDesc.Width;
    context_.height_ = textureDesc.Height;

    renderTexture_ = renderTexture;
    renderTargetView_ = renderTargetView;
    shaderResourceView_ = shaderResourceView;
  }

  /**
   * Validates and returns the retained render-texture lane.
   */
  ID3D10Texture2D* RenderTargetD3D10::GetRenderTextureOrThrow()
  {
    if (renderTexture_ == nullptr) {
      ThrowGalError("RenderTargetD3D10.cpp", 100, "render target not valid");
    }

    return renderTexture_;
  }

  RenderTargetD3D10::~RenderTargetD3D10()
  {
    DestroyRenderTargetD3D10Body(this);
  }

  /**
   * Returns the embedded render-target context lane.
   */
  RenderTargetContext* RenderTargetD3D10::GetContext()
  {
    return &context_;
  }

  /**
   * D3D10 has no GDI-compatible surface to hand out.
   */
  HDC RenderTargetD3D10::GetDC()
  {
    return nullptr;
  }

  /**
   * Releases retained D3D10 resource/view pointers and resets context lanes.
   */
  void RenderTargetD3D10::DestroyState()
  {
    SafeRelease(renderTexture_);
    SafeRelease(renderTargetView_);
    SafeRelease(shaderResourceView_);

    const RenderTargetContext resetContext{};
    context_.width_ = resetContext.width_;
    context_.height_ = resetContext.height_;
    context_.format_ = resetContext.format_;
  }

  /**
   * Validates and returns the retained render-target-view lane.
   */
  ID3D10RenderTargetView* RenderTargetD3D10::GetRenderTargetViewOrThrow()
  {
    if (renderTargetView_ == nullptr) {
      ThrowGalError("RenderTargetD3D10.cpp", 106, "render target view not valid");
    }

    return renderTargetView_;
  }

  /**
   * Validates and returns the retained shader-resource-view lane.
   */
  ID3D10ShaderResourceView* RenderTargetD3D10::GetShaderResourceViewOrThrow()
  {
    if (shaderResourceView_ == nullptr) {
      ThrowGalError("RenderTargetD3D10.cpp", 112, "shader resource view not valid");
    }

    return shaderResourceView_;
  }
} // namespace scfa::gal
