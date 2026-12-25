// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/math/Vector2.h"

namespace moho
{
  using Vector2f = moho::math::Vector2f;

  /**
   * Returns Euclidean 2D distance between two Vector2f points.
   */
  [[nodiscard]] float Distance2D(const moho::math::Vector2f& from, const moho::math::Vector2f& to) noexcept;

  /**
   * Returns squared Euclidean 2D distance between two Vector2f points.
   */
  [[nodiscard]] float DistanceSquared2D(const moho::math::Vector2f& from, const moho::math::Vector2f& to) noexcept;

  /**
   * Returns true when both `x` and `y` lanes are not NaN.
   */
  [[nodiscard]] bool IsValidVector2f(const moho::math::Vector2f& value) noexcept;

  static_assert(sizeof(Vector2f) == 0x08, "moho::Vector2f size must be 0x08");
} // namespace moho
