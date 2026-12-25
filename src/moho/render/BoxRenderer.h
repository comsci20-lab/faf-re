// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/render/RenderGeometryBuffers.h"

namespace moho
{
  class BoxRenderer
  {
  public:
    /**
     * Releases box-render geometry resources and destroys shared ownership lanes.
     */
    virtual ~BoxRenderer();

    /**
     * Clears and releases vertex-format, vertex-buffer, and index-buffer ownership.
     */
    void ResetRenderResources() noexcept;

    void InitializeGeometryResources();

  public:
    RenderGeometryBuffers mGeometry;
  };
} // namespace moho
