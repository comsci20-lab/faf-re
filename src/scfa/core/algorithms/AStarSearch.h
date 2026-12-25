// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

/**
 * `gpgcore/algorithms/AStarSearch.h` - the engine's generic A* search, a template
 * shared beyond the pathfinder.
 *
 * The search keeps two structures:
 *
 *   - a node table keyed by cell (`fa::hash_map`), holding the per-cell
 *     search record; and
 *   - an *indexed* binary heap of open nodes. "Indexed" because callers hold a
 *     stable handle rather than a heap position: `mIndexByHandle` maps a handle
 *     to the entry's current slot and is kept in sync by every sift, so an
 *     already-open node can be re-prioritised in O(log n) without a scan.
 *     Released handles are recycled through a freelist threaded in place
 *     (`mFreeHandle` heads a chain stored in the vacated index slots).
 *
 * `moho::PathQueue::ImplBase` derives from this template.
 */

#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <utility>
#include <vector>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/FlatGenerationMap.h"
#include "legacy/containers/HashMap.h"
#include "legacy/containers/Vector.h"

namespace scfa
{
  /**
   * Added in our engine implementation, `sim_PathFastSearch` (PathTables.cpp): the faster forms of the path
   * search - the open heap moves an entry once instead of swapping it at every step, the unit's edge tests are
   * called directly, and a cluster's edges are walked without a counted handle. Every one of them gives the same
   * paths; off.
   */
  inline bool gAStarFastSearch = true;

  /**
   * Per-cell visitation state.
   */
  enum class AStarNodeState : std::int32_t
  {
    Unvisited = 0,
    Open = 1,
    Closed = 2,
  };

  /**
   * One search record. Stored by value inside the node table, so its address
   * is stable for as long as the entry lives - which is what lets `mParent`
   * and the heap entries hold raw pointers to it.
   */
  template <class TCell>
  struct AStarNode
  {
    TCell mCell;
    AStarNodeState mState;
    AStarNode* mParent;
    float mCost;          // cost from the start cell
    float mEstimate;      // heuristic remainder to the goal
    std::int32_t mHandle; // open-heap handle, valid while Open

    AStarNode()
      : mCell()
      , mState(AStarNodeState::Unvisited)
      , mParent(nullptr)
      , mCost(0.0f)
      , mEstimate(0.0f)
      , mHandle(0)
    {}
  };

  /**
   * Min-heap of open nodes ordered by `mCost + mEstimate`, with stable
   * caller-visible handles.
   */
  template <class TCell>
  class AStarOpenHeap
  {
  public:
    using node_type = AStarNode<TCell>;

    /**
     * One heap slot. `mHandle` is the back-reference used to repair
     * `mIndexByHandle` whenever the entry is moved by a sift.
     */
    struct Entry
    {
      float mPriority;
      node_type* mNode;
      std::int32_t mHandle;
    };

  private:
    fa::vector<Entry> mEntries;
    fa::vector<std::int32_t> mIndexByHandle;
    std::int32_t mFreeHandle;

  public:
    AStarOpenHeap()
      : mFreeHandle(-1)
    {}

    [[nodiscard]] bool empty() const noexcept
    {
      return mEntries.size() == 0;
    }
    [[nodiscard]] std::size_t size() const noexcept
    {
      return mEntries.size();
    }

    /** The lowest-priority open node. Only valid while the heap is non-empty. */
    [[nodiscard]] node_type* top() const noexcept
    {
      return mEntries[0].mNode;
    }

    // Added in our engine implementation (replay keyframes): the heap as it is, entry order
    // and handles included.
    [[nodiscard]] const fa::vector<Entry>& Entries() const noexcept
    {
      return mEntries;
    }
    [[nodiscard]] const fa::vector<std::int32_t>& IndexByHandle() const noexcept
    {
      return mIndexByHandle;
    }
    [[nodiscard]] std::int32_t FreeHandle() const noexcept
    {
      return mFreeHandle;
    }

