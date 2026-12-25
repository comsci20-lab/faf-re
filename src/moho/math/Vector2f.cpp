// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Vector2f.h"

#include <cmath>

namespace moho
{
  /**
   * Returns true when both `x` and `y` lanes are not NaN.
   */
  bool IsValidVector2f(
    const moho::math::Vector2f& value
  ) noexcept
  {
    return !std::isnan(value.x) && !std::isnan(value.y);
  }

  /**
   * Returns squared Euclidean 2D distance between two Vector2f points.
   */
  float DistanceSquared2D(
    const moho::math::Vector2f& from,
    const moho::math::Vector2f& to
  ) noexcept
  {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    return (dx * dx) + (dy * dy);
  }

  /**
   * Returns Euclidean 2D distance between two Vector2f points.
   */
  float Distance2D(
    const moho::math::Vector2f& from,
    const moho::math::Vector2f& to
  ) noexcept
  {
    return std::sqrt(DistanceSquared2D(from, to));
  }
} // namespace moho
