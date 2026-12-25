// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>

#include "moho/containers/BVIntSet.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  /**
   * Holds the typed universe value (`mUniverse`) and the word-bitset payload (`mBits`).
   *
   * The `T` template parameter is a value-type marker only; it does not
   * appear in the layout. The `U` parameter must fit a native pointer and be a trivially
   * copyable type that names the universe lane (e.g. EntityCategoryHelper,
   * EntIdUniverse, uint32_t).
   *
   * Convenience accessors below mirror the legacy EntityCategorySet API
   * so all category/word-range call sites operate on a single canonical type.
   */
  template <class T, class U>
  struct BVSet
  {
    static_assert(sizeof(U) <= sizeof(void*), "BVSet<T,U>::U must fit the native universe lane.");

    /**
     * The value iterator: a copy of the set's universe, then the
     * `BVIntSetIndex` walk over `mBits`. The universe turns an index back into
     * a `T`; for `EntIdUniverse` it is empty, so copying it emits nothing.
     */
    class const_iterator
    {
    public:
      const_iterator(
        const U& universe,
        const BVIntSetIndex& index
      ) noexcept
        : mUniverse(universe)
        , mIndex(index)
      {}

      [[nodiscard]] T operator*() const
      {
        return mUniverse.FromIndex(mIndex.mValue);
      }

      const_iterator& operator++()
      {
        mIndex.mValue = mIndex.mOwnerSet->GetNext(mIndex.mValue);
        return *this;
      }

      [[nodiscard]] bool operator!=(
        const const_iterator& rhs
      ) const noexcept
      {
        return mIndex.mValue != rhs.mIndex.mValue;
      }
      [[nodiscard]] bool operator==(
        const const_iterator& rhs
      ) const noexcept
      {
        return mIndex.mValue == rhs.mIndex.mValue;
      }

    private:
      U mUniverse;
      BVIntSetIndex mIndex;
    };

    static scfa::RType* sType;

    U mUniverse{};
    BVIntSet mBits{};

    BVSet() noexcept = default;

    BVSet(
      const BVSet& other
    )
      : mUniverse(other.mUniverse)
      , mBits(other.mBits)
    {}

    BVSet& operator=(
      const BVSet& other
    )
    {
      if (this != &other) {
        mUniverse = other.mUniverse;
        mBits = other.mBits;
      }
      return *this;
    }

    BVSet(
      BVSet&& other
    ) noexcept
      : mUniverse(other.mUniverse)
      , mBits(other.mBits)
    {
      other.mUniverse = U{};
    }

    BVSet& operator=(
      BVSet&& other
    ) noexcept
    {
      if (this != &other) {
        mUniverse = other.mUniverse;
        mBits = other.mBits;
        other.mUniverse = U{};
      }
      return *this;
    }

    ~BVSet() = default;

    /**
     * Both are zero-caller and unreachable, and both were transcribed as free functions over a deleted overlay reach-in
     * in moho/containers/BVIntSet.cpp.
     */
    [[nodiscard]] const BVIntSet& Bits() const noexcept
    {
      return mBits;
    }
    [[nodiscard]] BVIntSet& Bits() noexcept
    {
      return mBits;
    }

    /**
     * What `Add` returns: the set the value now sits in, its position there,
     * and whether it was newly inserted. The set pointer is
     * `&mBits`, stored twice: once for the set, once inside the position.
     */
    struct AddResult
    {
      BVIntSet* mSet;
      BVIntSetIndex mPosition;
      bool mWasInserted;
    };

    /**
     * Inserts `value` into the set.
     */
    AddResult Add(
      const T value
    )
    {
      const BVIntSetAddResult added = mBits.Add(static_cast<unsigned int>(value));
      return AddResult{added.mOwnerSet, added, added.mWasInserted};
    }

    /**
     * Iterates every set value in `mBits` and invokes `fn(value)` for each. Mirrors the legacy `BVSet::ForEachValue`
     * API used across sim/UI code that walks selection/category sets.
     */
    template <class F>
    void ForEachValue(
      F&& fn
    ) const
    {
      mBits.ForEachValue(std::forward<F>(fn));
    }

    // ---- legacy EntityCategorySet API surface (delegated to mBits) ----

    void ResetToEmpty(
      const U& universe
    ) noexcept
    {
      mUniverse = universe;
      mBits = BVIntSet{};
    }

    [[nodiscard]] std::size_t WordCount() const noexcept
    {
      const auto* const begin = mBits.mWords.start_;
      const auto* const end = mBits.mWords.end_;
      if (!begin || !end || end < begin) {
        return 0u;
      }
      return static_cast<std::size_t>(end - begin);
    }

    [[nodiscard]] bool Empty() const noexcept
    {
      return WordCount() == 0u;
    }

    [[nodiscard]] const std::uint32_t* WordData() const noexcept
    {
      return mBits.mWords.start_;
    }
    [[nodiscard]] std::uint32_t* WordData() noexcept
    {
      return mBits.mWords.start_;
    }
    [[nodiscard]] const std::uint32_t* WordEnd() const noexcept
    {
      return mBits.mWords.end_;
    }

    [[nodiscard]] const_iterator begin() const
    {
      return const_iterator(mUniverse, const_cast<BVIntSet&>(mBits).BeginIndex());
    }

    [[nodiscard]] const_iterator end() const
    {
      return const_iterator(mUniverse, const_cast<BVIntSet&>(mBits).EndIndex());
    }

    /**
     * The storage word holding absolute word index `absoluteWordIndex`, or
     * `WordEnd()` when the set does not cover it.
     */
    [[nodiscard]] const std::uint32_t* FindWord(
      const std::uint32_t absoluteWordIndex
    ) const noexcept
    {
      if (absoluteWordIndex < mBits.mFirstWordIndex) {
        return WordEnd();
      }

      const std::size_t localWordIndex = static_cast<std::size_t>(absoluteWordIndex - mBits.mFirstWordIndex);
      if (localWordIndex >= WordCount()) {
        return WordEnd();
      }

      return WordData() + localWordIndex;
    }

    [[nodiscard]] bool ContainsBit(
      const std::uint32_t categoryBitIndex
    ) const noexcept
    {
      const std::uint32_t* const wordIt = FindWord(categoryBitIndex >> 5u);
      if (wordIt == WordEnd()) {
        return false;
      }
      return (((*wordIt) >> (categoryBitIndex & 0x1Fu)) & 1u) != 0u;
    }
  };

  template <class T, class U>
  scfa::RType* BVSet<T, U>::sType = nullptr;

  using BVSetWord32 = BVSet<std::uint32_t, std::uint32_t>;
} // namespace moho