    void AppendRestored(
      const Entry& entry
    )
    {
      mEntries.push_back(entry);
    }
    void AppendRestoredIndex(
      const std::int32_t index
    )
    {
      mIndexByHandle.push_back(index);
    }
    void SetFreeHandle(
      const std::int32_t handle
    ) noexcept
    {
      mFreeHandle = handle;
    }

    /** Added in our engine implementation: whether `handle` leads to an entry. */
    [[nodiscard]] bool IsLiveHandle(
      const std::int32_t handle
    ) const noexcept
    {
      return handle >= 0 && static_cast<std::size_t>(handle) < mIndexByHandle.size() &&
        mIndexByHandle[static_cast<std::size_t>(handle)] >= 0 &&
        static_cast<std::size_t>(mIndexByHandle[static_cast<std::size_t>(handle)]) < mEntries.size();
    }

    /** Added in our engine implementation: whether a heap put back from a file can be used without leaving its lists.
     */
    [[nodiscard]] bool HasSoundHandles() const
    {
      const auto handles = static_cast<std::int64_t>(mIndexByHandle.size());
      for (const Entry& entry : mEntries) {
        if (!IsLiveHandle(entry.mHandle)) {
          return false;
        }
      }
      // The free handles are a chain through the index list that ends with -1.
      std::int32_t handle = mFreeHandle;
      for (std::int64_t steps = 0; handle != -1; ++steps) {
        if (handle < 0 || handle >= handles || steps >= handles) {
          return false;
        }
        handle = mIndexByHandle[static_cast<std::size_t>(handle)];
      }
      return true;
    }

    /**
     * Drops every open entry and every live handle, returning the heap to
     * its freshly-constructed state.
     */
    void clear()
    {
      mEntries.clear();
      mIndexByHandle.clear();
      mFreeHandle = -1;
    }

    /**
     * Appends one entry at the end of the heap array, allocates a handle pointing at that slot, then restores the heap
     * property by sifting the new entry upward. Returns the handle.
     */
    std::int32_t Push(
      float priority,
      node_type* node
    )
    {
      const std::size_t insertedAt = mEntries.size();
      const std::int32_t handle = AllocateHandle(static_cast<std::int32_t>(insertedAt));

      Entry entry;
      entry.mPriority = priority;
      entry.mNode = node;
      entry.mHandle = handle;
      mEntries.push_back(entry);

      SiftUp(insertedAt);
      return handle;
    }

    /**
     * Removes the root entry by swapping it with the last slot, sifting the displaced entry down over the shortened
     * range, recycling the removed entry's handle onto the freelist, and shrinking the array.
     */
    std::size_t Pop()
    {
      const std::size_t count = mEntries.size();
      if (count == 0) {
        return 0;
      }

      const std::size_t lastIndex = count - 1;
      std::int32_t releasedHandle = mEntries[0].mHandle;
      if (count != 1) {
        if (gAStarFastSearch) {
          SiftDownFrom(0, lastIndex, mEntries[lastIndex]);
        } else {
          SwapEntries(lastIndex, 0);
          SiftDownSwap(0, lastIndex);
          releasedHandle = mEntries[lastIndex].mHandle;
        }
      }

      mIndexByHandle[static_cast<std::size_t>(releasedHandle)] = mFreeHandle;
      mFreeHandle = releasedHandle;

      mEntries.resize(lastIndex);
      return lastIndex;
    }

    /**
     * Re-prioritises the entry behind `handle` in place, then restores the
     * heap property in whichever direction the change moved it.
     */
    void UpdatePriority(
      std::int32_t handle,
      float priority
    )
    {
      const std::size_t index = static_cast<std::size_t>(mIndexByHandle[static_cast<std::size_t>(handle)]);
      const float previous = mEntries[index].mPriority;
      mEntries[index].mPriority = priority;

      if (previous > priority) {
        SiftUp(index);
      } else {
        SiftDown(index, mEntries.size());
      }
    }

