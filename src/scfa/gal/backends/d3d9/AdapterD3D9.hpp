// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "AdapterModeD3D9.hpp"
#include "scfa/core/containers/String.h"
#include "legacy/containers/Vector.h"

namespace scfa::gal
{
  class AdapterD3D9
  {
  public:
    /**
     * Initializes one empty adapter descriptor with default string/vector lanes
     * and zeroed numeric identifiers.
     */
    AdapterD3D9();

    /**
     * Initializes adapter vendor/device identifiers, copies adapter identity
     * strings, and clears the mode vector lanes.
     */
    AdapterD3D9(
      std::uint32_t vendorId,
      std::uint32_t deviceId,
      const fa::string& driver,
      const fa::string& device,
      const fa::string& desc
    );

    /**
     * Memberwise copy; `modes` goes through the vector's copy constructor.
     */
    AdapterD3D9(const AdapterD3D9& other);

    /**
     * Destroys adapter mode list and all descriptive string lanes.
     */
    virtual ~AdapterD3D9();

    /**
     * Appends one display mode to `modes`.
     */
    void AddMode(const AdapterModeD3D9& mode);

  public:
    std::uint32_t vendorId = 0;
    std::uint32_t deviceId = 0;
    fa::string driver{};
    fa::string deviceName{};
    fa::string description{};
    fa::vector<AdapterModeD3D9> modes{};
  };
} // namespace scfa::gal
