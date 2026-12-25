// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

namespace scfa::gal
{
  class RenderTarget;
}

namespace moho
{
  class ID3DRenderTarget
  {
  public:
    using SurfaceHandle = std::shared_ptr<scfa::gal::RenderTarget>;

    ID3DRenderTarget();

    virtual ~ID3DRenderTarget();

    /**
     * Virtual release contract implemented by concrete render-target wrappers.
     */
    virtual void Destroy() = 0;

    /**
     * Copies one concrete surface handle into caller storage.
     */
    virtual SurfaceHandle& GetSurface(SurfaceHandle& outSurface) = 0;
  };
} // namespace moho