  private:
    /**
     * Returns a handle whose index slot now holds `index`, reusing the head of the freelist when one is available and
     * appending a fresh slot otherwise.
     */
    std::int32_t AllocateHandle(
      std::int32_t index
    )
    {
      if (mFreeHandle == -1) {
        const std::int32_t handle = static_cast<std::int32_t>(mIndexByHandle.size());
        mIndexByHandle.push_back(index);
        return handle;
      }

      const std::int32_t handle = mFreeHandle;
      mFreeHandle = mIndexByHandle[static_cast<std::size_t>(handle)];
      mIndexByHandle[static_cast<std::size_t>(handle)] = index;
      return handle;
    }

    /**
     * Exchanges two heap slots and repoints both handles at their new
     * positions, keeping `mIndexByHandle` authoritative.
     */
    void SwapEntries(
      std::size_t firstIndex,
      std::size_t secondIndex
    )
    {
      Entry& first = mEntries[firstIndex];
      Entry& second = mEntries[secondIndex];

      const Entry saved = first;
      first = second;
      second = saved;

      mIndexByHandle[static_cast<std::size_t>(first.mHandle)] = static_cast<std::int32_t>(firstIndex);
      mIndexByHandle[static_cast<std::size_t>(second.mHandle)] = static_cast<std::int32_t>(secondIndex);
    }

    /**
     * Walks one entry toward the root while it outranks its parent,
     * swapping as it goes.
     */
    void SiftUp(
      std::size_t index
    )
    {
      if (!gAStarFastSearch) {
        SiftUpSwap(index);
        return;
      }
      const Entry moving = mEntries[index];
      while (index != 0) {
        const std::size_t parent = (index - 1) / 2;
        if (moving.mPriority > mEntries[parent].mPriority) {
          break;
        }
        Place(index, mEntries[parent]);
        index = parent;
      }
      Place(index, moving);
    }

    /**
     * Walks one entry toward the leaves, repeatedly trading places with its smaller child until neither child outranks
     * it. `count` bounds the live range, which is how `Pop` sifts over the array minus its last slot.
     */
    void SiftDown(
      std::size_t index,
      std::size_t count
    )
    {
      if (!gAStarFastSearch) {
        SiftDownSwap(index, count);
        return;
      }
      SiftDownFrom(index, count, mEntries[index]);
    }

    void SiftUpSwap(
      std::size_t index
    )
    {
      while (index != 0) {
        const std::size_t parent = (index - 1) / 2;
        if (mEntries[index].mPriority > mEntries[parent].mPriority) {
          break;
        }
        SwapEntries(parent, index);
        index = parent;
      }
    }

    void SiftDownSwap(
      std::size_t index,
      std::size_t count
    )
    {
      for (;;) {
        const std::size_t left = 2 * index + 1;
        if (left >= count) {
          break;
        }

        std::size_t smallest = index;
        if (mEntries[index].mPriority > mEntries[left].mPriority) {
          smallest = left;
        }

        const std::size_t right = left + 1;
        if (right < count && mEntries[smallest].mPriority > mEntries[right].mPriority) {
          smallest = right;
        }

        if (smallest == index) {
          break;
        }

        SwapEntries(index, smallest);
        index = smallest;
      }
    }

    /**
     * Added in our engine implementation: `SiftDown` for `moving` starting at `index`, holding it aside as `SiftUp`
     * does: each smaller child moves up one slot and `moving` is written once where it stops.
     */
    void SiftDownFrom(
      std::size_t index,
      const std::size_t count,
      const Entry moving
    )
    {
      for (;;) {
        const std::size_t left = 2 * index + 1;
        if (left >= count) {
          break;
        }

        std::size_t smallest = index;
        float smallestPriority = moving.mPriority;
        if (smallestPriority > mEntries[left].mPriority) {
          smallest = left;
          smallestPriority = mEntries[left].mPriority;
        }

        const std::size_t right = left + 1;
        if (right < count && smallestPriority > mEntries[right].mPriority) {
          smallest = right;
        }

        if (smallest == index) {
          break;
        }

        Place(index, mEntries[smallest]);
        index = smallest;
      }
      Place(index, moving);
    }

    /** Writes `entry` into slot `index` and points its handle there. */
    void Place(
      const std::size_t index,
      const Entry entry
    )
    {
      mEntries[index] = entry;
      mIndexByHandle[static_cast<std::size_t>(entry.mHandle)] = static_cast<std::int32_t>(index);
    }
  };

