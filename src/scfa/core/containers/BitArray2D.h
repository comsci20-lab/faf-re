// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

#include "scfa/core/containers/Rect2.h"

namespace scfa
{
  class BitArray2D
  {
  public:
    int32_t* ptr;
    int32_t size;
    int32_t width;
    int32_t height;

    /**
     * Initializes an empty bit-array view.
     */
    BitArray2D();

    /**
     * Initializes an empty bit-array then resets it to the requested size.
     */
    BitArray2D(unsigned int width, unsigned int height);

    /**
     * Copy-constructs dimensions/word storage and clones packed bit words.
     */
    BitArray2D(const BitArray2D& other);

    /**
     * Releases the backing allocation for packed bits.
     */
    ~BitArray2D();

    /**
     * Resizes and clears the bit buffer for the given logical dimensions.
     */
    void Reset(unsigned int newWidth, unsigned int newHeight);

    /**
     * Sets/clears a rectangular region in bit-packed occupancy rows.
     */
    void FillRect(int x0, int z0, int rectWidth, int rectHeight, bool fill);

    /**
     * `FillRect` over a `Rect2i` (x0, z0, x1 - x0, z1 - z0).
     */
    void FillRect(const Rect2i& rect, bool fill);

    /**
     * Finds the next set bit near `progress`, returning x/z coordinates.
     */
    [[nodiscard]] bool AnyBitSet(unsigned int* storeWidth, unsigned int* storeHeight, unsigned int* progress) const;

    /**
     * Clears one packed bit at `(x,z)` and returns the touched 32-bit word.
     */
    [[nodiscard]] int32_t* ClearBitAndReturnWord(int x, unsigned int z);

    /**
     * Returns true when any set bit intersects the queried rectangle. When `disallowNegative` is true,
     * negative/out-of-range rectangle input is treated as occupied if it overlaps a non-empty area.
     */
    [[nodiscard]] bool GetRectOr(int x0, int z0, int w, int h, bool disallowNegative) const;

    /**
     * Tests one integer rectangle against set bits and treats negative /
     * out-of-range overlap as occupied.
     */
    [[nodiscard]] bool GetRectNeg(const Rect2i& rect) const;

    /**
     * Returns true when the queried bit is set or the coordinates fall
     * outside the logical width/height.
     */
    [[nodiscard]] bool IsBitSetOrOutOfBounds(unsigned int x, unsigned int z) const;
  };

  /**
   * Runs `BitArray2D` destruction for one heap object and releases the same
   * storage via global `operator delete`.
   */
  BitArray2D* DestroyAndDeleteBitArray2D(BitArray2D* bitArray);
} // namespace scfa
