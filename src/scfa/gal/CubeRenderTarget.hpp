// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/utils/NonCopyable.h"

namespace scfa::gal
{
  class CubeRenderTargetContext;

  /**
   * The backend-neutral six-face colour target. `CubeRenderTargetD3D9` and
   * `CubeRenderTargetD3D10` implement it; `OutputContext::cubeTarget` holds one
   * together with the face index to render into.
   */
  class CubeRenderTarget : private scfa::NonCopyable
  {
  public:
    /**
     * Installs the abstract cube-render-target vtable.
     */
    CubeRenderTarget();

    virtual ~CubeRenderTarget() = 0;

    /**
     * Returns the creation descriptor the target was built from.
     */
    virtual CubeRenderTargetContext* GetContext() = 0;
  };
} // namespace scfa::gal