  /** One edge offered by the owner's expansion: where to, and at what cost. */
  template <class TCell>
  struct AStarNeighbour
  {
    TCell mCell;
    float mCost;
  };

  /**
   * The A* search state shared by every instantiation.
   *
   * Owners supply:
   *
   *   float GetHeuristicCost(const TCell&) const;
   *   void  NoteCandidateCell(const TCell&, float estimate);
   *   Step  ExpandNode(const TCell&, neighbour_list&);  // Step{} = keep going
   */
  namespace detail
  {
    /// 0 until first asked, then 1 (flat table) or 2; AStarSearch.cpp.
    extern std::atomic<int> gAStarFlatNodeTableState;
    [[nodiscard]] int AStarFlatNodeTableDecide() noexcept;
  } // namespace detail

  /**
   * Decided once; every node-table call asks, so after the first answer this is
   * one load.
   */
  [[nodiscard]] inline bool AStarFlatNodeTableEnabled() noexcept
  {
    int state = detail::gAStarFlatNodeTableState.load(std::memory_order_relaxed);
    if (state == 0) [[unlikely]] {
      state = detail::AStarFlatNodeTableDecide();
    }
    return state == 1;
  }

  /**
   * Added in our engine implementation: the A* node table as a
   * FlatGenerationMap from the cell's 32-bit key to a node in a pool allocated
   * in chunks, so node addresses stay fixed while a query runs, as the parent
   * links and heap entries require. Clearing bumps the map's generation and
   * rewinds the pool instead of freeing every node.
   *
   * The search only finds and inserts by cell and never walks the table, so
   * any table that gives the same answers gives the same paths.
   */
  template <class TCell, class TNode>
  class AStarFlatNodeTable
  {
    static_assert(sizeof(TCell) == sizeof(std::uint32_t), "the cell is its own 32-bit key");

  public:
    [[nodiscard]] TNode* Find(
      const TCell& cell
    ) noexcept
    {
      TNode* const* const found = mIndex.Find(Key(cell));
      return (found != nullptr) ? *found : nullptr;
    }

    /** Adds an unvisited node for `cell`, which must not be in the table. */
    [[nodiscard]] TNode& Insert(
      const TCell& cell
    )
    {
      if (mPoolUsed == mChunks.size() * kChunkNodes) {
        mChunks.push_back(std::make_unique<TNode[]>(kChunkNodes));
      }
      TNode* const node = &mChunks[mPoolUsed / kChunkNodes][mPoolUsed % kChunkNodes];
      ++mPoolUsed;
      *node = TNode();
      node->mCell = cell;
      (void)mIndex.Insert(Key(cell), node);
      return *node;
    }

    void Clear() noexcept
    {
      mPoolUsed = 0;
      mIndex.Clear();
    }

    template <class TFn>
    void ForEach(
      TFn&& fn
    )
    {
      for (std::size_t used = 0; used < mPoolUsed; ++used) {
        fn(mChunks[used / kChunkNodes][used % kChunkNodes]);
      }
    }

  private:
    static constexpr std::size_t kChunkNodes = 1024;

    [[nodiscard]] static std::uint32_t Key(
      const TCell& cell
    ) noexcept
    {
      std::uint32_t key;
      std::memcpy(&key, &cell, sizeof(key));
      return key;
    }

    core::FlatGenerationMap<TNode*> mIndex;
    std::vector<std::unique_ptr<TNode[]>> mChunks;
    std::size_t mPoolUsed = 0;
  };

  /**
   * The choice is made once per process, so every table is read the way it was
   * built.
   */
  template <class TCell, class TNode, class TCellTraits, bool kAllowFlat>
  class AStarNodeTable
  {
    using legacy_type = fa::hash_map<TCell, TNode, TCellTraits>;
    using flat_type = AStarFlatNodeTable<TCell, TNode>;

    [[nodiscard]] static bool UseFlat() noexcept
    {
      if constexpr (kAllowFlat) {
        static_assert(sizeof(flat_type*) <= sizeof(legacy_type), "the flat table's pointer fits the hash_map's bytes");
        return AStarFlatNodeTableEnabled();
      } else {
        return false;
      }
    }

