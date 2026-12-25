// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace scfa::gal
{
  class AdapterModeD3D9
  {
  public:
    /**
     * Initializes one adapter-mode lane with width/height/refresh-rate
     * scalar values.
     */
    AdapterModeD3D9(std::uint32_t width, std::uint32_t height, std::uint32_t refreshRate);

    /**
     * Copy-constructs one adapter-mode lane by cloning width/height/
     * refresh-rate scalar values.
     */
    AdapterModeD3D9(const AdapterModeD3D9& other);

    /**
     * Owns the scalar-deleting destructor thunk for AdapterModeD3D9 instances.
     */
    virtual ~AdapterModeD3D9();

  public:
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::uint32_t refreshRate_ = 0;
  };
} // namespace scfa::gal
