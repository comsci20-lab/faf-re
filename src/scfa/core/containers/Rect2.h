// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;

  template <typename T>
  struct Rect2
  {
    inline static RType* sType = nullptr;

    T x0;
    T z0;
    T x1;
    T z1;

    /**
     * Returns true when the rectangle does not have positive area.
     */
    [[nodiscard]] bool IsRegular() const noexcept
    {
      return x0 >= x1 || z0 >= z1;
    }

    /**
     * Inclusive/exclusive point-in-rect test (`[x0,x1) x [z0,z1)`).
     */
    [[nodiscard]] bool Contains(
      const T x,
      const T z
    ) const noexcept
    {
      return x >= x0 && x < x1 && z >= z0 && z < z1;
    }

    /**
     * Returns true when two rectangles overlap with strict interior
     * intersection and both have positive area.
     */
    [[nodiscard]] bool Overlaps(
      const Rect2& other
    ) const noexcept
    {
      return x0 < other.x1 && other.x0 < x1 && z0 < other.z1 && other.z0 < z1 && !IsRegular() && !other.IsRegular();
    }

    /**
     * Returns true when the rectangles overlap or touch edges, while still
     * requiring both rectangles to have positive area.
     */
    [[nodiscard]] bool OverlapsInclusive(
      const Rect2& other
    ) const noexcept
    {
      return x0 <= other.x1 && other.x0 <= x1 && z0 <= other.z1 && other.z0 <= z1 && !IsRegular() && !other.IsRegular();
    }

    /**
     * Returns true when two positive-area rectangles touch exactly on one
     * border axis while overlapping on the other axis.
     */
    [[nodiscard]] bool Touches(
      const Rect2& other
    ) const noexcept
    {
      if (IsRegular() || other.IsRegular()) {
        return false;
      }

      if (x0 == other.x1 || x1 == other.x0) {
        return z0 <= other.z1 && z1 >= other.z0;
      }

      if (z0 == other.z1 || z1 == other.z0) {
        return x0 <= other.x1 && x1 >= other.x0;
      }

      return false;
    }

    /**
     * Clips this rectangle to the overlap with `other`.
     */
    Rect2& IntersectWith(
      const Rect2& other
    ) noexcept
    {
      if (x0 < other.x0) {
        x0 = other.x0;
      }
      if (x1 > other.x1) {
        x1 = other.x1;
      }
      if (z0 < other.z0) {
        z0 = other.z0;
      }
      if (z1 > other.z1) {
        z1 = other.z1;
      }
      return *this;
    }

    /**
     * Loads the four bounds. The `int` and `float` specializations read
     * them in different orders (Reflection.cpp).
     */
    void MemberDeserialize(ReadArchive* archive);

    /**
     * Saves the four bounds, in the same order as `MemberDeserialize`.
     */
    void MemberSerialize(WriteArchive* archive) const;
  };

  using Rect2i = Rect2<int>;
  using Rect2f = Rect2<float>;
} // namespace scfa

namespace moho
{
  template <class T>
  using Rect2 = scfa::Rect2<T>;

  using Rect2i = scfa::Rect2i;
  using Rect2f = scfa::Rect2f;
} // namespace moho