  public:
    AStarNodeTable()
    {
      if constexpr (kAllowFlat) {
        if (UseFlat()) {
          mStorage.flat = new flat_type();
          return;
        }
      }
      ::new (&mStorage.legacy) legacy_type();
    }

    ~AStarNodeTable()
    {
      if constexpr (kAllowFlat) {
        if (UseFlat()) {
          delete Flat();
          return;
        }
      }
      Legacy().~legacy_type();
    }

    AStarNodeTable(const AStarNodeTable&) = delete;
    AStarNodeTable& operator=(const AStarNodeTable&) = delete;

    [[nodiscard]] TNode* Find(
      const TCell& cell
    )
    {
      if constexpr (kAllowFlat) {
        if (UseFlat()) {
          return Flat()->Find(cell);
        }
      }
      const typename legacy_type::iterator found = Legacy().find(cell);
      return (found != Legacy().end()) ? &found->second : nullptr;
    }

    [[nodiscard]] TNode& FindOrCreate(
      const TCell& cell
    )
    {
      if constexpr (kAllowFlat) {
        if (UseFlat()) {
          flat_type* const flat = Flat();
          TNode* const found = flat->Find(cell);
          return (found != nullptr) ? *found : flat->Insert(cell);
        }
      }
      const typename legacy_type::iterator found = Legacy().find(cell);
      if (found != Legacy().end()) {
        return found->second;
      }
      TNode fresh;
      fresh.mCell = cell;
      return Legacy().insert(typename legacy_type::value_type(cell, fresh)).first->second;
    }

    void clear()
    {
      if constexpr (kAllowFlat) {
        if (UseFlat()) {
          Flat()->Clear();
          return;
        }
      }
      Legacy().clear();
    }

    /** Added in our engine implementation (replay keyframes): every node, in no particular order. */
    template <class TFn>
    void ForEach(
      TFn&& fn
    )
    {
      if constexpr (kAllowFlat) {
        if (UseFlat()) {
          Flat()->ForEach(fn);
          return;
        }
      }
      for (auto& entry : Legacy()) {
        fn(entry.second);
      }
    }

  private:
    [[nodiscard]] legacy_type& Legacy() noexcept
    {
      return mStorage.legacy;
    }
    [[nodiscard]] flat_type* Flat() const noexcept
    {
      return mStorage.flat;
    }

    /// One of the two tables, chosen once in the constructor (`UseFlat`).
    union Storage
    {
      Storage() noexcept {}
      ~Storage() {}

      legacy_type legacy;
      flat_type* flat;
    } mStorage;
  };

  template <class TCell, class TTraits, class TCellTraits = fa::hash_compare<TCell>, bool kAllowFlatTable = false>
  class AStarSearch
  {
  public:
    using node_type = AStarNode<TCell>;
    using table_type = AStarNodeTable<TCell, node_type, TCellTraits, kAllowFlatTable>;
    using heap_type = AStarOpenHeap<TCell>;
    using neighbour_type = AStarNeighbour<TCell>;

    // The expansion buffer lives on the search's stack frame: 200 inline
    // entries before it spills to the heap.
    using neighbour_list = core::FastVectorN<neighbour_type, 200>;

  protected:
    table_type mNodes;
    heap_type mOpen;

  public:
    AStarSearch() = default;

    [[nodiscard]] table_type& Nodes() noexcept
    {
      return mNodes;
    }
    [[nodiscard]] heap_type& OpenSet() noexcept
    {
      return mOpen;
    }

    /**
     * Returns the search to its initial state so the owner can start a new
     * query without reallocating either structure.
     */
    void ResetSearch()
    {
      mOpen.clear();
      mNodes.clear();
    }

    /**
     * Returns the search record for `cell`, creating a default (unvisited)
     * record when the cell has not been reached yet.
     */
    [[nodiscard]] node_type& FindOrCreateNode(
      const TCell& cell
    )
    {
      return mNodes.FindOrCreate(cell);
    }

