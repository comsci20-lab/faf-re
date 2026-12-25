// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{

  /**
   * An empty depth-stencil target.
   */
  DepthStencilTargetD3D9::DepthStencilTargetD3D9()
    : context_()
    , depthStencilSurface_(nullptr)
  {}

  /**
   * Wraps `depthStencilSurface` as a depth-stencil target of `context`.
   */
  DepthStencilTargetD3D9::DepthStencilTargetD3D9(
    const DepthStencilTargetContext* const context,
    IDirect3DSurface9* const depthStencilSurface
  )
    : context_()
    , depthStencilSurface_(nullptr)
  {
    SetSurface(context, depthStencilSurface);
  }

  /**
   * Releases the surface.
   */
  DepthStencilTargetD3D9::~DepthStencilTargetD3D9()
  {
    Reset();
  }

  /**
   * Releases the surface and empties the context. The destructor and
   * `SetSurface` inline it.
   */
  void DepthStencilTargetD3D9::Reset()
  {
    SafeRelease(depthStencilSurface_);
    context_ = DepthStencilTargetContext();
  }

  /**
   * Returns the target's context.
   */
  DepthStencilTargetContext* DepthStencilTargetD3D9::GetContext()
  {
    return &context_;
  }

  /**
   * Returns the depth-stencil surface.
   */
  IDirect3DSurface9* DepthStencilTargetD3D9::GetSurface() const
  {
    return depthStencilSurface_;
  }

  /**
   * Replaces the surface and the context.
   */
  void DepthStencilTargetD3D9::SetSurface(
    const DepthStencilTargetContext* const context,
    IDirect3DSurface9* const depthStencilSurface
  )
  {
    Reset();
    context_ = *context;
    depthStencilSurface_ = depthStencilSurface;
  }
} // namespace scfa::gal
