// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Infinite line: origin and direction (unit length by convention; 24 bytes).

#include <type_traits>

#include "moho/math/Vector3.h"

namespace moho::math
{
  template <class Real>
  struct Line3
  {
    Vector3<Real> Origin;
    Vector3<Real> Direction;

    constexpr Line3() noexcept = default;
    constexpr Line3(
      const Vector3<Real>& origin,
      const Vector3<Real>& direction
    ) noexcept
      : Origin(origin)
      , Direction(direction)
    {}
  };

  using Line3f = Line3<float>;

  static_assert(sizeof(Line3f) == 24 && std::is_trivially_copyable_v<Line3f>);
} // namespace moho::math
