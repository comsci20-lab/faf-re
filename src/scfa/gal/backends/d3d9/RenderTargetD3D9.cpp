// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{

  /**
   * An empty render target.
   */
  RenderTargetD3D9::RenderTargetD3D9()
    : context_()
    , surface_(nullptr)
    , texture_(nullptr)
  {}

  /**
   * Wraps `renderTexture` as a render target of `context`.
   */
  RenderTargetD3D9::RenderTargetD3D9(
    const RenderTargetContext* const context,
    IDirect3DTexture9* const renderTexture
  )
    : context_()
    , surface_(nullptr)
    , texture_(nullptr)
  {
    SetRenderTexture(context, renderTexture);
  }

  /**
   * Wraps a surface that has no texture behind it - a head's back buffer
   * (`DeviceD3D9::CreateHeads`).
   */
  RenderTargetD3D9::RenderTargetD3D9(
    IDirect3DSurface9* const backBufferSurface
  )
    : context_()
    , surface_(nullptr)
    , texture_(nullptr)
  {
    SetSurface(backBufferSurface);
  }

  /**
   * Releases the surface and the texture.
   */
  RenderTargetD3D9::~RenderTargetD3D9()
  {
    Reset();
  }

  /**
   * Releases the surface and the texture and empties the context.
   */
  void RenderTargetD3D9::Reset()
  {
    SafeRelease(surface_);
    SafeRelease(texture_);
    context_ = RenderTargetContext();
  }

  /**
   * Takes `surface` over and sizes the context from its description.
   */
  void RenderTargetD3D9::SetSurface(
    IDirect3DSurface9* const surface
  )
  {
    Reset();
    surface_ = surface;

    D3DSURFACE_DESC surfaceDesc;
    surface_->GetDesc(&surfaceDesc);
    context_.width_ = surfaceDesc.Width;
    context_.height_ = surfaceDesc.Height;
  }

  /**
   * Takes `renderTexture` over as the target of `context` and renders into its top level; the context is resized to
   * that surface. Undoes itself when the surface cannot be had.
   */
  void RenderTargetD3D9::SetRenderTexture(
    const RenderTargetContext* const context,
    IDirect3DTexture9* const renderTexture
  )
  {
    Reset();
    context_ = *context;
    texture_ = renderTexture;
    try {
      const HRESULT result = texture_->GetSurfaceLevel(0U, &surface_);
      if (FAILED(result)) {
        ThrowGalErrorFromHresult("RenderTargetD3D9.cpp", 89, result);
      }

      D3DSURFACE_DESC surfaceDesc;
      surface_->GetDesc(&surfaceDesc);
      context_.width_ = surfaceDesc.Width;
      context_.height_ = surfaceDesc.Height;
    } catch (...) {
      Reset();
      throw;
    }
  }

  /**
   * Returns the target's context.
   */
  RenderTargetContext* RenderTargetD3D9::GetContext()
  {
    return &context_;
  }

  /**
   * Returns the surface rendered into.
   */
  IDirect3DSurface9* RenderTargetD3D9::GetSurface()
  {
    return surface_;
  }

  /**
   * Returns the texture behind the surface, for
   * `EffectVariableD3D9::SetRenderTarget` to bind through `ID3DXEffect::SetTexture`.
   */
  IDirect3DTexture9* RenderTargetD3D9::GetTexture()
  {
    return texture_;
  }

  /**
   * A GDI device context on the surface, or null when the target has no
   * surface.
   */
  HDC RenderTargetD3D9::GetDC()
  {
    if (surface_ == nullptr) {
      return nullptr;
    }

    HDC deviceContext = nullptr;
    surface_->GetDC(&deviceContext);
    return deviceContext;
  }
} // namespace scfa::gal
