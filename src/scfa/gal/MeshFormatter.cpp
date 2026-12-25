// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "MeshFormatter.h"

#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"

namespace scfa::gal
{
  std::uint8_t sMeshAllowFloat16 = 0U;
  std::uint8_t sMeshAllowInstancing = 1U;

  /**
   * Reinstalls the base vtable; nothing else to tear down.
   */
  MeshFormatter::~MeshFormatter() = default;

  /**
   * Reads the device context first, then tests the switch and the context's
   * hardware-instancing flag.
   */
  bool MeshInstancingEnabled()
  {
    const DeviceContext* const context = Device::GetInstance()->GetDeviceContext();
    return sMeshAllowInstancing != 0U && context->mHWBasedInstancing;
  }

  /**
   * Reads the device context first, then tests the switch and the context's
   * float16 flag.
   */
  bool MeshFloat16Enabled()
  {
    const DeviceContext* const context = Device::GetInstance()->GetDeviceContext();
    return sMeshAllowFloat16 != 0U && context->mSupportsFloat16;
  }
} // namespace scfa::gal
