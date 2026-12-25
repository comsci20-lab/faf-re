// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "moho/sim/SOCellPos.h"

namespace moho
{
  /**
   * Added in our engine implementation (dedicated-server plan WPL.23): the path navigator's cell arithmetic, moved
   * unchanged out of CAiPathNavigator.cpp's anonymous namespace so tests/sim_math can check it bit for bit.
   */
  [[nodiscard]] constexpr std::int32_t UnsignedCellCoord(
    const std::int16_t coord
  ) noexcept
  {
    return static_cast<std::int32_t>(static_cast<std::uint16_t>(coord));
  }

  /**
   * Computes Euclidean cell-space distance between two packed path cells. Sign-extending made such a target look near,
   * so the shortcut probe in UpdateCurrentPosition tested the off-map cell itself instead of a projection, failed.
   */
  [[nodiscard]] inline float CellDistance(
    const SOCellPos a,
    const SOCellPos b
  ) noexcept
  {
    const float dx = static_cast<float>(UnsignedCellCoord(a.x) - UnsignedCellCoord(b.x));
    const float dz = static_cast<float>(UnsignedCellCoord(a.z) - UnsignedCellCoord(b.z));
    return std::sqrt((dx * dx) + (dz * dz));
  }

  [[nodiscard]] inline std::int32_t ManhattanDistance(
    const SOCellPos a,
    const SOCellPos b
  ) noexcept
  {
    const std::int32_t dx = std::abs(UnsignedCellCoord(a.x) - UnsignedCellCoord(b.x));
    const std::int32_t dz = std::abs(UnsignedCellCoord(a.z) - UnsignedCellCoord(b.z));
    return dx + dz;
  }
} // namespace moho