    /**
     * Seeds `cell` as a zero-cost origin. An unvisited cell is opened with its heuristic as priority; an already-open
     * cell that was reached at a non-zero cost is re-rooted to cost zero and re-prioritised.
     */
    void AddStartNode(
      const TCell& cell,
      TTraits& traits
    )
    {
      node_type& node = FindOrCreateNode(cell);

      switch (node.mState) {
      case AStarNodeState::Unvisited: {
        node.mState = AStarNodeState::Open;

        const float estimate = traits.GetHeuristicCost(cell);
        traits.NoteCandidateCell(cell, estimate);

        node.mEstimate = estimate;
        node.mParent = nullptr;
        node.mCell = cell;
        node.mCost = 0.0f;
        node.mHandle = mOpen.Push(estimate, &node);
        break;
      }

      case AStarNodeState::Open: {
        if (node.mCost > 0.0f) {
          node.mParent = nullptr;
          node.mCost = 0.0f;
          node.mCell = cell;
          mOpen.UpdatePriority(node.mHandle, node.mEstimate);
        }
        break;
      }

      case AStarNodeState::Closed:
      default:
        // "node.mState == CLOSED", AStarSearch.h:195
        assert(node.mState == AStarNodeState::Closed);
        break;
      }
    }

    /**
     * Materialises the parent chain ending at `cell` into `outCells`, in start-to-goal order. Reports false when the
     * cell was never reached.
     */
    [[nodiscard]] bool BuildPath(
      const TCell& cell,
      fa::vector<TCell>& outCells
    )
    {
      node_type* const goal = mNodes.Find(cell);
      if (goal == nullptr) {
        return false;
      }

      std::size_t length = 0;
      for (const node_type* step = goal; step != nullptr; step = step->mParent) {
        ++length;
      }

      outCells.resize(length, TCell());

      std::size_t writeIndex = length;
      for (const node_type* step = goal; step != nullptr; step = step->mParent) {
        outCells[--writeIndex] = step->mCell;
      }
      return true;
    }

    /**
     * The A* main loop. Each pass takes the cheapest open node and asks the owner to expand it; a non-default step from
     * the owner ends the pass and is returned (goal reached, budget spent, ...).
     */
    auto WorkOnce(
      TTraits& traits
    )
    {
      using step_type = decltype(traits.ExpandNode(std::declval<const TCell&>(), std::declval<neighbour_list&>()));

      neighbour_list neighbours;

      while (!mOpen.empty()) {
        node_type* const current = mOpen.top();

        neighbours.clear();
        const step_type step = traits.ExpandNode(current->mCell, neighbours);
        if (step != step_type{}) {
          return step;
        }

        current->mState = AStarNodeState::Closed;
        (void)mOpen.Pop();

        for (const neighbour_type& neighbour : neighbours) {
          node_type& node = FindOrCreateNode(neighbour.mCell);
          const float reachedCost = current->mCost + neighbour.mCost;

          switch (node.mState) {
          case AStarNodeState::Unvisited: {
            node.mState = AStarNodeState::Open;

            const float estimate = traits.GetHeuristicCost(neighbour.mCell);
            traits.NoteCandidateCell(neighbour.mCell, estimate);

            node.mEstimate = estimate;
            node.mParent = current;
            node.mCell = neighbour.mCell;
            node.mCost = reachedCost;
            node.mHandle = mOpen.Push(reachedCost + estimate, &node);
            break;
          }

          case AStarNodeState::Open: {
            // Only a genuinely cheaper route re-parents; the
            // estimate is unchanged, so this is a decrease-key.
            if (node.mCost > reachedCost) {
              node.mParent = current;
              node.mCell = neighbour.mCell;
              node.mCost = reachedCost;
              mOpen.UpdatePriority(node.mHandle, node.mEstimate + reachedCost);
            }
            break;
          }

          case AStarNodeState::Closed:
          default:
            // "neib->mState == CLOSED", AStarSearch.h:253
            assert(node.mState == AStarNodeState::Closed);
            break;
          }
        }
      }

      return step_type{};
    }
  };
} // namespace scfa
