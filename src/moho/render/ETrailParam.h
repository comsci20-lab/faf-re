// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * Runtime trail effect scalar parameter lanes.
   */
  enum ETrailParam : std::int32_t
  {
    TRAIL_POSITION = 0,
    TRAIL_POSITION_X = 0,
    TRAIL_POSITION_Y = 1,
    TRAIL_POSITION_Z = 2,
    TRAIL_LIFETIME = 3,
    TRAIL_LENGTH = 4,
    TRAIL_SCALE = 5,
    TRAIL_LASTPARAM = 6,
  };
} // namespace moho
