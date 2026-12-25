// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Vector4f.h"
#include "legacy/math/X87Math.h"

#include <complex>

#include "scfa/core/containers/String.h"

namespace moho
{
  /**
   * Formats one `Vector4f` lane set as `x=%f,y=%f,z=%f,w=%f`.
   */
  fa::string ToString(
    const Vector4f& value
  )
  {
    return scfa::STR_Printf("x=%f,y=%f,z=%f,w=%f", value.x, value.y, value.z, value.w);
  }

  /**
   * float,float,float,float
   *
   * Initializes all four scalar lanes in-order.
   */
  Vector4f::Vector4f(
    const float xValue,
    const float yValue,
    const float zValue,
    const float wValue
  ) noexcept
    : x(xValue)
    , y(yValue)
    , z(zValue)
    , w(wValue)
  {}

  /**
   * Returns one scalar lane by unchecked index.
   */
  float Vector4f::operator[](
    const std::uint32_t index
  ) const noexcept
  {
    return (&x)[index];
  }

  /**
   * Returns x lane.
   */
  float Vector4f::X() const noexcept
  {
    return x;
  }

  /**
   * Returns y lane.
   */
  float Vector4f::Y() const noexcept
  {
    return y;
  }

  /**
   * Returns z lane.
   */
  float Vector4f::Z() const noexcept
  {
    return z;
  }

  /**
   * Copies all four scalar lanes from rhs.
   */
  Vector4f& Vector4f::operator=(
    const Vector4f& rhs
  ) noexcept
  {
    x = rhs.x;
    y = rhs.y;
    z = rhs.z;
    w = rhs.w;
    return *this;
  }

  /**
   * Multiplies all scalar lanes by one uniform scalar.
   */
  Vector4f& Vector4f::operator*=(
    const float scalar
  ) noexcept
  {
    x *= scalar;
    y *= scalar;
    z *= scalar;
    w *= scalar;
    return *this;
  }

} // namespace moho
