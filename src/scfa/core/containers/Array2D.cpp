// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/containers/Array2D.h"

namespace scfa
{
  /**
   * Clamps one candidate rectangle to valid map bounds and returns true when
   * any cell in the clamped area contains a strictly positive value.
   */
  bool Array2D::ContainsRect(
    int x,
    int z,
    int w,
    int h
  ) const
  {
    int minX = x;
    int maxX = x + w;
    int maxZ = z + h;

    if (minX < 0 || z < 0 || maxX >= mSizeX || maxZ >= mSizeY) {
      if (minX < 0) {
        minX = 0;
      }
      if (z < 0) {
        z = 0;
      }
      if (maxX >= mSizeX) {
        maxX = mSizeX;
      }
      if (maxZ >= mSizeY) {
        maxZ = mSizeY;
      }
    }

    if (maxX <= minX || z >= maxZ) {
      return false;
    }

    int row = z;
    int baseIndex = z * mSizeX;
    while (row < maxZ) {
      for (int col = minX; col < maxX; ++col) {
        if (mData[baseIndex + col] > 0) {
          return true;
        }
      }

      ++row;
      baseIndex += mSizeX;
    }

    return false;
  }
} // namespace scfa
