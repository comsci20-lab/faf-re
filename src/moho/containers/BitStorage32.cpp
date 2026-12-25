// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BitStorage32.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace moho
{
  namespace
  {
    struct BitCursor32
    {
      std::uint32_t* word;
      std::uint32_t bit;
    };

    [[nodiscard]] constexpr std::uint32_t WordCountForBits(
      const std::uint32_t bitCount
    ) noexcept
    {
      return (bitCount + 31u) >> 5u;
    }

    /**
     * Clears dynamic word-storage lanes while preserving the base-word metadata lane.
     */
    void ResetStoragePreserveBase(
      SBitStorage32& storage
    ) noexcept
    {
      storage.mBitCount = 0;
      storage.mWords = nullptr;
      storage.mWordsEnd = nullptr;
      storage.mWordsCapacityEnd = nullptr;
    }

    /**
     * Builds one `(word,bit)` cursor at storage begin and advances it by `bitOffset`.
     */
    [[nodiscard]] BitCursor32 MakeCursorAtBitOffset(
      const SBitStorage32& storage,
      const std::uint32_t bitOffset
    ) noexcept
    {
      BitCursor32 out{storage.mWords, bitOffset & 31u};
      if (out.word != nullptr) {
        out.word += (bitOffset >> 5u);
      }
      return out;
    }

    /**
     * Returns one single-bit mask for the cursor-local bit index.
     */
    [[nodiscard]] std::uint32_t CursorBitMask(
      const BitCursor32& cursor
    ) noexcept
    {
      return 1u << cursor.bit;
    }

    /**
     * Sets or clears one bit through a precomputed `(word,bit)` cursor.
     */
    void SetCursorBit(
      BitCursor32& cursor,
      const bool enabled
    ) noexcept
    {
      const std::uint32_t bitMask = CursorBitMask(cursor);
      if (enabled) {
        *cursor.word |= bitMask;
      } else {
        *cursor.word &= ~bitMask;
      }
    }

    /**
     * Returns whether one bit is set through a precomputed `(word,bit)` cursor.
     */
    [[nodiscard]] bool TestCursorBit(
      const BitCursor32& cursor
    ) noexcept
    {
      return ((*cursor.word) & CursorBitMask(cursor)) != 0u;
    }

    /**
     * Initializes one word-window triad (`begin/end/capacity`) for `wordCount` dwords.
     */
    [[nodiscard]] bool InitializeWordWindow(
      std::uint32_t*& words,
      std::uint32_t*& wordsEnd,
      std::uint32_t*& wordsCapacityEnd,
      const std::uint32_t wordCount
    )
    {
      words = nullptr;
      wordsEnd = nullptr;
      wordsCapacityEnd = nullptr;

      if (wordCount == 0u) {
        return false;
      }

      if (wordCount > 0x3FFFFFFFu) {
        throw std::length_error("SBitStorage32 word count exceeds legacy limit");
      }

      auto* const allocated = static_cast<std::uint32_t*>(::operator new(sizeof(std::uint32_t) * wordCount));
      words = allocated;
      wordsEnd = allocated;
      wordsCapacityEnd = allocated + wordCount;
      return true;
    }
  } // namespace

  /**
   * Releases word storage and clears all metadata lanes.
   */
  void SBitStorage32::Reset()
  {
    if (mWords != nullptr) {
      ::operator delete(mWords);
    }

    ResetStoragePreserveBase(*this);
  }

  /**
   * Resizes packed storage for `bitCount` bits and initializes payload words.
   */
  void SBitStorage32::Resize(
    const std::uint32_t bitCount,
    const bool setBits
  )
  {
    const std::uint32_t requiredWordCount = WordCountForBits(bitCount);
    if (requiredWordCount == 0u) {
      Reset();
      return;
    }

    const std::uint32_t currentWordCapacity =
      (mWords != nullptr && mWordsCapacityEnd != nullptr) ? static_cast<std::uint32_t>(mWordsCapacityEnd - mWords) : 0u;
    if (currentWordCapacity < requiredWordCount) {
      if (mWords == nullptr) {
        (void)InitializeWordWindow(mWords, mWordsEnd, mWordsCapacityEnd, requiredWordCount);
      } else {
        auto* const words = static_cast<std::uint32_t*>(::operator new(sizeof(std::uint32_t) * requiredWordCount));
        ::operator delete(mWords);
        mWords = words;
        mWordsCapacityEnd = words + requiredWordCount;
      }
    }

    mBitCount = bitCount;
    mWordsEnd = mWords + requiredWordCount;

    const std::uint32_t fillWord = setBits ? 0xFFFFFFFFu : 0u;
    std::fill(mWords, mWordsEnd, fillWord);

    const std::uint32_t trailingBits = (bitCount & 31u);
    if (setBits && trailingBits != 0u) {
      mWordsEnd[-1] &= ((1u << trailingBits) - 1u);
    }
  }

  /**
   * Returns whether one bit is set.
   */
  bool SBitStorage32::TestBit(
    const std::uint32_t bitIndex
  ) const
  {
    if (mWords == nullptr || bitIndex >= mBitCount) {
      return false;
    }

    const BitCursor32 cursor = MakeCursorAtBitOffset(*this, bitIndex);
    return TestCursorBit(cursor);
  }

  /**
   * Sets or clears one bit.
   */
  void SBitStorage32::SetBit(
    const std::uint32_t bitIndex,
    const bool enabled
  )
  {
    if (mWords == nullptr || bitIndex >= mBitCount) {
      return;
    }

    BitCursor32 cursor = MakeCursorAtBitOffset(*this, bitIndex);
    SetCursorBit(cursor, enabled);
  }
} // namespace moho
