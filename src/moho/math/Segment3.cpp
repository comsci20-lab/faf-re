// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/math/Segment3.h"

#include <cmath>

namespace moho::math
{
  /**
   * Halves `end - start`, takes its length as the extent (sqrtf, over y*y + z*z + x*x in that order), and normalizes
   * the half vector only when the extent is positive. The origin is `start + half`, not `(start + end) / 2`.
   */
  Segment3f MakeSegment3fFromEndpoints(
    const Vector3f& start,
    const Vector3f& end
  ) noexcept
  {
    const Vector3f half{(end.x - start.x) * 0.5f, (end.y - start.y) * 0.5f, (end.z - start.z) * 0.5f};
    const float extent = std::sqrt((half.y * half.y) + (half.z * half.z) + (half.x * half.x));

    Segment3f segment{};
    segment.Origin = Vector3f{start.x + half.x, start.y + half.y, start.z + half.z};
    if (extent > 0.0f) {
      const float inverseExtent = 1.0f / extent;
      segment.Direction = Vector3f{half.x * inverseExtent, half.y * inverseExtent, half.z * inverseExtent};
    } else {
      segment.Direction = Vector3f{0.0f, 0.0f, 0.0f};
    }
    segment.Extent = extent;
    return segment;
  }
} // namespace moho::math
