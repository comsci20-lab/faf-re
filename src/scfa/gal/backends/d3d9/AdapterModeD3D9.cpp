// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{

  /**
   * Initializes one adapter-mode lane with width/height/refresh-rate scalar values.
   */
  AdapterModeD3D9::AdapterModeD3D9(
    const std::uint32_t widthValue,
    const std::uint32_t heightValue,
    const std::uint32_t refreshRateValue
  )
    : width_(widthValue)
    , height_(heightValue)
    , refreshRate_(refreshRateValue)
  {}

  /**
   * Copy-constructs one adapter-mode lane by cloning width/height/
   * refresh-rate scalar values.
   */
  AdapterModeD3D9::AdapterModeD3D9(
    const AdapterModeD3D9& other
  )
    : width_(other.width_)
    , height_(other.height_)
    , refreshRate_(other.refreshRate_)
  {}

  AdapterModeD3D9::~AdapterModeD3D9() = default;
} // namespace scfa::gal
