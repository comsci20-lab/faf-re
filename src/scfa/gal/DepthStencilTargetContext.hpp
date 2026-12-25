// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa::gal
{
  class DepthStencilTargetContext
  {
  public:
    /**
     * Initializes depth-stencil context dimensions/format/flag lanes to zero.
     */
    DepthStencilTargetContext();

    /**
     * Initializes depth-stencil context with explicit dimensions, format, and flag.
     */
    DepthStencilTargetContext(std::uint32_t width, std::uint32_t height, std::uint32_t format, bool field0x10);

    /**
     * Owns the scalar-deleting destructor thunk for depth-stencil context handles.
     */
    virtual ~DepthStencilTargetContext();

  public:
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::uint32_t format_ = 0;
    bool field0x10_ = false;
  };
} // namespace scfa::gal
