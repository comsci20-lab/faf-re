// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace moho
{
  /**
   * Packed bit storage using 32-bit words.
   *
   * Layout matches multiple binary-facing containers that store:
   * - bit count
   * - begin/end/capacity word pointers
   */
  struct SBitStorage32
  {
    std::uint32_t mBitCount;
    std::uint32_t* mWords;
    std::uint32_t* mWordsEnd;
    std::uint32_t* mWordsCapacityEnd;

    /**
     * Releases word storage and clears all metadata lanes.
     */
    void Reset();

    /**
     * Resizes packed storage for `bitCount` bits and initializes payload words.
     */
    void Resize(std::uint32_t bitCount, bool setBits);

    /**
     * Returns whether one bit is set.
     */
    [[nodiscard]]
    bool TestBit(std::uint32_t bitIndex) const;

    /**
     * Sets or clears one bit.
     */
    void SetBit(std::uint32_t bitIndex, bool enabled);
  };
} // namespace moho
