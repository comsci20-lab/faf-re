// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/gal/CubeRenderTarget.hpp"
#include "scfa/gal/CubeRenderTargetContext.hpp"

namespace scfa
{
  namespace gal
  {
    class CubeRenderTargetD3D10 : public CubeRenderTarget
    {
    public:
      /**
       * Default-initializes one D3D10 cube-render-target wrapper and default-constructs the embedded cube-render-target
       * context lane (dimension and format both zeroed).
       */
      CubeRenderTargetD3D10();

      /**
       * Initializes one cube-render-target wrapper and default-constructs the
       * embedded context lane.
       */
      explicit CubeRenderTargetD3D10(const CubeRenderTargetContext* context);
      /**
       * Owns the deleting-destructor path for the wrapper and delegates body cleanup.
       */
      ~CubeRenderTargetD3D10() override;

      /**
       * Returns the embedded cube-render-target context lane.
       */
      CubeRenderTargetContext* GetContext() override;

    public:
      CubeRenderTargetContext context_{};
    };
  } // namespace gal
} // namespace scfa
