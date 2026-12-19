// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

namespace scfa
{
  class Array2D
  {
  public:
    int* mData;
    int mSizeX;
    int mSizeY;

    /**
     * Clamps one candidate rectangle to valid map bounds and returns true when
     * any cell in the clamped area contains a strictly positive value.
     */
    [[nodiscard]] bool ContainsRect(int x, int z, int w, int h) const;
  };
} // namespace scfa
