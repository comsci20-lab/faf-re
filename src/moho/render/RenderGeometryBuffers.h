// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <memory>
#include "scfa/gal/IndexBuffer.hpp"
#include "scfa/gal/VertexBuffer.hpp"
#include "scfa/gal/VertexFormat.hpp"

namespace moho
{
  /**
   * Common render-geometry resource triple shared by multiple viewport renderers.
   */
  struct RenderGeometryBuffers
  {
    std::shared_ptr<scfa::gal::VertexFormat> mVertexFormat;
    std::shared_ptr<scfa::gal::VertexBuffer> mVertexBuffer;
    std::shared_ptr<scfa::gal::IndexBuffer> mIndexBuffer;

    void Reset() noexcept;
  };
} // namespace moho
