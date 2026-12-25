// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d10/D3D10Private.h"

namespace scfa::gal
{

  CubeRenderTargetD3D10::CubeRenderTargetD3D10()
    : context_()
  {}

  /**
   * Initializes one cube-render-target wrapper and default-constructs context lane.
   */
  CubeRenderTargetD3D10::CubeRenderTargetD3D10(
    const CubeRenderTargetContext* const context
  )
    : context_()
  {
    static_cast<void>(context);
  }

  /**
   * Owns the deleting-destructor path and delegates non-deleting body lanes.
   */
  CubeRenderTargetD3D10::~CubeRenderTargetD3D10() = default;

  /**
   * Returns the embedded cube-render-target context lane.
   */
  CubeRenderTargetContext* CubeRenderTargetD3D10::GetContext()
  {
    return &context_;
  }
} // namespace scfa::gal
