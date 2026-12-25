// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Segment in centre form: origin (the midpoint), unit direction and half-length
// extent; the ends are Origin -+ Extent * Direction (28 bytes).

#include <type_traits>

#include "moho/math/Vector3.h"

namespace moho::math
{
  template <class Real>
  struct Segment3
  {
    Vector3<Real> Origin;
    Vector3<Real> Direction;
    Real Extent{};

    constexpr Segment3() noexcept = default;
    constexpr Segment3(
      const Vector3<Real>& origin,
      const Vector3<Real>& direction,
      const Real extent
    ) noexcept
      : Origin(origin)
      , Direction(direction)
      , Extent(extent)
    {}

    [[nodiscard]] constexpr Vector3<Real> GetPosEnd() const noexcept
    {
      return Origin + Extent * Direction;
    }
    [[nodiscard]] constexpr Vector3<Real> GetNegEnd() const noexcept
    {
      return Origin - Extent * Direction;
    }
  };

  using Segment3f = Segment3<float>;

  static_assert(sizeof(Segment3f) == 28 && std::is_trivially_copyable_v<Segment3f>);

  /**
   * Halves `end - start`, takes its length as the extent (sqrtf, over y*y + z*z + x*x in that order), and normalizes
   * the half vector only when the extent is positive. The origin is `start + half`, not `(start + end) / 2`.
   */
  [[nodiscard]] Segment3f MakeSegment3fFromEndpoints(const Vector3f& start, const Vector3f& end) noexcept;
} // namespace moho::math
