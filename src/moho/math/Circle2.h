// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Circle: centre and radius (12 bytes).

#include <type_traits>

#include "moho/math/Vector2.h"

namespace moho::math
{
  template <class Real>
  struct Circle2
  {
    Vector2<Real> Center;
    Real Radius{};

    constexpr Circle2() noexcept = default;
    constexpr Circle2(
      const Vector2<Real>& center,
      const Real radius
    ) noexcept
      : Center(center)
      , Radius(radius)
    {}
  };

  using Circle2f = Circle2<float>;

  static_assert(sizeof(Circle2f) == 12 && std::is_trivially_copyable_v<Circle2f>);
} // namespace moho::math
