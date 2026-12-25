// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa::gal
{
  class RenderTargetContext
  {
  public:
    /**
     * Initializes render-target context dimensions/format lanes to zero.
     */
    RenderTargetContext();

    /**
     * Initializes render-target context with explicit width, height, and
     * format lanes.
     */
    RenderTargetContext(std::uint32_t width, std::uint32_t height, std::uint32_t format);

    /**
     * Copies render-target width/height/format lanes from another context.
     */
    RenderTargetContext(const RenderTargetContext& other);

    /**
     * Owns the scalar-deleting destructor thunk for render-target context handles.
     */
    virtual ~RenderTargetContext();

  public:
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::uint32_t format_ = 0;
  };
} // namespace scfa::gal
