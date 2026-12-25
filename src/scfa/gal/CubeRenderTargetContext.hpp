// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa::gal
{
  class CubeRenderTargetContext
  {
  public:
    /**
     * Initializes cube render-target context dimensions/format lanes to zero.
     */
    CubeRenderTargetContext();

    /**
     * Initializes cube render-target context with explicit dimension and format.
     */
    CubeRenderTargetContext(std::uint32_t dimension, std::uint32_t format);

    /**
     * Copies cube render-target dimension and format lanes from another
     * context instance.
     */
    CubeRenderTargetContext& AssignFrom(const CubeRenderTargetContext& other);

    /**
     * The scalar-deleting thunk reuses this destructor body.
     */
    virtual ~CubeRenderTargetContext();

  public:
    std::uint32_t dimension_ = 0;
    std::uint32_t format_ = 0;
  };
} // namespace scfa::gal
