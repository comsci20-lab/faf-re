// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  struct GeomCamera3;
  class STIMap;
} // namespace moho

namespace moho::water
{
  // How far over the water ground still counts as wet: distant ground is drawn with fewer triangles, which can dip
  // below the heights they stand for, by up to 0.003 of the distance (ren_maxViewError).
  inline constexpr float kWetMargin = 8.0f;
  inline constexpr float kWetMarginByDistance = 0.01f;
  // Waves reach this far over and under the water's level, and sideways past the ground they are looked up for.
  inline constexpr float kWaveReach = 4.0f;
  // The smallest tile looked at, 2^3 units across.
  inline constexpr int kWetTier = 3;

  /**
   * Whether a view can show water where the ground is lower than `wet`, looked for in the tiles of a map from the
   * widest (`tier`) down: lowest(tier, x, z) is the lowest ground of a tile, seen(minX, minZ, maxX, maxZ) whether the
   * view reaches the water's level there. `width` and `height` are the map's units. Yes when in doubt.
   */
  template <class Lowest, class Seen>
  [[nodiscard]] bool AnyWaterSeen(
    const Lowest& lowest,
    const Seen& seen,
    const float wet,
    const int width,
    const int height,
    const int tier,
    const int x = 0,
    const int z = 0
  )
  {
    const int fromX = x << tier;
    const int fromZ = z << tier;
    if (fromX >= width || fromZ >= height || lowest(tier, x, z) >= wet) {
      return false;
    }
    const auto side = static_cast<float>(1 << tier);
    const auto minX = static_cast<float>(fromX);
    const auto minZ = static_cast<float>(fromZ);
    if (!seen(minX - kWaveReach, minZ - kWaveReach, minX + side + kWaveReach, minZ + side + kWaveReach)) {
      return false;
    }
    if (tier <= kWetTier) {
      return true;
    }
    for (int child = 0; child < 4; ++child) {
      if (AnyWaterSeen(lowest, seen, wet, width, height, tier - 1, 2 * x + (child & 1), 2 * z + (child >> 1))) {
        return true;
      }
    }
    return false;
  }

  /** Whether `camera` can show the water of `map` (`ren_WaterSkipUnseen`); always with water bodies or in the editor.
   */
  [[nodiscard]] bool WaterInView(const GeomCamera3& camera, const STIMap* map);
} // namespace moho::water
