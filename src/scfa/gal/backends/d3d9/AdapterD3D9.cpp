// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/gal/backends/d3d9/D3D9Private.h"

namespace scfa::gal
{

  /**
   * Initializes one empty adapter descriptor with zeroed identifiers,
   * empty strings, and an empty mode vector.
   */
  AdapterD3D9::AdapterD3D9()
    : vendorId(0U)
    , deviceId(0U)
    , driver()
    , deviceName()
    , description()
    , modes()
  {}

  /**
   * Initializes adapter identifier lanes and copies driver/device/description
   * strings into this adapter instance.
   */
  AdapterD3D9::AdapterD3D9(
    const std::uint32_t vendorIdValue,
    const std::uint32_t deviceIdValue,
    const fa::string& driverName,
    const fa::string& deviceNameText,
    const fa::string& descriptionText
  )
    : vendorId(vendorIdValue)
    , deviceId(deviceIdValue)
    , driver()
    , deviceName()
    , description()
    , modes()
  {
    driver.assign(driverName, 0U, fa::string::npos);
    deviceName.assign(deviceNameText, 0U, fa::string::npos);
    description.assign(descriptionText, 0U, fa::string::npos);
  }

  /**
   * Memberwise copy: the two ids, the three strings, then `modes` through the vector's copy constructor. The body
   * default-constructed `modes` and assigned it afterwards, which runs `operator=` instead.
   */
  AdapterD3D9::AdapterD3D9(const AdapterD3D9&) = default;

  /**
   * Destroys adapter mode list and all descriptive string lanes.
   */
  AdapterD3D9::~AdapterD3D9() = default;

  /**
   * `modes.push_back(mode)`.
   */
  void AdapterD3D9::AddMode(
    const AdapterModeD3D9& mode
  )
  {
    modes.push_back(mode);
  }
} // namespace scfa::gal
