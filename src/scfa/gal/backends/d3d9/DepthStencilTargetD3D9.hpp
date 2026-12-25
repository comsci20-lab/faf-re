// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <d3d9.h>

#include "scfa/gal/DepthStencilTarget.hpp"
#include "scfa/gal/DepthStencilTargetContext.hpp"

namespace scfa::gal
{
  class DepthStencilTargetD3D9 : public DepthStencilTarget
  {
  public:
    /**
     * An empty depth-stencil target.
     */
    DepthStencilTargetD3D9();

    /**
     * Initializes one depth-stencil target object, default-constructs the
     * embedded context lane, and binds the provided context/surface payload.
     */
    DepthStencilTargetD3D9(const DepthStencilTargetContext* context, IDirect3DSurface9* depthStencilSurface);

    /**
     * Releases the surface.
     */
    ~DepthStencilTargetD3D9() override;

    /**
     * Releases the surface and empties the context. The destructor and
     * `SetSurface` inline it.
     */
    void Reset();

    /**
     * Returns the embedded depth-stencil context lane.
     */
    DepthStencilTargetContext* GetContext() override;

    /**
     * Returns the retained native depth-stencil surface lane.
     */
    IDirect3DSurface9* GetSurface() const;

    /**
     * Replaces the surface and the context.
     */
    void SetSurface(const DepthStencilTargetContext* context, IDirect3DSurface9* depthStencilSurface);

  public:
    DepthStencilTargetContext context_{};
    IDirect3DSurface9* depthStencilSurface_ = nullptr;
  };
} // namespace scfa::gal
