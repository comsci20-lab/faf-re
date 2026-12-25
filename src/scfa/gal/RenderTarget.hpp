// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/utils/NonCopyable.h"
#include <memory>
#include "platform/Platform.h"

namespace scfa::gal
{
  class RenderTargetContext;

  /**
   * The backend-neutral colour target. `RenderTargetD3D9` and
   * `RenderTargetD3D10` implement it; everything above the backends holds one
   * as `boost::shared_ptr<RenderTarget>`. It derives privately from
   * `boost::noncopyable`.
   */
  class RenderTarget : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract render-target vtable.
     */
    RenderTarget();

    virtual ~RenderTarget() = 0;

    /**
     * Creates one render target on `Device::GetInstance()`. Same shape as `Effect::Create`.
     */
    static std::shared_ptr<RenderTarget> Create(const RenderTargetContext& context);

    /**
     * Returns the creation descriptor the target was built from.
     */
    virtual RenderTargetContext* GetContext() = 0;

    /**
     * Returns a GDI device context for the target's surface
     * (`IDirect3DSurface9::GetDC` on D3D9; D3D10 answers null).
     */
    virtual HDC GetDC() = 0;
  };
} // namespace scfa::gal
