// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: where two height grids differ, as the parts of the terrain normal map to encode
// again (ren_NormalMapDiff).
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "scfa/core/containers/Rect2.h"

namespace moho::terrain
{
  inline constexpr std::int32_t kHeightDiffCell = 32; // samples a side of a compared cell
  inline constexpr std::int32_t kHeightDiffApron = 2; // samples around a changed cell whose texels read it

  /**
   * The cells of `width` x `height` samples (rows `width` apart) where `kept` and `now` differ, merged along a row and
   * widened by the apron, as inclusive rectangles clamped to the grid. True when they cover at most a quarter of it.
   */
  [[nodiscard]] inline bool ChangedHeightParts(
    const std::uint16_t* const kept,
    const std::uint16_t* const now,
    const std::int32_t width,
    const std::int32_t height,
    std::vector<scfa::Rect2i>& out
  )
  {
    out.clear();
    std::int64_t covered = 0;
    for (std::int32_t cellZ = 0; cellZ < height; cellZ += kHeightDiffCell) {
      const std::int32_t rowEnd = (std::min)(cellZ + kHeightDiffCell, height);
      std::int32_t runStart = -1;
      for (std::int32_t cellX = 0;; cellX += kHeightDiffCell) {
        bool changed = false; // past the last cell: closes a run that reaches the edge
        if (cellX < width) {
          const std::size_t span = static_cast<std::size_t>((std::min)(cellX + kHeightDiffCell, width) - cellX);
          for (std::int32_t z = cellZ; z < rowEnd && !changed; ++z) {
            const std::size_t at = static_cast<std::size_t>(z) * static_cast<std::size_t>(width) + cellX;
            changed = std::memcmp(kept + at, now + at, span * sizeof(std::uint16_t)) != 0;
          }
        }
        if (changed && runStart < 0) {
          runStart = cellX;
        } else if (!changed && runStart >= 0) {
          scfa::Rect2i part{};
          part.x0 = (std::max)(runStart - kHeightDiffApron, 0);
          part.z0 = (std::max)(cellZ - kHeightDiffApron, 0);
          part.x1 = (std::min)(cellX + kHeightDiffApron, width - 1);
          part.z1 = (std::min)(rowEnd + kHeightDiffApron, height - 1);
          covered += static_cast<std::int64_t>(part.x1 - part.x0 + 1) * (part.z1 - part.z0 + 1);
          out.push_back(part);
          runStart = -1;
        }
        if (cellX >= width) {
          break;
        }
      }
    }
    return covered * 4 <= static_cast<std::int64_t>(width) * height;
  }
} // namespace moho::terrain
