// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

namespace scfa::gal
{
  class DepthStencilTarget;
}

namespace moho
{
  class ID3DDepthStencil
  {
  public:
    using SurfaceHandle = std::shared_ptr<scfa::gal::DepthStencilTarget>;

    ID3DDepthStencil();

    virtual ~ID3DDepthStencil();

    /**
     * Virtual release contract implemented by concrete depth-stencil wrappers.
     */
    virtual void Destroy() = 0;

    /**
     * Copies one concrete depth-stencil surface handle into caller storage.
     */
    virtual SurfaceHandle& GetSurface(SurfaceHandle& outSurface) = 0;
  };
} // namespace moho
