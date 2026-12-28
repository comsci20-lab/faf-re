// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <concepts>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>
#include <stdexcept>
#include <vector>

namespace fa
{
  namespace detail
  {
    /**
     * Runtime cursor for legacy vector<bool>-style word/bit iteration.
     *
     * Holds a word pointer and the bit index inside that word [0..31].
     */
    struct vector_bool_word_cursor
    {
      std::uint32_t* word;
      std::uint32_t bit;

      /**
       * Advances the cursor to the next 32-bit storage word.
       */
      vector_bool_word_cursor& AdvanceWord() noexcept
      {
        word += 1;
        return *this;
      }

      /**
       * Advances one bit, carrying to the next word when the bit index reaches 31.
       */
      vector_bool_word_cursor& Increment() noexcept
      {
        if (bit >= 31u) {
          word += 1;
          bit = 0u;
        } else {
          ++bit;
        }
        return *this;
      }

      /**
       * Moves one bit backward, borrowing from the previous word when bit index is 0.
       */
      vector_bool_word_cursor& Decrement() noexcept
      {
        if (bit != 0u) {
          --bit;
        } else {
          word -= 1;
          bit = 31u;
        }
        return *this;
      }
    };

    /**
     * Returns cursor inequality by comparing both word and bit positions.
     */
    [[nodiscard]] inline bool CursorNotEqual(
      const vector_bool_word_cursor& lhs,
      const vector_bool_word_cursor& rhs
    ) noexcept
    {
      return lhs.word != rhs.word || lhs.bit != rhs.bit;
    }

    /**
     * Returns cursor equality by comparing both word and bit positions.
     */
    [[nodiscard]] inline bool CursorEqual(
      const vector_bool_word_cursor& lhs,
      const vector_bool_word_cursor& rhs
    ) noexcept
    {
      return lhs.word == rhs.word && lhs.bit == rhs.bit;
    }

    /**
     * Fills `count` 32-bit words in `destination` using one dereferenced source word.
     */
    template <class WordT>
    [[nodiscard]] inline const WordT* FillWordsFromValuePointer(
      const WordT* const valueWordPtr,
      WordT* const destination,
      const std::size_t count
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "FillWordsFromValuePointer expects 32-bit words");
      if (count != 0u) {
        std::fill_n(destination, count, *valueWordPtr);
      }
      return valueWordPtr;
    }

