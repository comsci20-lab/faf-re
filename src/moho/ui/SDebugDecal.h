// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/Vector3.h"

namespace moho
{
  /**
   * Carries one four-corner colored debug decal quad.
   */
  struct SDebugDecal
  {
    moho::math::Vector3f corner0;
    moho::math::Vector3f corner1;
    moho::math::Vector3f corner2;
    moho::math::Vector3f corner3;
    std::uint32_t color;
  };
} // namespace moho
