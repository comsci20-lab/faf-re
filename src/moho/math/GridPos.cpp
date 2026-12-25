// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "GridPos.h"

#include <cmath>
#include <cstdint>

#include "legacy/math/X87Math.h"

namespace
{
  [[nodiscard]] int ComputeGridCellCoordinate(
    const float worldCoordinate,
    const int gridSize
  ) noexcept
  {
    const float reciprocal = 1.0f / static_cast<float>(gridSize);
    return fa::FloorToIntX87(worldCoordinate * reciprocal);
  }

} // namespace

namespace moho
{
  /**
   * Converts world-space x/z lanes into integer grid coordinates with the
   * original reciprocal-scale and frndint-adjusted floor semantics.
   */
  GridPos::GridPos(
    moho::math::Vector3f* const wldPos,
    const int gridSize
  ) noexcept
    : x(ComputeGridCellCoordinate(wldPos->x, gridSize))
    , z(ComputeGridCellCoordinate(wldPos->z, gridSize))
  {}

  int FloorSecondsToTicks(
    const float seconds
  ) noexcept
  {
    return fa::FloorToIntX87(seconds * 10.0f);
  }
} // namespace moho