    /**
     * Repeats one source word into destination for `remainingWords` iterations
     * and returns the final remaining-word count (always zero after completion).
     */
    template <class WordT>
    [[nodiscard]] inline std::size_t CopyValueWordLoop(
      std::size_t remainingWords,
      const WordT* const sourceWordPtr,
      WordT* destination
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "CopyValueWordLoop expects 32-bit words");
      while (remainingWords != 0u) {
        *destination = *sourceWordPtr;
        ++destination;
        --remainingWords;
      }
      return remainingWords;
    }

    /**
     * Moves one half-open source word range `[sourceBegin, sourceEnd)` into
     * `destination` and returns one-past the last written destination word.
     */
    template <class WordT>
    [[nodiscard]] inline WordT* MoveWordRange(
      WordT* const destination,
      const WordT* const sourceBegin,
      const WordT* const sourceEnd
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "MoveWordRange expects 32-bit words");
      const std::size_t wordCount = static_cast<std::size_t>(sourceEnd - sourceBegin);
      if (wordCount != 0u) {
        std::memmove(destination, sourceBegin, wordCount * sizeof(WordT));
      }
      return destination + wordCount;
    }

    /**
     * Moves one source word range `[sourceBegin, sourceEnd)` so the copied block
     * ends at `destinationEnd`, and returns the destination begin pointer.
     */
    template <class WordT>
    [[nodiscard]] inline WordT* MoveWordRangeToEnd(
      WordT* const destinationEnd,
      const WordT* const sourceBegin,
      const WordT* const sourceEnd
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "MoveWordRangeToEnd expects 32-bit words");
      const std::size_t wordCount = static_cast<std::size_t>(sourceEnd - sourceBegin);
      WordT* const destinationBegin = destinationEnd - wordCount;
      if (wordCount != 0u) {
        std::memmove(destinationBegin, sourceBegin, wordCount * sizeof(WordT));
      }
      return destinationBegin;
    }

    /**
     * Dereferences one value-pointer slot, fills `count` words in destination,
     * and returns the dereferenced value pointer.
     */
    template <class WordT>
    [[nodiscard]] inline const WordT* FillWordsFromReferencedValuePointer(
      const WordT* const* const referencedValuePtr,
      WordT* const destination,
      const std::size_t count
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "FillWordsFromReferencedValuePointer expects 32-bit words");
      const WordT* const valuePtr = *referencedValuePtr;
      if (count != 0u) {
        std::fill_n(destination, count, *valuePtr);
      }
      return valuePtr;
    }

    /**
     * Fills one destination word range `[destinationBegin, destinationEnd)` from
     * one source value pointer and returns destination end.
     */
    template <class WordT>
    [[nodiscard]] inline WordT* FillWordRangeFromValuePointer(
      WordT* destinationBegin,
      WordT* const destinationEnd,
      const WordT* const valueWordPtr
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "FillWordRangeFromValuePointer expects 32-bit words");
      while (destinationBegin != destinationEnd) {
        *destinationBegin = *valueWordPtr;
        ++destinationBegin;
      }
      return destinationBegin;
    }

    /**
     * Moves `wordCount` 32-bit words from `source` into `destination`.
     */
    template <class WordT>
    [[nodiscard]] inline WordT* MoveWords(
      const WordT* const source,
      const std::size_t wordCount,
      WordT* const destination
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "MoveWords expects 32-bit words");
      std::memmove(destination, source, wordCount * sizeof(WordT));
      return destination;
    }

    /**
     * Moves `wordCount` words from `source` to `destination` and returns one
     * passthrough tag argument unchanged.
     */
    template <class WordT, class TagT>
    [[nodiscard]] inline TagT MoveWordsAndReturnTag(
      const WordT* const source,
      WordT* const destination,
      const std::size_t wordCount,
      const TagT passthroughTag
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "MoveWordsAndReturnTag expects 32-bit words");
      std::memmove(destination, source, wordCount * sizeof(WordT));
      return passthroughTag;
    }

    /**
     * Returns the high byte from one 32-bit word.
     */
    [[nodiscard]] inline std::uint8_t HighByteOfWord(
      const std::uint32_t value
    ) noexcept
    {
      return static_cast<std::uint8_t>((value >> 8) & 0xFFu);
    }

    /**
     * Returns true when `value` is non-zero and has exactly one bit set.
     */
    [[nodiscard]] inline bool IsSingleBitSetNonZero(
      const std::uint32_t value
    ) noexcept
    {
      return value != 0u && ((value & (value - 1u)) == 0u);
    }

    /**
     * Returns index of the highest set bit in a non-zero 32-bit value.
     */
    [[nodiscard]] inline int HighestSetBitIndex(
      std::uint32_t value
    ) noexcept
    {
      assert(value != 0u);
      int index = 0;
      while ((value >>= 1u) != 0u) {
        ++index;
      }
      return index;
    }

    /**
     * Returns one integer argument unchanged.
     */
    [[nodiscard]] inline int IdentityInt(
      const int value
    ) noexcept
    {
      return value;
    }

    /**
     * Runtime dword view: one leading 32-bit metadata word, then begin, end and capacity end.
     */
    struct vector_bool_storage
    {
      std::uint32_t prefix;
      std::uint32_t* begin;
      std::uint32_t* end;
      std::uint32_t* capacityEnd;
    };

    /**
     * Initializes begin/end/capacity dwords for one requested word count.
     */
    template <class ThrowTooLongFn, class AllocateWordsFn>
    [[nodiscard]] inline bool InitializeWordStorage(
      vector_bool_storage* const view,
      const std::size_t wordCount,
      ThrowTooLongFn throwTooLong,
      AllocateWordsFn allocateWords
    )
    {
      if (wordCount > 0x3FFFFFFFu) {
        throwTooLong();
      }

      std::uint32_t* const words = (wordCount != 0u)
        ? static_cast<std::uint32_t*>(allocateWords(static_cast<unsigned int>(wordCount)))
        : static_cast<std::uint32_t*>(::operator new(0));

      view->begin = words;
      view->end = words;
      view->capacityEnd = words + wordCount;
      return true;
    }

    /**
     * Inserts `count` copies of `fillValue` at `insertAt` in one legacy dword
     * vector, preserving VC8 growth/shift behavior.
     */
    template <class ThrowTooLongFn, class AllocateWordsFn>
    [[nodiscard]] inline std::uint32_t* InsertFillWords(
      vector_bool_storage* const view,
      std::uint32_t* insertAt,
      const std::size_t count,
      const std::uint32_t fillValue,
      ThrowTooLongFn throwTooLong,
      AllocateWordsFn allocateWords
    )
    {
      if (count == 0u) {
        return insertAt;
      }

      const std::size_t currentSize = static_cast<std::size_t>(view->end - view->begin);
      const std::size_t currentCapacity = static_cast<std::size_t>(view->capacityEnd - view->begin);
      const std::size_t insertIndex = static_cast<std::size_t>(insertAt - view->begin);

      if (count > (0x3FFFFFFFu - currentSize)) {
        throwTooLong();
      }

      if (currentCapacity >= currentSize + count) {
        const std::size_t tailCount = static_cast<std::size_t>(view->end - insertAt);
        if (tailCount < count) {
          (void)MoveWordRange(insertAt + count, insertAt, view->end);
          view->end += count;
          (void)FillWordsFromValuePointer(&fillValue, insertAt, count);
          return insertAt;
        }

        (void)MoveWordRange(view->end, view->end - count, view->end);
        view->end += count;
        (void)MoveWordRange(insertAt + count, insertAt, view->end - count);
        (void)FillWordsFromValuePointer(&fillValue, insertAt, count);
        return insertAt;
      }

      std::size_t newCapacity = currentCapacity + (currentCapacity >> 1);
      if (newCapacity < (currentSize + count)) {
        newCapacity = currentSize + count;
      }
      if (newCapacity > 0x3FFFFFFFu) {
        newCapacity = currentSize + count;
      }

      std::uint32_t* const newBegin = (newCapacity != 0u)
        ? static_cast<std::uint32_t*>(allocateWords(static_cast<unsigned int>(newCapacity)))
        : static_cast<std::uint32_t*>(::operator new(0));
      std::uint32_t* const newInsert = newBegin + insertIndex;

      (void)MoveWordRange(newBegin, view->begin, view->begin + insertIndex);
      (void)FillWordsFromValuePointer(&fillValue, newInsert, count);
      (void)MoveWordRange(newInsert + count, insertAt, view->end);

      if (view->begin != nullptr) {
        ::operator delete(view->begin);
      }

      view->begin = newBegin;
      view->end = newBegin + (currentSize + count);
      view->capacityEnd = newBegin + newCapacity;
      return newInsert;
    }

    /**
     * Inserts one word value at `insertAt` in one legacy dword vector.
     */
    template <class ThrowTooLongFn, class AllocateWordsFn>
    [[nodiscard]] inline std::uint32_t* InsertWord(
      vector_bool_storage* const view,
      std::uint32_t* const insertAt,
      const std::uint32_t value,
      ThrowTooLongFn throwTooLong,
      AllocateWordsFn allocateWords
    )
    {
      return InsertFillWords(view, insertAt, 1u, value, throwTooLong, allocateWords);
    }

    /**
     * Stores bit-count prefix, trims extra words through caller-provided eraser,
     * and masks tail bits in the last retained word.
     */
    template <class EraseWordRangeFn>
    [[nodiscard]] inline std::uint32_t NormalizeBitCountAndTrimTail(
      vector_bool_storage* const view,
      const std::uint32_t bitCount,
      EraseWordRangeFn eraseWordRange
    )
    {
      const std::size_t requiredWordCount = static_cast<std::size_t>((bitCount + 31u) >> 5u);
      if (view->begin != nullptr) {
        const std::size_t currentWordCount = static_cast<std::size_t>(view->end - view->begin);
        if (requiredWordCount < currentWordCount) {
          eraseWordRange(view, view->begin + requiredWordCount, view->end);
        }
      }

      view->prefix = bitCount;
      const std::uint32_t trailingBits = bitCount & 0x1Fu;
      if (trailingBits != 0u && requiredWordCount != 0u && view->begin != nullptr) {
        view->begin[requiredWordCount - 1u] &= ((1u << trailingBits) - 1u);
      }
      return bitCount;
    }

    /**
     * Ensures logical word count by delegating grow/erase operations while
     * preserving legacy pointer update ordering.
     */
    template <class GrowWordsFn, class EraseWordRangeFn>
    [[nodiscard]] inline std::size_t ResizeWordStorage(
      vector_bool_storage* const view,
      const std::size_t desiredWordCount,
      const std::uint32_t fillWord,
      GrowWordsFn growWords,
      EraseWordRangeFn eraseWordRange
    )
    {
      const std::size_t currentWordCount =
        (view->begin != nullptr) ? static_cast<std::size_t>(view->end - view->begin) : 0u;

      if (desiredWordCount > currentWordCount) {
        growWords(view, view->end, desiredWordCount - currentWordCount, fillWord);
      } else if (view->begin != nullptr && desiredWordCount < currentWordCount) {
        eraseWordRange(view, view->begin + desiredWordCount, view->end);
      }
      return desiredWordCount;
    }

    /**
     * Copies one 32-bit word-pointer from a source slot into destination.
     */
    [[nodiscard]] inline std::uint32_t** CopyWordPointerSlot(
      std::uint32_t** const destination,
      std::uint32_t* const* const sourceSlot
    ) noexcept
    {
      *destination = *sourceSlot;
      return destination;
    }

    /**
     * Stores one 32-bit word pointer and returns the destination slot.
     */
    [[nodiscard]] inline std::uint32_t** SetWordPointer(
      std::uint32_t** const destination,
      std::uint32_t* const value
    ) noexcept
    {
      *destination = value;
      return destination;
    }

    /**
     * Stores one 32-bit word value and returns the destination slot.
     */
    [[nodiscard]] inline std::uint32_t* SetWordSlotValue(
      std::uint32_t* const destination,
      const std::uint32_t value
    ) noexcept
    {
      *destination = value;
      return destination;
    }

    /**
     * Zeros one 32-bit slot and returns the same slot pointer.
     */
    [[nodiscard]] inline std::uint32_t* ZeroWordSlot(
      std::uint32_t* const slot
    ) noexcept
    {
      *slot = 0u;
      return slot;
    }

    /**
     * Copies one 32-bit word from `source` when `destination` is non-null
     * and returns the destination slot.
     */
    [[nodiscard]] inline std::uint32_t* CopyWordSlotIfNonNull(
      std::uint32_t* const destination,
      const std::uint32_t* const source
    ) noexcept
    {
      if (destination != nullptr) {
        *destination = *source;
      }
      return destination;
    }

    /**
     * Initializes a vector<bool>-style cursor from a word pointer and clears bit index.
     */
    [[nodiscard]] inline vector_bool_word_cursor* SetCursorWordAndClearBit(
      vector_bool_word_cursor* const cursor,
      std::uint32_t* const word
    ) noexcept
    {
      cursor->word = word;
      cursor->bit = 0u;
      return cursor;
    }

    /**
     * Loads one source word slot into a cursor and clears its bit index.
     */
    [[nodiscard]] inline vector_bool_word_cursor* SetCursorFromWordSlotAndClearBit(
      vector_bool_word_cursor* const cursor,
      std::uint32_t* const* const sourceSlot
    ) noexcept
    {
      cursor->word = *sourceSlot;
      cursor->bit = 0u;
      return cursor;
    }

    /**
     * Copies one source cursor bit value into destination cursor bit index.
     */
    [[nodiscard]] inline vector_bool_word_cursor* CopyBitAtCursor(
      vector_bool_word_cursor* const destination,
      const vector_bool_word_cursor& source
    ) noexcept
    {
      const std::uint32_t sourceMask = (1u << source.bit);
      const std::uint32_t destinationMask = (1u << destination->bit);
      if ((*source.word & sourceMask) == 0u) {
        *destination->word &= ~destinationMask;
      } else {
        *destination->word |= destinationMask;
      }
      return destination;
    }

    /**
     * Copies bits from one source cursor range into destination cursor range
     * in forward order and stores resulting destination cursor.
     */
    [[nodiscard]] inline vector_bool_word_cursor* CopyBitCursorRangeForward(
      vector_bool_word_cursor* const outDestinationCursor,
      vector_bool_word_cursor sourceCursor,
      const vector_bool_word_cursor sourceEnd,
      vector_bool_word_cursor destinationCursor
    ) noexcept
    {
      while (sourceCursor.word != sourceEnd.word || sourceCursor.bit != sourceEnd.bit) {
        const std::uint32_t sourceMask = (1u << sourceCursor.bit);
        const std::uint32_t destinationMask = (1u << destinationCursor.bit);
        if ((*sourceCursor.word & sourceMask) != 0u) {
          *destinationCursor.word |= destinationMask;
        } else {
          *destinationCursor.word &= ~destinationMask;
        }

        if (destinationCursor.bit >= 31u) {
          destinationCursor.bit = 0u;
          ++destinationCursor.word;
        } else {
          ++destinationCursor.bit;
        }

        if (sourceCursor.bit >= 31u) {
          sourceCursor.bit = 0u;
          ++sourceCursor.word;
        } else {
          ++sourceCursor.bit;
        }
      }

      *outDestinationCursor = destinationCursor;
      return outDestinationCursor;
    }

    /**
     * Sets or clears each bit in destination cursor range from one boolean slot
     * and returns resulting destination word pointer.
     */
    [[nodiscard]] inline std::uint32_t* FillBitCursorRangeFromBooleanSlot(
      const bool* const sourceBoolean,
      vector_bool_word_cursor destinationCursor,
      const vector_bool_word_cursor destinationEnd
    ) noexcept
    {
      const bool setBit = (*sourceBoolean != false);
      while (destinationCursor.word != destinationEnd.word || destinationCursor.bit != destinationEnd.bit) {
        const std::uint32_t destinationMask = (1u << destinationCursor.bit);
        if (setBit) {
          *destinationCursor.word |= destinationMask;
        } else {
          *destinationCursor.word &= ~destinationMask;
        }

        if (destinationCursor.bit >= 31u) {
          destinationCursor.bit = 0u;
          ++destinationCursor.word;
        } else {
          ++destinationCursor.bit;
        }
      }

      return destinationCursor.word;
    }

    /**
     * Copies bits from one source cursor range into destination cursor range
     * in reverse order and stores resulting destination cursor.
     */
    [[nodiscard]] inline vector_bool_word_cursor* CopyBitCursorRangeBackward(
      vector_bool_word_cursor* const outDestinationCursor,
      const vector_bool_word_cursor sourceBegin,
      vector_bool_word_cursor sourceEnd,
      vector_bool_word_cursor destinationEnd
    ) noexcept
    {
      while (sourceBegin.word != sourceEnd.word || sourceBegin.bit != sourceEnd.bit) {
        if (sourceEnd.bit != 0u) {
          --sourceEnd.bit;
        } else {
          --sourceEnd.word;
          sourceEnd.bit = 31u;
        }

        if (destinationEnd.bit != 0u) {
          --destinationEnd.bit;
        } else {
          --destinationEnd.word;
          destinationEnd.bit = 31u;
        }

        const std::uint32_t sourceMask = (1u << sourceEnd.bit);
        const std::uint32_t destinationMask = (1u << destinationEnd.bit);
        if ((*sourceEnd.word & sourceMask) != 0u) {
          *destinationEnd.word |= destinationMask;
        } else {
          *destinationEnd.word &= ~destinationMask;
        }
      }

      *outDestinationCursor = destinationEnd;
      return outDestinationCursor;
    }

    /**
     * Stores `base + wordOffset` into one pointer destination slot.
     */
    [[nodiscard]] inline std::uint32_t** SetWordPointerFromBaseOffset(
      std::uint32_t** const destination,
      std::uint32_t* const base,
      const int wordOffset
    ) noexcept
    {
      *destination = base + wordOffset;
      return destination;
    }

    /**
     * Executes one insertion and then rebinds output pointer to the same
     * logical word offset in possibly reallocated storage.
     */
    template <class InsertAtWordFn>
    [[nodiscard]] inline std::uint32_t** RebindWordPointerAfterInsert(
      std::uint32_t** const outPointer,
      vector_bool_storage* const view,
      std::uint32_t* const sourceWord,
      InsertAtWordFn insertAtWord
    )
    {
      int sourceWordOffset = 0;
      if (view->begin != nullptr && view->end != view->begin) {
        sourceWordOffset = static_cast<int>(sourceWord - view->begin);
      }

      insertAtWord(view, sourceWord);
      *outPointer = view->begin + sourceWordOffset;
      return outPointer;
    }

    /**
     * Adds one word offset to an existing pointer slot in place.
     */
    [[nodiscard]] inline std::uint32_t** AdvanceWordPointerInPlace(
      std::uint32_t** const destination,
      const int wordOffset
    ) noexcept
    {
      *destination += wordOffset;
      return destination;
    }

    /**
     * Returns the signed word-distance between two pointers.
     */
    [[nodiscard]] inline int WordPointerDistance(
      const std::uint32_t* const lhs,
      const std::uint32_t* const rhs
    ) noexcept
    {
      return static_cast<int>(lhs - rhs);
    }

    /**
     * Returns pointer equality for one-word iterators.
     */
    [[nodiscard]] inline bool WordPointerEqual(
      const std::uint32_t* const lhs,
      const std::uint32_t* const rhs
    ) noexcept
    {
      return lhs == rhs;
    }

    /**
     * Returns pointer strict-less relation.
     */
    [[nodiscard]] inline bool WordPointerLess(
      const std::uint32_t* const lhs,
      const std::uint32_t* const rhs
    ) noexcept
    {
      return lhs < rhs;
    }

    /**
     * Returns pointer inequality for one-word iterators.
     */
    [[nodiscard]] inline bool WordPointerNotEqual(
      const std::uint32_t* const lhs,
      const std::uint32_t* const rhs
    ) noexcept
    {
      return lhs != rhs;
    }

    /**
     * Swaps two 32-bit words in place.
     */
    template <class WordT>
    [[nodiscard]] inline WordT* SwapWords(
      WordT* const lhs,
      WordT* const rhs
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "SwapWords expects 32-bit words");
      const WordT tmp = *lhs;
      *lhs = *rhs;
      *rhs = tmp;
      return lhs;
    }

    /**
     * Advances vector<bool>-style cursor by a signed bit delta.
     */
    [[nodiscard]] inline vector_bool_word_cursor* AdvanceCursorBits(
      vector_bool_word_cursor* const cursor,
      const int bitDelta
    ) noexcept
    {
      if (bitDelta != 0) {
        if (bitDelta >= 0 || cursor->bit >= static_cast<std::uint32_t>(-bitDelta)) {
          const std::uint32_t advancedBits = static_cast<std::uint32_t>(static_cast<int>(cursor->bit) + bitDelta);
          cursor->word += advancedBits >> 5;
          cursor->bit = advancedBits & 0x1Fu;
        } else {
          const int advancedBits = static_cast<int>(cursor->bit) + bitDelta;
          cursor->word += -1 - ((-1 - advancedBits) >> 5);
          cursor->bit = static_cast<std::uint32_t>(advancedBits) & 0x1Fu;
        }
      }

      return cursor;
    }

    /**
     * Loads one source word slot into a cursor, clears bit index, then advances
     * by signed bit delta.
     */
    [[nodiscard]] inline vector_bool_word_cursor* SetCursorFromWordSlotAndAdvanceBits(
      vector_bool_word_cursor* const cursor,
      std::uint32_t* const* const sourceSlot,
      const int bitDelta
    ) noexcept
    {
      (void)SetCursorFromWordSlotAndClearBit(cursor, sourceSlot);
      if (bitDelta != 0) {
        (void)AdvanceCursorBits(cursor, bitDelta);
      }
      return cursor;
    }

    /**
     * Copies one cursor and applies a signed bit offset to the copy.
     */
    [[nodiscard]] inline vector_bool_word_cursor* CopyCursorAndAdvance(
      vector_bool_word_cursor* const destination,
      const vector_bool_word_cursor& source,
      const int bitDelta
    ) noexcept
    {
      *destination = source;
      (void)AdvanceCursorBits(destination, bitDelta);
      return destination;
    }

    /**
     * Computes signed bit distance from `from` cursor to `to` cursor.
     */
    [[nodiscard]] inline int CursorBitDistance(
      const vector_bool_word_cursor& from,
      const vector_bool_word_cursor& to
    ) noexcept
    {
      return static_cast<int>(to.bit + 32 * (to.word - from.word) - from.bit);
    }

    /**
     * Returns word span count when begin pointer is present; otherwise returns zero.
     */
    [[nodiscard]] inline std::size_t WordSpanCountFromOptionalBegin(
      const std::uint32_t* const begin,
      const std::uint32_t* const end
    ) noexcept
    {
      if (begin == 0) {
        return 0u;
      }

      return static_cast<std::size_t>(end - begin);
    }

    /**
     * Erases one shifted word range `[source, endWord)` into `destination`,
     * updates `endWord`, and stores destination as the return iterator slot.
     */
    template <class WordT>
    [[nodiscard]] inline WordT** EraseWordRangeAndStoreDestination(
      WordT** const destinationOut,
      WordT*& endWord,
      WordT* const destination,
      const WordT* const source
    ) noexcept
    {
      static_assert(sizeof(WordT) == sizeof(std::uint32_t), "EraseWordRangeAndStoreDestination expects 32-bit words");
      if (destination != source) {
        const std::size_t wordCount = static_cast<std::size_t>(endWord - source);
        if (wordCount != 0u) {
          std::memmove(destination, source, wordCount * sizeof(WordT));
        }
        endWord = destination + wordCount;
      }

      *destinationOut = destination;
      return destinationOut;
    }

    /**
     * Returns the legacy `-1` sentinel used by VC8 vector<bool> helpers.
     */
    [[nodiscard]] inline int NegativeOneSentinel() noexcept
    {
      return -1;
    }

    /**
     * Converts bit count to storage-word count using 32-bit words.
     */
    [[nodiscard]] inline std::size_t BitCountToWordCount(
      const std::size_t bitCount
    ) noexcept
    {
      return (bitCount + 31u) >> 5;
    }

    /**
     * Throws `std::length_error` with the VC8 vector<bool> overflow message.
     */
    [[noreturn]] inline void ThrowVectorBoolTooLong()
    {
      throw std::length_error("vector<bool> overlong");
    }
  } // namespace detail

  namespace detail
  {
    /**
     * VC8's `_Allocate(count, (T*)0)` from `<xmemory>`: refuses a count whose byte size would wrap 32 bits with
     * `bad_alloc`, otherwise one raw `operator new`.
     */
    template <class T>
    [[nodiscard]] inline T* allocate_checked(
      const std::size_t count
    )
    {
      if (count != 0 && (static_cast<std::size_t>(0xFFFFFFFFu) / count) < sizeof(T)) {
        throw std::bad_alloc();
      }
      return static_cast<T*>(::operator new(count * sizeof(T)));
    }
  } // namespace detail

  /**
   * Vector with the VC8 growth rules. Stores three pointers: begin, end and capacity-end.
   * Provides a minimal modern API: reserve/resize/push_back/emplace_back/clear,
   * copy/move, and conversions to/from std::vector<T>.
   */
  template <class T>
  class vector
  {
  public:
    // `iterator`/`const_iterator` are public (unlike the fields below) so
    // that generic code written against this container -- e.g.
    // `boost::range_iterator<fa::vector<T>>` resolving
    // `boost::algorithm::split`'s `SequenceSequenceT` for
    // `BuildLobbyIgnoreNameList` (`CMatchLobby.cpp`) -- can name them, the same
    // way every real STL/Dinkumware container exposes its iterator
    // typedefs publicly. Purely a visibility fix: both aliases already
    // existed with this exact meaning, just unreachable from outside the
    // class.
    using iterator = T*;
    using const_iterator = const T*;

  private:
    T* first_;
    T* last_;
    T* end_;

  public:
    /**
     * Default constructor: empty
     */
    vector() noexcept
      : first_(nullptr)
      , last_(nullptr)
      , end_(nullptr)
    {}

    /** real `vector(size_type _Count)` constructor does not value-construct each slot independently. */
    explicit vector(
      std::size_t count
    )
      : vector(count, T())
    {}

    /**
     * Construct with count copies of value
     */
    vector(
      std::size_t count,
      const T& value
    )
      : vector()
    {
      // VC8: `if (_Buy(count)) { try { _Mylast = _Ufill(_Myfirst, count,
      // value); } catch (...) { _Tidy(); throw; } }`.
      if (buy(count)) {
        try {
          uninit_fill_n(first_, count, value);
          last_ = first_ + count;
        } catch (...) {
          tidy();
          throw;
        }
      }
    }

    /**
     * `fa::vector<moho::CMatchLobby's fa::string>::vector(InputIt, InputIt)`
     * for `boost::algorithm::split`'s `SequenceSequenceT Tmp(itBegin, itEnd);`
     * step in `func_GetIgnoreNames` (`CMatchLobby.cpp`,
     * `BuildLobbyIgnoreNameList`). This member models that same generic
     * (always-single-pass) shape rather than trying to distinguish iterator
     * categories, since nothing in this codebase's own container types provides
     * a smaller-than- forward-but-labelled-forward iterator otherwise.
     *
     * Construct from an iterator range, inserting one element per step.
     *
     * Guarded against `InputIt` deducing to an integral type so that
     * `vector(count, value)`-shaped calls keep resolving to the
     * count/value constructor above instead of this one (the classic
     * `vector(InputIt,InputIt)` vs. `vector(size_type,const T&)`
     * overload-resolution pitfall).
     */
    template <class InputIt>
      requires(!std::is_integral_v<InputIt>)
    vector(
      InputIt first,
      InputIt last
    )
      : vector()
    {
      for (; first != last; ++first) {
        push_back(*first);
      }
    }

    /**
     * Construct from std::vector (copy)
     */
    explicit vector(
      const std::vector<T>& src
    )
      : vector()
    {
      if (!src.empty()) {
        reserve(src.size());
        uninit_copy_n(src.data(), src.size(), first_);
        last_ = first_ + src.size();
      }
    }

    /**
     * No further evidence found; left un-rather than force a citation.
     *
     * Copy constructor (deep copy)
     */
    /**
     * Previously transcribed into `GeomCamera3.cpp` as
     * `CloneGeomCameraVectorStorage` / `CloneDwordVectorStorage`, two
     * orphaned `[[maybe_unused]]` free functions that reached into a
     * `{begin, end, capacityEnd}` triple from outside the container. The
     * source line is a vector copy, which is this constructor.
     */
    /**
     * three pointers (it is raw memory, so there is nothing to free), checks `max_size()`, allocates exactly the
     * source's element count and copies `[begin, end)`. That is this constructor, not an assignment.
     */
    vector(
      const vector& other
    )
      : vector()
    {
      // VC8: `if (_Buy(other.size())) { try { _Mylast = _Ucopy(...); }
      // catch (...) { _Tidy(); throw; } }`.
      const std::size_t n = other.size();
      if (buy(n)) {
        try {
          uninit_copy_n(other.first_, n, first_);
          last_ = first_ + n;
        } catch (...) {
          tidy();
          throw;
        }
      }
    }

    /**
     * Move constructor (steals pointers)
     */
    vector(
      vector&& other
    ) noexcept
      : first_(other.first_)
      , last_(other.last_)
      , end_(other.end_)
    {
      other.first_ = other.last_ = other.end_ = nullptr;
    }

    /**
     * all three pointers. MSVC emits the call automatically because `mReconDat` is `moho::ReconBlip`'s last-declared
     * member.
     */
    ~vector()
    {
      destroy_all();
      deallocate_all();
    }

    /**
     * The VC8 assign shape this member's `assign()` helper implements: a self-assignment check, then a
     * source-longer-than-capacity branch calling `copy_or_move_assign` over the retained prefix.
     */
    vector& operator=(
      const vector& rhs
    )
    {
      if (this == &rhs)
        return *this;
      // VC8's four arms: empty source clears; a source that fits the
      // live range assigns over it and destroys the excess; one that
      // fits the capacity assigns the live prefix and copy-constructs
      // the rest; anything larger tears the old block down and buys a
      // fresh one of exactly the source's size.
      const std::size_t n = rhs.size();
      if (n == 0) {
        clear();
      } else if (n <= size()) {
        copy_or_move_assign(first_, rhs.first_, n);
        destroy_range(first_ + n, last_);
        last_ = first_ + n;
      } else if (n <= capacity()) {
        const std::size_t cur = size();
        copy_or_move_assign(first_, rhs.first_, cur);
        uninit_copy_n(rhs.first_ + cur, n - cur, first_ + cur);
        last_ = first_ + n;
      } else {
        tidy();
        if (buy(n)) {
          uninit_copy_n(rhs.first_, n, first_);
          last_ = first_ + n;
        }
      }
      return *this;
    }

    /**
     * Move assignment (steals pointers)
     */
    vector& operator=(
      vector&& rhs
    ) noexcept
    {
      if (this == &rhs)
        return *this;
      destroy_all();
      deallocate_all();
      first_ = rhs.first_;
      last_ = rhs.last_;
      end_ = rhs.end_;
      rhs.first_ = rhs.last_ = rhs.end_ = nullptr;
      return *this;
    }

    /**
     * Returns the first element pointer (`first_`).
     */
    T* begin() const noexcept
    {
      return first_;
    }

    /**
     * Returns the one-past-end pointer (`last_`).
     */
    T* end() const noexcept
    {
      return last_;
    }
    [[nodiscard]] bool empty() const noexcept
    {
      return first_ == last_;
    }
    /**
     * Returns element count from retained `[first_, last_)` range.
     */
    [[nodiscard]] std::size_t size() const noexcept
    {
      return static_cast<std::size_t>(last_ - first_);
    }
    /**
     * Returns reserved element capacity from retained `[first_, end_)` range.
     */
    [[nodiscard]] std::size_t capacity() const noexcept
    {
      return static_cast<std::size_t>(end_ - first_);
    }
    T& operator[](
      std::size_t i
    ) const noexcept
    {
      return first_[i];
    }
    /**
     * Returns raw pointer to element slot at `index` in the active range.
     */
    T* ptr_at(
      std::size_t index
    ) const noexcept
    {
      return first_ + index;
    }
    T* data() const noexcept
    {
      return first_;
    }

    /**
     * Front element (no check) A trivial 2-instruction return-by-value form of this member (`*out = *first_`, `out` a
     * hidden return-value pointer, `first_` read from `this+4`) is byte-identical across 133 confirmed instantiations.
     */
    T& front() const noexcept
    {
      return *first_;
    }

    /**
     * Back element (no check)
     */
    T& back() const noexcept
    {
      return *(last_ - 1);
    }

    /**
     * Reserve storage for at least new_cap elements
     */
    /**
     * Reserve at least `newCap` elements without changing size. VC8's `reserve()` guards against an unrepresentable
     * request itself (`_Xlen()`, `std::length_error("vector<T> too long")`) before ever reaching the allocator.
     */
    void reserve(
      const std::size_t newCap
    )
    {
      if (newCap <= capacity()) {
        return;
      }
      if (newCap > max_size()) {
        throw_too_long();
      }
      reallocate_to(newCap);
    }

    /**
     * Resizes logical element count to `newSize` by erasing tail elements when shrinking or value-initializing appended
     * slots when growing.
     */
    void resize(
      std::size_t newSize
    )
    {
      // VC8 defines this as `resize(_Newsize, _Ty())`.
      resize(newSize, T());
    }

    void resize(
      std::size_t newSize,
      const T& value
    )
    {
      const std::size_t cur = size();
      if (cur < newSize) {
        insert(last_, newSize - cur, value);
      } else if (newSize < cur) {
        erase(first_ + newSize, last_);
      }
    }

    /**
     * Clear all elements; keep capacity
     *
     * Collapses logical range to empty by rebasing `last_` to `first_`.
     */
    void clear() noexcept
    {
      destroy_all();
      last_ = first_;
    }

    /**
     * Full teardown while leaving the vector reusable: destroys the live element range, releases the storage block, and
     * clears the `{first_, last_, end_}` triplet.
     */
    void tidy() noexcept
    {
      destroy_all();
      deallocate_all();
    }

    /**
     * Exchange contents with another vector. Swaps the three data-range pointers `{first_, last_, end_}` with `other`.
     */
    void swap(
      vector& other
    ) noexcept
    {
      T* const otherFirst = other.first_;
      T* const otherLast = other.last_;
      T* const otherEnd = other.end_;
      other.first_ = first_;
      other.last_ = last_;
      other.end_ = end_;
      first_ = otherFirst;
      last_ = otherLast;
      end_ = otherEnd;
    }

    /**
     * Drops the storage pointers WITHOUT destroying elements or freeing the block -- the container stops owning what it
     * points at. This is not a `_Tidy()` and must not become one.
     */
    void release_storage_without_free() noexcept
    {
      first_ = nullptr;
      last_ = nullptr;
      end_ = nullptr;
    }

    void push_back(
      const T& value
    )
    {
      if (last_ != end_) {
        ::new (static_cast<void*>(last_)) T(value);
        ++last_;
      } else {
        (void)insert(last_, value);
      }
    }

    /**
     * Added in our engine implementation: makes room behind the last element, within the capacity, and returns the new
     * element's index.
     */
    std::size_t append_unconstructed() noexcept
    {
      return static_cast<std::size_t>(last_++ - first_);
    }

    /// The same for `count` elements; returns the first one's index.
    std::size_t append_unconstructed(
      const std::size_t count
    ) noexcept
    {
      const std::size_t first = size();
      last_ += count;
      return first;
    }

    /** Push by rvalue */
    void push_back(
      T&& value
    )
    {
      ensure_grow_for(1);
      ::new (static_cast<void*>(last_)) T(std::move(value));
      ++last_;
    }

    /**
     * Emplace in-place
     */
    template <class... Args>
    T& emplace_back(
      Args&&... args
    )
    {
      ensure_grow_for(1);
      ::new (static_cast<void*>(last_)) T(std::forward<Args>(args)...);
      return *(last_++);
    }

    /**
     * Pop last. VC8's `pop_back`: `if (!empty()) { _Destroy(_Mylast - 1, _Mylast); --_Mylast; }`.
     * `CEntityDbBoundedPropQueueRuntime::PopAt` shows it inlined: the size test, `destroy_range` over the last node.
     */
    void pop_back() noexcept
    {
      if (!empty()) {
        destroy_range(last_ - 1, last_);
        --last_;
      }
    }

    /**
     * Drops the last element without running its destructor.
     *
     * Running `~T()` there would walk a chain the node is no longer part of.
     */
    void pop_back_no_destroy() noexcept
    {
      --last_;
    }

    /**
     * Publishes one already-constructed slot past `mLast` without running a constructor. The mirror of
     * `pop_back_no_destroy`, for the other half of the same binary idiom: several call sites reserve exact capacity.
     */
    void push_back_no_construct() noexcept
    {
      assert(last_ != end_);
      ++last_;
    }

    /**
     * Assign from raw pointer + count (deep copy)
     */
    void assign(
      const T* src,
      std::size_t n
    )
    {
      if (n <= size()) {
        // Overwrite existing, destroy rest
        copy_or_move_assign(first_, src, n);
        destroy_n(first_ + n, size() - n);
        last_ = first_ + n;
      } else {
        // Grow if needed, overwrite existing, uninitialized-copy tail
        if (n > capacity())
          reallocate_to(n);
        const std::size_t cur = size();
        copy_or_move_assign(first_, src, cur);
        uninit_copy_n(src + cur, n - cur, first_ + cur);
        last_ = first_ + n;
      }
    }

    /**
     * Builds `localValue` from the by-ref value param exactly like this member's own `const T localValue(value)`, then
     * unconditionally calls `insert(first_, count, localValue)`.
     */
    void assign(
      std::size_t count,
      const T& value
    )
    {
      const T localValue(value);
      clear();
      insert(first_, count, localValue);
    }

    /**
     * Assign from std::vector (deep copy)
     */
    void assign(
      const std::vector<T>& src
    )
    {
      assign(src.data(), src.size());
    }

    /**
     * Convert to std::vector<T> (copy)
     */
    [[nodiscard]]
    std::vector<T> to_std() const
    {
      std::vector<T> out;
      out.reserve(size());
      out.insert(out.end(), first_, last_);
      return out;
    }

    /**
     * Replace contents from std::vector<T> (copy)
     */
    void from_std(
      const std::vector<T>& src
    )
    {
      assign(src);
    }

    /**
     * Erase one element at position `pos`. Shifts the tail left by 1, destroys the last duplicated slot, and returns
     * iterator to the position of erased element.
     */
    iterator erase(
      iterator pos
    )
    {
      assert(pos >= first_ && pos < last_);
      iterator next = pos + 1;
      const std::size_t tail = static_cast<std::size_t>(last_ - next);
      if (tail) {
        if constexpr (std::is_trivially_copyable_v<T>) {
          if constexpr (sizeof(T) == sizeof(std::uint32_t)) {
            // MoveWords returns its destination cursor; erase only needs the
            // shift performed, so the result is deliberately discarded.
            (void)detail::MoveWords(next, tail, pos);
          } else {
            std::memmove(pos, next, tail * sizeof(T));
          }
        } else {
          for (std::size_t i = 0; i < tail; ++i)
            pos[i] = std::move(next[i]);
        }
      }
      --last_;
      if constexpr (!std::is_trivially_destructible_v<T>) {
        last_->~T();
      }
      return pos;
    }

    iterator erase(
      iterator first,
      iterator last
    )
    {
      assert(first_ <= first && first <= last && last <= last_);
      const std::size_t count = static_cast<std::size_t>(last - first);
      if (count == 0)
        return first;

      const std::size_t tail = static_cast<std::size_t>(last_ - last);
      if (tail) {
        if constexpr (std::is_trivially_copyable_v<T>) {
          if constexpr (sizeof(T) == sizeof(std::uint32_t)) {
            // MoveWords returns its destination cursor; erase only needs the
            // shift performed, so the result is deliberately discarded.
            (void)detail::MoveWords(last, tail, first);
          } else {
            std::memmove(first, last, tail * sizeof(T));
          }
        } else {
          for (std::size_t i = 0; i < tail; ++i)
            first[i] = std::move(last[i]);
        }
      }
      if constexpr (!std::is_trivially_destructible_v<T>) {
        destroy_range(last_ - count, last_);
      }
      last_ -= count;
      return first;
    }

    /**
     * Insert `count` copies of `value` at iterator `pos`.
     *
     * `std::string::assign` on each already-constructed slot, the gap-fill half of this member's
     * in-place branch for a non-trivial element.
     * vacated slot at `pos` from `_Tmp`.
     *
     * dword-memmove helper, then fills the vacated slot with a raw single-dword store (count folded to
     * 1, no fill-helper call needed for one element). 1.5x growth clamp
     * (`0x3FFFFFFF - (cap>>1) >= cap`) matches `recommended_capacity` exactly.
     *
     * Mirrors the MSVC8 STL `vector::_Insert_n` body: when capacity is sufficient, the live tail
     * `[pos, end)` is shifted right by `count` slots and the gap is filled with copies of `value`; when
     * capacity is insufficient, a reallocated buffer of 1.5x-or-needed size is built up by moving the
     * head, fill-constructing the gap, and moving the tail. The per-T resize/insert helpers
     * (`InsertNCopies*Vector`) call this method by name through the `fa::vector<T>` API surface.
     */
    /**
     * `fa::vector<moho::SPickUpInfo>::insert(iterator, const T&)` for the intrusive-weak
     * `{WeakPtr<Unit>, float}` element (`CUnitLoadUnits::mPickupQueue`).
     */
    iterator insert(
      const_iterator pos,
      const T& value
    )
    {
      const std::size_t offset = (size() == 0u) ? 0u : static_cast<std::size_t>(pos - first_);
      (void)insert(pos, 1uz, value);
      return first_ + offset;
    }

    iterator insert(
      const_iterator pos,
      std::size_t count,
      const T& value
    )
    {
      assert(pos >= first_ && pos <= last_);
      const std::size_t offset = static_cast<std::size_t>(pos - first_);
      if (count == 0) {
        return first_ + offset;
      }

      const std::size_t cur = size();
      if (max_size() - cur < count) {
        throw_too_long();
      }

      // VC8 copies `_Val` into a local before touching storage, so an
      // element aliased into this very vector survives reallocation and
      // the tail shift.
      const T localValue(value);

      if (cur + count <= capacity()) {
        T* const insertAt = first_ + offset;
        T* const oldLast = last_;
        const std::size_t tail = static_cast<std::size_t>(oldLast - insertAt);
        // Shift the tail right by `count` slots.
        if (tail >= count) {
          // Move the trailing `count` elements into uninitialized
          // slots past the live range.
          uninit_move_n(oldLast - count, count, oldLast);
          // Shift the remaining tail elements in-place to the right
          // (VC8: `copy_backward(_Where, _Oldend - _Count, _Oldend)`).
          copy_backward_assign(insertAt, oldLast - count, oldLast);
          // Overwrite the gap with copies of `value`.
          for (std::size_t i = 0; i < count; ++i) {
            insertAt[i] = localValue;
          }
        } else {
          // Tail smaller than gap: move-construct the whole tail
          // into its new slot, fill the trailing-gap section with
          // value, and copy-assign the head-gap section.
          uninit_move_n(insertAt, tail, insertAt + count);
          uninit_fill_n(insertAt + tail, count - tail, localValue);
          for (std::size_t i = 0; i < tail; ++i) {
            insertAt[i] = localValue;
          }
        }
        last_ = oldLast + count;
        return first_ + offset;
      }

      // Reallocation path: build a fresh buffer with head | fill | tail.
      const std::size_t newCap = recommended_capacity(cur + count);
      T* const newBuf = allocate_slots_checked(newCap);
      try {
        uninit_move_n(first_, offset, newBuf);
        try {
          uninit_fill_n(newBuf + offset, count, localValue);
          try {
            uninit_move_n(first_ + offset, cur - offset, newBuf + offset + count);
          } catch (...) {
            destroy_n(newBuf + offset, count);
            throw;
          }
        } catch (...) {
          destroy_n(newBuf, offset);
          throw;
        }
      } catch (...) {
        ::operator delete(static_cast<void*>(newBuf));
        throw;
      }
      destroy_range(first_, last_);
      deallocate_all();
      first_ = newBuf;
      last_ = newBuf + cur + count;
      end_ = newBuf + newCap;
      return first_ + offset;
    }

    /**
     * VC8's forward-iterator `_Insert(where, first, last)`. Without room it grows the way `_Insert_n` does and builds
     * prefix | range | suffix in the new block.
     */
    template <std::contiguous_iterator It>
      requires std::same_as<std::iter_value_t<It>, T>
    iterator insert(
      const_iterator pos,
      It first,
      It last
    )
    {
      assert(pos >= first_ && pos <= last_);
      const std::size_t offset = static_cast<std::size_t>(pos - first_);
      const std::size_t count = static_cast<std::size_t>(last - first);
      if (count == 0) {
        return first_ + offset;
      }

      const std::size_t cur = size();
      if (max_size() - cur < count) {
        throw_too_long();
      }

      const T* const src = std::to_address(first);
      if (capacity() < cur + count) {
        const std::size_t newCap = recommended_capacity(cur + count);
        T* const newBuf = allocate_slots_checked(newCap);
        try {
          uninit_copy_n(first_, offset, newBuf);
          try {
            uninit_copy_n(src, count, newBuf + offset);
            try {
              uninit_copy_n(first_ + offset, cur - offset, newBuf + offset + count);
            } catch (...) {
              destroy_n(newBuf + offset, count);
              throw;
            }
          } catch (...) {
            destroy_n(newBuf, offset);
            throw;
          }
        } catch (...) {
          ::operator delete(static_cast<void*>(newBuf));
          throw;
        }
        destroy_range(first_, last_);
        deallocate_all();
        first_ = newBuf;
        last_ = newBuf + cur + count;
        end_ = newBuf + newCap;
        return first_ + offset;
      }

      T* const insertAt = first_ + offset;
      T* const oldLast = last_;
      const std::size_t tail = static_cast<std::size_t>(oldLast - insertAt);
      if (tail < count) {
        uninit_copy_n(insertAt, tail, insertAt + count);
        try {
          uninit_copy_n(src + tail, count - tail, oldLast);
        } catch (...) {
          destroy_n(insertAt + count, tail);
          throw;
        }
        last_ = oldLast + count;
        copy_or_move_assign(insertAt, src, tail);
      } else {
        uninit_copy_n(oldLast - count, count, oldLast);
        last_ = oldLast + count;
        copy_backward_assign(insertAt, oldLast - count, oldLast);
        copy_or_move_assign(insertAt, src, count);
      }
      return first_ + offset;
    }

  private:
  public:
    /** `_Destroy_range` (`WeakPtr<Entity>` unlink per element). */
    static void destroy_range(
      T* first,
      T* last
    ) noexcept
    {
      if constexpr (!std::is_trivially_destructible_v<T>) {
        for (; first != last; ++first)
          first->~T();
      } else {
        (void)first;
        (void)last;
      }
    }

    /**
     * Destroy N elements starting at p
     */
    static void destroy_n(
      T* p,
      std::size_t n
    ) noexcept
    {
      destroy_range(p, p + n);
    }

  private:
    /**
     * -- the single-element arms, `if (src) uninit_copy_n(src, 1, dst)`. MSVC emits one out-of-line body per
     * instantiating context -- copy-assign, insert, and the grow paths.
     */
  public:
    static void uninit_copy_n(
      const T* src,
      const std::size_t n,
      T* dst
    )
    {
      if constexpr (std::is_trivially_copyable_v<T>) {
        std::copy_n(src, n, dst);
      } else {
        std::size_t i = 0;
        try {
          for (; i < n; ++i)
            ::new (static_cast<void*>(dst + i)) T(src[i]);
        } catch (...) {
          destroy_n(dst, i);
          throw;
        }
      }
    }

  private:
    /**
     * `moho::SThreat`; formerly `FillSThreatRange` in moho/sim/CInfluenceMap.cpp
     */
    static void uninit_fill_n(
      T* dst,
      const std::size_t n,
      const T& value
    )
    {
      std::size_t i = 0;
      try {
        for (; i < n; ++i)
          ::new (static_cast<void*>(dst + i)) T(value);
      } catch (...) {
        destroy_n(dst, i);
        throw;
      }
    }

    /**
     * EH cleanup loop that destroys the already-constructed prefix and rethrows. `terrain.pn` (the `sp_counted_base*`
     * control block) copied and, when non-null.
     */
    static void uninit_move_n(
      T* src,
      const std::size_t n,
      T* dst
    )
    {
      if constexpr (std::is_trivially_copyable_v<T>) {
        std::copy_n(src, n, dst);
      } else if constexpr (std::is_nothrow_move_constructible_v<T>) {
        for (std::size_t i = 0; i < n; ++i) {
          ::new (static_cast<void*>(dst + i)) T(std::move(src[i]));
        }
      } else {
        std::size_t i = 0;
        try {
          for (; i < n; ++i) {
            ::new (static_cast<void*>(dst + i)) T(src[i]);
          }
        } catch (...) {
          destroy_n(dst, i);
          throw;
        }
      }
    }

  public:
    static void copy_or_move_assign(
      T* dst,
      const T* src,
      const std::size_t n
    )
    {
      if constexpr (std::is_trivially_copy_assignable_v<T>) {
        // VC8 `_Copy_opt` over scalar pointers is one `memmove`.
        std::memmove(dst, src, n * sizeof(T));
      } else {
        for (std::size_t i = 0; i < n; ++i)
          dst[i] = src[i];
      }
    }

  private:
    /**
     * VC8's `_Copy_backward_opt` (`std::copy_backward(first, last, destLast)`): the in-place right shift `_Insert_n`
     * performs when the hole is smaller than the live tail.
     */
  public:
    static void copy_backward_assign(
      const T* first,
      const T* last,
      T* destLast
    )
    {
      if constexpr (std::is_trivially_copy_assignable_v<T>) {
        const std::size_t n = static_cast<std::size_t>(last - first);
        std::memmove(destLast - n, first, n * sizeof(T));
      } else {
        while (last != first) {
          --last;
          --destLast;
          *destLast = *last;
        }
      }
    }

  private:
  public:
    /**
     * The VC8 `vector<T>::_Grow_to(_Count)` body. MSVC8 grows by **1.5x** (`capacity() + capacity() / 2`), not by
     * doubling, clamping to 0 on max_size overflow and flooring to the requested count.
     */
    [[nodiscard]] std::size_t recommended_capacity(
      const std::size_t need
    ) const noexcept
    {
      const std::size_t cur = capacity();
      std::size_t grown = (max_size() - cur / 2u < cur) ? 0u : cur + cur / 2u;
      if (grown < need) {
        grown = need;
      }
      return grown;
    }

  private:
    /**
     * Ensure capacity for 'add' more elements
     */
    void ensure_grow_for(
      const std::size_t add
    )
    {
      const std::size_t newSize = size() + add;
      if (newSize > capacity()) {
        const std::size_t target = recommended_capacity(newSize);
        reallocate_to(target);
      }
    }

    /**
     * Destroy all elements
     */
    void destroy_all() noexcept
    {
      if (first_)
        destroy_range(first_, last_);
      last_ = first_;
    }

    /**
     * Deallocate buffer if owned/allowed
     *
     * Frees retained heap storage and clears all pointers.
     */
    void deallocate_all() noexcept
    {
      if (first_) {
        ::operator delete(static_cast<void*>(first_));
        first_ = last_ = end_ = nullptr;
      }
    }

  public:
    /**
     * Returns `this` unchanged in trivial legacy wrappers that carry one
     * extra ignored tag argument.
     */
    [[nodiscard]] static void* identity_this_with_tag(
      void* const self,
      int
    ) noexcept
    {
      return self;
    }

    /**
     * Returns `this` unchanged in trivial legacy wrappers.
     */
    [[nodiscard]] static void* identity_this(
      void* const self
    ) noexcept
    {
      return self;
    }

    /**
     * Releases one heap block through the legacy VC8 `operator delete`.
     */
    static void delete_heap_block(
      void* const ptr
    ) noexcept
    {
      ::operator delete(ptr);
    }

    /**
     * Allocates one raw 4-byte-slot heap block for `count` elements, preserving
     * the zero-count path that still routes through `operator new(0)`.
     */
    [[nodiscard]] static void* allocate_dword_slots(
      const std::size_t count
    )
    {
      if (count == 0) {
        return ::operator new(0);
      }

      return ::operator new(sizeof(std::uint32_t) * count);
    }

    [[nodiscard]] static T* allocate_slots_checked(
      const std::size_t count
    )
    {
      return detail::allocate_checked<T>(count);
    }

    /**
     * The VC8 `vector<T>::max_size()` body: `0xFFFFFFFF / sizeof(T)` for the 32-bit target. The addresses above are the
     * `sizeof(T) == 4` specialisation, which MSVC constant-folds to the `0x3FFFFFFF` immediate.
     */
    [[nodiscard]] static constexpr std::size_t max_size() noexcept
    {
      return static_cast<std::size_t>(0xFFFFFFFFu) / sizeof(T);
    }

    [[noreturn]] static void throw_too_long()
    {
      throw std::length_error("vector<T> overlong");
    }

  private:
    /**
     * Reallocate to exactly new_cap, preserving elements
     */
    void reallocate_to(
      std::size_t newCap
    )
    {
      assert(newCap >= size());
      T* newBuf = allocate_slots_checked(newCap);
      T* newFirst = newBuf;
      T* newLast;
      const std::size_t n = size();

      // Move or copy existing elements
      if constexpr (std::is_trivially_copyable_v<T>) {
        std::copy_n(first_, n, newFirst);
        newLast = newFirst + n;
      } else if constexpr (
        std::is_move_constructible_v<T> && (std::is_nothrow_move_constructible_v<T> || !std::is_copy_constructible_v<T>)
      ) {
        // Prefer move if nothrow or copy is unavailable
        std::size_t i = 0;
        try {
          for (; i < n; ++i) {
            ::new (static_cast<void*>(newFirst + i)) T(std::move(first_[i]));
          }
          newLast = newFirst + n;
        } catch (...) {
          destroy_n(newFirst, i);
          ::operator delete(static_cast<void*>(newBuf));
          throw;
        }
      } else if constexpr (
        std::is_trivially_copyable_v<T> || (!std::is_move_constructible_v<T> && !std::is_copy_constructible_v<T>)
      ) {
        std::copy_n(first_, n, newFirst);
        newLast = newFirst + n;
      } else {
        std::size_t i = 0;
        try {
          for (; i < n; ++i) {
            ::new (static_cast<void*>(newFirst + i)) T(first_[i]);
          }
          newLast = newFirst + n;
        } catch (...) {
          destroy_n(newFirst, i);
          ::operator delete(static_cast<void*>(newBuf));
          throw;
        }
      }

      // Destroy old elements and free old buffer
      destroy_all(); // destroys moved-from values too (OK)
      if (first_) {
        ::operator delete(static_cast<void*>(first_));
      }

      // Install new buffer
      first_ = newFirst;
      last_ = newLast;
      end_ = newFirst + newCap;
    }

    /**
     * VC8's `_Buy(count)`: null the three storage pointers, refuse a zero count without allocating, throw
     * `length_error` past `max_size()`, otherwise allocate exactly `count` slots and arm `first_ = last_`.
     */
    bool buy(
      const std::size_t count
    )
    {
      first_ = nullptr;
      last_ = nullptr;
      end_ = nullptr;
      if (count == 0) {
        return false;
      }
      if (count > max_size()) {
        throw_too_long();
      }
      first_ = allocate_slots_checked(count);
      last_ = first_;
      end_ = first_ + count;
      return true;
    }
  };

  /**
   * Small-vector with inline storage and heap fallback (non-owning SDK view).
   *
   * Holds begin, one past last, the end of storage (inline or heap), a mirror
   * pointer to `&_Inline[0]`, then the inline storage of N elements.
   *
   * This matches engine containers that keep a small inline buffer and switch
   * to heap when overflowed. The triad always reflects the active storage.
   *
   * NOTE:
   *  - This is a non-owning view over already-laid-out memory inside engine objects.
   *  - Safe to use for reads/iteration; do not mutate unless you fully control engine logic.
   */
  template <class T, std::size_t N>
  struct inline_vector
  {
    T* first_;
    T* last_;
    T* end_;
    T* _InlineMirror; // usually == &_Inline[0]
    T _Inline[N];

    // --- std-like API (read-only friendly) ---
    T* begin() const noexcept
    {
      return first_;
    }
    T* end() const noexcept
    {
      return last_;
    }
    [[nodiscard]] bool empty() const noexcept
    {
      return first_ == last_;
    }
    [[nodiscard]] std::size_t size() const noexcept
    {
      return static_cast<std::size_t>(last_ - first_);
    }
    [[nodiscard]] std::size_t capacity() const noexcept
    {
      return static_cast<std::size_t>(end_ - first_);
    }
    T& operator[](
      std::size_t i
    ) const noexcept
    {
      return first_[i];
    }
    T* data() const noexcept
    {
      return first_;
    }

    // Diagnostics helpers
    [[nodiscard]] T* inline_begin() const noexcept
    {
      return const_cast<T*>(&_Inline[0]);
    }
    [[nodiscard]] T* inlineend_() const noexcept
    {
      return const_cast<T*>(&_Inline[0]) + N;
    }
    [[nodiscard]] static std::size_t inline_capacity() noexcept
    {
      return N;
    }
    [[nodiscard]] bool using_inline() const noexcept
    {
      return first_ >= inline_begin() && first_ <= inlineend_();
    }
  };

  template <class T, class Alloc = std::allocator<T>>
  class list
  {
  public:
    using value_type = T;
    using allocator_type = Alloc;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;

  private:
    struct _Node;
    struct _Node_base
    {
      _Node_base* _Next;
      _Node_base* _Prev;
    };

    struct _Node : _Node_base
    {
      value_type _Value;

      _Node()
        : _Node_base()
        , _Value()
      {
        this->_Next = this;
        this->_Prev = this;
      }

      explicit _Node(
        const value_type& v
      )
        : _Node_base()
        , _Value(v)
      {
        this->_Next = this;
        this->_Prev = this;
      }
    };

    using _Node_alloc_type = typename std::allocator_traits<Alloc>::template rebind_alloc<_Node>;
    using _Nodeptr = _Node_base*;

    _Nodeptr _Myhead;
    size_type _Mysize;

  public:
    class iterator
    {
      friend class list;
      _Nodeptr _Ptr;

      explicit iterator(
        _Nodeptr p
      )
        : _Ptr(p)
      {}

    public:
      using iterator_category = std::bidirectional_iterator_tag;
      using value_type = value_type;
      using difference_type = difference_type;
      using pointer = pointer;
      using reference = reference;

      iterator()
        : _Ptr(0)
      {}

      reference operator*() const
      {
        return static_cast<_Node*>(_Ptr)->_Value;
      }

      pointer operator->() const
      {
        return &static_cast<_Node*>(_Ptr)->_Value;
      }

      iterator& operator++()
      {
        _Ptr = _Ptr->_Next;
        return *this;
      }

      iterator operator++(
        int
      )
      {
        iterator tmp(*this);
        ++(*this);
        return tmp;
      }

      iterator& operator--()
      {
        _Ptr = _Ptr->_Prev;
        return *this;
      }

      iterator operator--(
        int
      )
      {
        iterator tmp(*this);
        --(*this);
        return tmp;
      }

      bool operator==(
        const iterator& other
      ) const
      {
        return _Ptr == other._Ptr;
      }

      bool operator!=(
        const iterator& other
      ) const
      {
        return _Ptr != other._Ptr;
      }
    };

    class const_iterator
    {
      friend class list;
      _Nodeptr _Ptr;

      explicit const_iterator(
        _Nodeptr p
      )
        : _Ptr(p)
      {}

    public:
      using iterator_category = std::bidirectional_iterator_tag;
      using value_type = value_type;
      using difference_type = difference_type;
      using pointer = const_pointer;
      using reference = const_reference;

      const_iterator()
        : _Ptr(0)
      {}

      const_iterator(
        const iterator& it
      )
        : _Ptr(it._Ptr)
      {}

      reference operator*() const
      {
        return static_cast<_Node*>(_Ptr)->_Value;
      }

      pointer operator->() const
      {
        return &static_cast<_Node*>(_Ptr)->_Value;
      }

      const_iterator& operator++()
      {
        _Ptr = _Ptr->_Next;
        return *this;
      }

      const_iterator operator++(
        int
      )
      {
        const_iterator tmp(*this);
        ++(*this);
        return tmp;
      }

      const_iterator& operator--()
      {
        _Ptr = _Ptr->_Prev;
        return *this;
      }

      const_iterator operator--(
        int
      )
      {
        const_iterator tmp(*this);
        --(*this);
        return tmp;
      }

      bool operator==(
        const const_iterator& other
      ) const
      {
        return _Ptr == other._Ptr;
      }

      bool operator!=(
        const const_iterator& other
      ) const
      {
        return _Ptr != other._Ptr;
      }
    };

    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    list()
      : _Myhead(0)
      , _Mysize(0)
    {
      _Init();
    }

    explicit list(
      const allocator_type&
    )
      : _Myhead(0)
      , _Mysize(0)
    {
      _Init();
    }

    // A destructor without copy operations leaves the compiler generating
    // shallow ones, and a shallow copy hands two lists the same sentinel
    // node: the first destructor frees the nodes and the head, the second
    // walks freed memory. `ARMOR_GetArmorDefinations` returns one of these
    // by value and hit exactly that as soon as units started being built.
    /**
     * NRVO does not apply there (three return statements).
     */
    list(
      const list& other
    )
      : _Myhead(0)
      , _Mysize(0)
    {
      _Init();
      for (const_iterator it = other.begin(); it != other.end(); ++it) {
        push_back(*it);
      }
    }

    list& operator=(
      const list& other
    )
    {
      if (this != &other) {
        clear();
        for (const_iterator it = other.begin(); it != other.end(); ++it) {
          push_back(*it);
        }
      }
      return *this;
    }

    // Moving hands over the whole node chain and leaves the source as a
    // fresh empty list, so its destructor stays valid.
    list(
      list&& other
    ) noexcept
      : _Myhead(other._Myhead)
      , _Mysize(other._Mysize)
    {
      other._Myhead = 0;
      other._Mysize = 0;
      other._Init();
    }

    list& operator=(
      list&& other
    ) noexcept
    {
      if (this != &other) {
        _Tidy();
        _Free_head();
        _Myhead = other._Myhead;
        _Mysize = other._Mysize;
        other._Myhead = 0;
        other._Mysize = 0;
        other._Init();
      }
      return *this;
    }

    ~list()
    {
      _Tidy();
      _Free_head();
    }

    bool empty() const
    {
      return _Mysize == 0;
    }

    size_type size() const
    {
      return _Mysize;
    }

    /**
     * The VC8 `list<T>::max_size()` body: `0xFFFFFFFF / sizeof(value_type)` for the 32-bit target, folded to a
     * compile-time constant the same way `vector<T>::max_size()` is (above).
     */
    [[nodiscard]] static constexpr size_type max_size() noexcept
    {
      return static_cast<size_type>(0xFFFFFFFFu) / sizeof(value_type);
    }

    iterator begin()
    {
      return iterator(_Myhead->_Next);
    }

    const_iterator begin() const
    {
      return const_iterator(_Myhead->_Next);
    }

    iterator end()
    {
      return iterator(_Myhead);
    }

    const_iterator end() const
    {
      return const_iterator(_Myhead);
    }

    reverse_iterator rbegin()
    {
      return reverse_iterator(end());
    }

    const_reverse_iterator rbegin() const
    {
      return const_reverse_iterator(end());
    }

    reverse_iterator rend()
    {
      return reverse_iterator(begin());
    }

    const_reverse_iterator rend() const
    {
      return const_reverse_iterator(begin());
    }

    reference front()
    {
      return *begin();
    }

    const_reference front() const
    {
      return *begin();
    }

    reference back()
    {
      iterator it = end();
      --it;
      return *it;
    }

    const_reference back() const
    {
      const_iterator it = end();
      --it;
      return *it;
    }

    void clear()
    {
      _Tidy();
    }

    void push_back(
      const value_type& v
    )
    {
      insert(end(), v);
    }

    void push_front(
      const value_type& v
    )
    {
      insert(begin(), v);
    }

    template <class... Args>
    reference emplace_back(
      Args&&... args
    )
    {
      insert(end(), value_type(std::forward<Args>(args)...));
      return back();
    }

    /**
     * `_Swap_all` -- the three head words change places and nothing else moves, which is why the deserializers that
     * build a fresh list and hand it over cost no element copies.
     */
    void swap(
      list& other
    ) noexcept
    {
      std::swap(_Myhead, other._Myhead);
      std::swap(_Mysize, other._Mysize);
    }

    void pop_front()
    {
      erase(begin());
    }

    void pop_back()
    {
      erase(--end());
    }

    /**
     * This instantiation is the one that shows `max_size()` really is `0xFFFFFFFF / sizeof(value_type)` per element
     * width rather than a shared fixed bound: its cap folds to `0xFFFFFFFF / 0x48 = 0x038E8FE3` (59652323).
     */
    iterator insert(
      const_iterator pos,
      const value_type& v
    )
    {
      _Nodeptr where = pos._Ptr;
      _Nodeptr prev = where->_Prev;
      _Nodeptr node = _Buynode(where, prev, v);

      _Incsize(1);

      prev->_Next = node;
      where->_Prev = node;

      return iterator(node);
    }

    template <class InputIt>
    iterator insert(
      const_iterator pos,
      InputIt first,
      InputIt last
    )
    {
      if (first == last) {
        return iterator(pos._Ptr);
      }

      const _Nodeptr where = pos._Ptr;
      const iterator firstInserted = insert(pos, *first);
      ++first;

      try {
        for (; first != last; ++first) {
          insert(pos, *first);
        }
      } catch (...) {
        for (_Nodeptr n = firstInserted._Ptr; n != where;) {
          const _Nodeptr next = n->_Next;
          erase(const_iterator(n));
          n = next;
        }
        throw;
      }

      return firstInserted;
    }

    iterator erase(
      const_iterator pos
    )
    {
      _Nodeptr node = pos._Ptr;
      _Nodeptr next = node->_Next;

      if (node != _Myhead) {
        _Nodeptr prev = node->_Prev;

        prev->_Next = next;
        next->_Prev = prev;

        _Node_alloc_type al;
        _Node* ptr = static_cast<_Node*>(node);
        ptr->~_Node();
        al.deallocate(ptr, 1);

        --_Mysize;
      }

      return iterator(next);
    }

    /**
     * The MSVC8 range erase.
     */
    iterator erase(
      const_iterator first,
      const_iterator last
    )
    {
      if (first == begin() && last == end()) {
        clear();
        return end();
      }

      while (first != last) {
        first = erase(first);
      }
      return iterator(last._Ptr);
    }

    /**
     * Transfers the node range `[first, last)` out of `other` and relinks it immediately before `where`, without
     * allocating or destroying nodes. This is the MSVC8 `std::list::splice` primitive.
     */
    void splice(
      const_iterator where,
      list& other,
      const_iterator first,
      const_iterator last
    )
    {
      _Nodeptr whereNode = where._Ptr;
      _Nodeptr firstNode = first._Ptr;
      _Nodeptr lastNode = last._Ptr;

      if (firstNode == lastNode || whereNode == firstNode) {
        return;
      }

      if (&other != this) {
        const size_type moved = static_cast<size_type>(std::distance(first, last));
        other._Mysize -= moved;
        _Mysize += moved;
      }

      firstNode->_Prev->_Next = lastNode;
      lastNode->_Prev->_Next = whereNode;
      whereNode->_Prev->_Next = firstNode;

      _Nodeptr const previousTail = whereNode->_Prev;
      whereNode->_Prev = lastNode->_Prev;
      lastNode->_Prev = firstNode->_Prev;
      firstNode->_Prev = previousTail;
    }

  private:
    /**
     * body instantiated for `fa::list<std::pair<const SubclusterData, scfa::HaStar::Cluster::Data*>>`
     * (`scfa/core/algorithms/Cluster.cpp`'s subcluster-key table).
     */
    _Nodeptr _Buynode(
      _Nodeptr next,
      _Nodeptr prev,
      const value_type& v
    )
    {
      _Node_alloc_type al;
      _Node* node = al.allocate(1);
      try {
        new (node) _Node(v);
      } catch (...) {
        // VC8's _Buynode unwind frees the raw allocation when the value copy
        // throws.
        al.deallocate(node, 1);
        throw;
      }
      node->_Next = next;
      node->_Prev = prev;
      return node;
    }

    /**
     * size increment instantiated for `fa::list<std::pair<const SubclusterData, scfa::HaStar::Cluster::Data*>>`
     * (`scfa/core/algorithms/Cluster.cpp`'s subcluster-key table).
     */
    void _Incsize(
      size_type count
    )
    {
      if (max_size() - _Mysize < count) {
        throw std::length_error("list<T> overlong");
      }
      _Mysize += count;
    }

    void _Init()
    {
      _Buy_head();
    }

    void _Buy_head()
    {
      _Node_alloc_type al;
      _Node* head = al.allocate(1);
      new (head) _Node(); // sentinel
      _Myhead = head;
      _Mysize = 0;
    }

    void _Free_head()
    {
      if (!_Myhead)
        return;

      _Node_alloc_type al;
      _Node* head = static_cast<_Node*>(_Myhead);
      head->~_Node();
      al.deallocate(head, 1);
      _Myhead = 0;
    }

    void _Tidy()
    {
      if (!_Myhead)
        return;

      _Node_alloc_type al;
      _Nodeptr head = _Myhead;
      _Nodeptr cur = head->_Next;

      while (cur != head) {
        _Nodeptr next = cur->_Next;
        _Node* node = static_cast<_Node*>(cur);
        node->~_Node();
        al.deallocate(node, 1);
        cur = next;
      }

      head->_Next = head;
      head->_Prev = head;
      _Mysize = 0;
    }
  };

  template <class T>
  struct linked_list
  {
    void* head;
    void* tail;
  };
} // namespace fa
