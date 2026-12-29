// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Part of LuaObject.cpp, included from LuaObjectVm.inl: `lua_GcUpdate`.

/**
 * Added in our engine implementation (`lua_GcUpdate`, 64-bit, with sim workers): a sim collection brings the last
 * collection's marks up to date instead of marking the heap again. The objects kept, set aside for their finalizer and
 * freed, their order, the weak-table entries cleared and the removed keys forgotten are those of the full mark.
 *
 * Kept beside the heap between collections, for the one heap this names (`sHeap`):
 * - a mark bit per object, set for what the last collection kept through a reference;
 * - the edge lists: every strong reference a marked container held when it was last read (its default metatable left
 *   out, as that is a root);
 * - per object, its parent (the container or root it was marked through) and its count (how often it stands in the
 *   lists of marked containers);
 * - the three object lists as arrays, the weak tables, and the slots `t[k] = nil` emptied whose key is an object.
 *
 * One collection:
 * 1. Containers that may have changed are read again: tables and userdata the write hooks reported, and always every
 *    thread, function, upvalue and prototype. Only the edges that differ from the old list change a count. A child
 *    whose edge to its parent is gone loses its parent; so do the children of roots that are gone and what was held for
 *    a finalizer.
 * 2. What hangs below such a child loses its mark, and its list leaves the counts. A parent is always marked before its
 *    child, so parents never form a ring, and everything still marked hangs on a chain of references that exist now.
 *    Call that set K.
 * 3. An unmarked object with a count is named by K, so it is marked again. Those are found first, all of them, against
 *    K's counts alone; only then does marking go on from them and from the roots.
 * 4. The weak-table clears, the userdata set aside and their marks, as the shipped mark orders them. After both
 * markings `KeepDroppedValues` asks for locals of dropped coroutines that functions use.
 * 5. The sweep asks only what lost its mark, what is new and what its header kept: everything else is marked, and stays
 *    where it is. New survivors are linked in front and get their slots in the array, those gone leave holes. The
 *    collectors free what goes together, and `ArenaFreeGathered` leaves the allocator's free lists as one free after
 *    the other would. The memory for the freed addresses stands ready beside the heap: thousands of page faults in
 *    several threads at once would make them wait for each other.
 * 6. Between two collections a thread of its own (`sBackground`) finds a parent in K for what step 3 marked by count,
 *    and tidies the memory of the lists and arrays, piece by piece. The next collection takes over between two pieces,
 *    and leaves undone what is left. That can't change what is kept: without a parent, an object loses its mark in
 *    step 1 and gets it back in step 3.
 *
 * The threads of a round share surplus work. One without work for a while leaves, as whoever holds work also finishes
 * it; none yields its core, since a busy machine gives that to another program for a whole time slice, with the round
 * waiting for its end. Work that begins with a few objects and then grows can so be left with too few threads: whoever
 * notices ends the round, everybody puts what they hold into the pool, and the next round starts from there with all.
 *
 * Why step 3 finds all: an unmarked object that is reachable has a first unmarked one on its path from a root. A root
 * names that one, or a marked container does. If the container is in K, the count says so, and the object either lost
 * its mark in step 2 or was first named by a list read in step 1: both are asked. If not, it was walked in step 3.
 * Why the parent has to be in K: two objects marked by count could otherwise become each other's parents and stay for
 * ever.
 *
 * Anything else that changes the heap's lists or frees objects (a load, a closed state, a collection of another path,
 * one that threw) makes the kept data unknown (`Invalidate`, `sRootListEpoch`): the next collection starts from empty
 * marks, which is a full mark through the same code. A heap's first collection, and any that follows another
 * heap's, is left to the shipped mark: many a state has no second one, and until the next the thread brings the memory
 * for the marks and lists into place, which a full mark would otherwise do page by page. Of two heaps in turn the
 * larger one has that memory, and neither is marked here.
 *
 * The memory beside the heap goes when the heap closes, when the switch goes off, and when a mark found no room. What
 * only a load or a full mark needed, the thread between two collections gives back when it was idle for a while
 * (`ScratchNeeds`).
 */
extern "C++" {
namespace gc_update
{
#if INTPTR_MAX != INT32_MAX
  using Bits = std::uint32_t; // an object's address (lua::PointerBits); in an edge the low three bits are flags
  using Ref = std::uint32_t;  // an edge list: segment << 16 | word

  constexpr Bits kEdgeString = 1u;  // nothing to walk: its header is never read
  constexpr Bits kEdgeUpvalue = 2u; // may be open (such an upvalue is not marked)
  constexpr Bits kAddress = ~Bits{7u};

  constexpr Bits kParentNone = 0u;
  constexpr Bits kParentStatic = 8u;   // registry, default metatables, the running thread
  constexpr Bits kParentObject = 16u;  // the root state's LuaObjects
  constexpr Bits kParentHeld = 24u;    // kept for its finalizer, or a string a weak table names
  constexpr Bits kParentUnknown = 32u; // marked by count: some container of K
  constexpr Bits kLeaving = 1u;        // on a container as a parent: is the reference still there? (step 1)
  constexpr Bits kSeen = 1u;           // on a root as a parent: the reference is still there (step 1)

  constexpr Ref kNoList = 0u;    // not read yet
  constexpr Ref kEmptyList = 1u; // read, no edges

  // An index per 32 bytes: no two objects start closer together (each is more than 24 bytes and takes a block of 32).
  constexpr std::size_t kIndexShift = 5u;
  static_assert(offsetof(TString, str) >= 24u && sizeof(Udata) > 24u && sizeof(UpVal) > 24u);
  constexpr std::size_t kRangeBits = (std::size_t{2} << 30) >> kIndexShift; // the largest Lua range
  constexpr std::size_t kChunkShift = 18u;                                  // entries per chunk: 8 MB of heap
  constexpr std::size_t kChunkEntries = std::size_t{1} << kChunkShift;
  constexpr std::size_t kGatherPiece = std::size_t{1} << 16; // for the addresses of freed blocks, four bytes each
  constexpr std::size_t kGatherBlock = std::size_t{2} << 20;
  constexpr std::size_t kGatherPieces = kGatherBlock / kGatherPiece; // per block
  constexpr std::size_t kChunksPerGather = 4u;                       // of heap: enough for blocks of 64 bytes
  constexpr std::size_t kSegmentWords = std::size_t{1} << 16;
  constexpr std::size_t kSegmentBytes = kSegmentWords * sizeof(std::uint32_t);
  constexpr std::size_t kMaxSegments = 4096u;
  constexpr std::size_t kSpareSegments = 8u;    // kept ready, so that a collection takes no new memory
  constexpr std::size_t kSegmentsPerChunk = 4u; // of heap: what its lists need, about
  constexpr std::size_t kListHeader = 3u;       // owner (bit 0: a thread; 0: dropped), count, next piece
  constexpr std::size_t kMaxWritten = std::size_t{1} << 22;
  constexpr std::size_t kWrittenReady = std::size_t{1} << 18; // more than are written between two collections of a game
  constexpr int kBigTable = 8192;                             // slots: larger tables are read in ranges
  constexpr int kSlotsPerRange = 8192;
  constexpr std::size_t kSentinels = 32u;
  constexpr std::size_t kSmallWork = 2000u; // items of about 50 ns: below it the threads take longer to wake

  /// What the entries and lists may take together; the shipped mark runs beyond it.
  [[nodiscard]] std::size_t MaxSideBytes() noexcept
  {
    static const std::size_t bytes = moho::LuaGcUpdateMaxBytes(platform::process::MemoryOfTheComputer());
    const std::size_t asked = moho::gLuaGcUpdateBytes.load(std::memory_order_relaxed);
    return asked != 0u ? asked : bytes;
  }

  std::atomic<std::size_t> sVectorBytes{0}; // of all `Vector`s

  /// Counts what the vectors here take. Large blocks are the system's own, so that they go back to it at once.
  template <class T>
  struct CountedAllocator
  {
    using value_type = T;
    static constexpr std::size_t kLarge = alignof(T) <= alignof(std::max_align_t) ? std::size_t{2} << 20 : SIZE_MAX;

    CountedAllocator() noexcept = default;
    template <class U>
    CountedAllocator(
      const CountedAllocator<U>&
    ) noexcept
    {}
    [[nodiscard]] T* allocate(
      const std::size_t count
    )
    {
      const std::size_t bytes = count * sizeof(T);
      T* const block =
        bytes >= kLarge ? static_cast<T*>(lua::LargeBufferAllocate(bytes)) : std::allocator<T>().allocate(count);
      if (block == nullptr) {
        throw std::bad_alloc();
      }
      sVectorBytes.fetch_add(bytes, std::memory_order_relaxed);
      return block;
    }
    void deallocate(
      T* const block,
      const std::size_t count
    ) noexcept
    {
      const std::size_t bytes = count * sizeof(T);
      sVectorBytes.fetch_sub(bytes, std::memory_order_relaxed);
      if (bytes >= kLarge) {
        lua::LargeBufferFree(block, bytes);
      } else {
        std::allocator<T>().deallocate(block, count);
      }
    }
    template <class U>
    [[nodiscard]] bool operator==(
      const CountedAllocator<U>&
    ) const noexcept
    {
      return true;
    }
  };
  template <class T>
  using Vector = std::vector<T, CountedAllocator<T>>;

  struct Entry
  {
    Bits parent;
    Ref list;
    std::uint32_t count; // times a marked container's list names it
    std::uint32_t place; // its slot in its KeptList
  };
  static_assert(sizeof(Entry) == 16u);

  struct Segment
  {
    std::uint32_t* words = nullptr;
    std::uint32_t used = 0;                // written by its one writer
    std::atomic<std::uint32_t> dropped{0}; // words of dropped lists
    bool open = false;                     // a participant still writes into it
  };

  struct WeakTable
  {
    Bits table;
    std::uint32_t mode; // kWeakKey, kWeakValue
  };
  constexpr std::uint32_t kWeakKey = 1u;
  constexpr std::uint32_t kWeakValue = 2u;

  struct RemovedKey
  {
    Bits node;
    Bits owner;
  };

  /// An object without a mark that `parent` names (0 or kParentUnknown: not known which container does).
  struct Named
  {
    Bits edge;
    Bits parent;
  };

  [[nodiscard]] bool MoreGatherMemory(lua::ArenaFreeMemory& memory) noexcept;

  /// Changes of counts on their way: most go to a few objects (class tables, common strings), and those add up here.
  class CountChanges
  {
  public:
    void Add(Bits edge, std::int32_t change) noexcept;
    void Flush() noexcept;

  private:
    struct Slot
    {
      Bits object;
      std::int32_t change;
    };
    static void Apply(const Slot& slot) noexcept;

    std::array<Slot, 1024> mSlots{};
    bool mDirty = false;
  };

  /// One thread's share of a collection; its writer stays open between collections.
  struct alignas(
    128
  ) Participant
  {
    Vector<Bits> gray;
    Vector<Bits> lost;           // children without a parent
    Vector<Bits> undecided;      // lost their mark (edges)
    Vector<Named> named;         // new edges to something unmarked
    Vector<Named> rescued;       // of those two, what K names
    Vector<Bits> unknown;        // marked with kParentUnknown
    Vector<Bits> recent;         // containers marked in this collection
    Vector<Bits> objectChildren; // marked through a LuaObject
    Vector<Bits> staticChildren;
    Vector<Bits> held;
    Vector<Bits> functions;   // functions, upvalues and prototypes read for the first time
    Vector<Bits> weakWritten; // weak tables a clear took a strong edge from
    Vector<Bits> shrink;      // threads whose stack is to be trimmed
    std::array<Vector<Bits>, sweep_boundaries::kListCount> suspects; // unmarked, by the list they are on
    Vector<Bits> strings;                                            // the same, strings
    Vector<Bits> byHeader;
    Vector<WeakTable> weak;      // read in this collection
    Vector<WeakTable> weakKept;  // marked, for the next one
    Vector<WeakTable> weakKeys;  // marked, their keys to be cleared
    Vector<WeakTable> weakLater; // not marked before the userdata set aside
    Vector<WeakTable> modes;     // metatables with a `__mode`, first seen
    Vector<RemovedKey> removed;
    Vector<RemovedKey> removedKept;
    Vector<Bits> dying;   // scratch: what goes from the part being freed
    Vector<Bits> leaving; // scratch of `Exchange`
    Vector<Bits> added;
    Vector<Bits> before;
    Vector<Bits> after;
    CountChanges counts;
    lua::ArenaFreeMemory gather{nullptr, nullptr, &MoreGatherMemory};
    std::uint32_t segment = 0; // the one being written; 0: none
    std::size_t walked = 0;
    long long busy = 0; // SCFA_LUAGC_TIMING: this round's ticks, without the waits
    long long waited = 0;
    bool modeChanged = false;
  };

  /// One of the collector's lists as an array, oldest object first. An object keeps its slot until it goes.
  struct KeptList
  {
    Vector<Bits> slots;          // 0: a hole; the last one is not
    Vector<std::uint64_t> going; // a bit per slot, all clear between uses
    Vector<Bits> byHeader;       // unmarked objects their header kept
    std::size_t holes = 0;
    std::size_t asked = 0; // this collection asks every slot from here on

    [[nodiscard]] Bits Top() const noexcept
    {
      return slots.empty() ? 0u : slots.back();
    }
  };

  // What `sBackground`'s thread works with is `no_destroy`: the thread may still run when the program ends.

  // The heap the kept data is about. Null, set under `sBackground`'s lock: the memory they take is given back.
  std::atomic<const global_State*> sHeap{nullptr};
  lu_mem sHeapBlocks = 0;              // its `nblocks` at its last collection
  const global_State* sLast = nullptr; // the last heap a sim collection was about; only compared
  unsigned sInARow = 0;                // collections of it so far with no other heap's in between
  // So many until a smaller heap gets the larger one's memory. A state collects itself twice in a row as it opens and
  // is filled, so two say nothing; one that goes on alone (the larger heap is of a game nobody plays on) gets it soon.
  constexpr unsigned kTakesOverAfter = 8u;
  std::atomic<bool> sValid{false};
  constinit thread_local bool sActive = false; // this collection marks here
  bool sSweeping = false; // a sweep that did not reach its end leaves it set: the arrays are not the lists
  std::uint64_t sEpoch = 0;

  std::uint64_t* sMarks = nullptr;   // kRangeBits bits each
  std::uint64_t* sWritten = nullptr; // reported by the hooks since the last collection
  std::uint64_t* sMode = nullptr;    // tables that serve as a metatable
  std::uint64_t* sNew = nullptr;     // the background job's: containers marked in the last collection
  std::size_t sWordsUsed = 0;
  std::atomic<std::size_t> sChunksReady{0};  // of the side tables, from the first one: in memory
  std::atomic<std::size_t> sChunksWanted{0}; // what the heap needs, and some more
  std::atomic<bool> sFollows{false};         // the side tables grow with the heap
  std::size_t sChunksUsed = 0;               // by this collection
  std::size_t sChunksWritten = 0;            // by any since the last full mark: the others are empty
  std::array<Entry*, kRangeBits / kChunkEntries> sEntries{};
  std::array<std::byte*, kRangeBits / kChunkEntries / kChunksPerGather> sGatherMemory{}; // kGatherBlock each
  std::atomic<std::size_t> sGatherReady{0};                                              // of them, from the first one
  std::size_t sGatherWanted = sGatherMemory.size(); // no more than that stand ready
  Bits sBase = 0;

  std::array<Segment*, kMaxSegments> sSegments{}; // [0] is never handed out
  std::uint32_t sSegmentCount = 1;
  [[clang::no_destroy]] Vector<std::uint32_t> sFreeSegments;
  [[clang::no_destroy]] std::mutex sSegmentLock;
  std::size_t sSegmentLimit = kMaxSegments;
  bool sClearing = false; // the weak clears have begun

  Bits* sWrittenList = nullptr; // kMaxWritten
  std::atomic<std::uint32_t> sWrittenCount{0};

  [[clang::no_destroy]] Vector<Participant> sParticipants;
  [[clang::no_destroy]] std::array<KeptList, sweep_boundaries::kListCount> sKept;
  std::size_t sStringCount = 0; // interned after the last collection
  [[clang::no_destroy]] Vector<Bits> sStringsByHeader;
  [[clang::no_destroy]] Vector<Bits> sStringSuspects;
  [[clang::no_destroy]] std::array<Vector<Bits>, sweep_boundaries::kListCount> sSuspects;
  [[clang::no_destroy]] Vector<Bits> sUndecided;
  [[clang::no_destroy]] Vector<Bits> sUnknown; // what the background job has to find a parent for
  [[clang::no_destroy]] Vector<Bits> sRecent;
  [[clang::no_destroy]] Vector<Bits> sFunctions;
  [[clang::no_destroy]] Vector<Bits> sObjectChildren;
  [[clang::no_destroy]] Vector<Bits> sStaticChildren;
  [[clang::no_destroy]] Vector<lua_State*> sDropped; // threads without a mark that have open upvalues
  [[clang::no_destroy]] Vector<Bits> sKeptOfDropped; // their upvalues and values marked by this collection
  [[clang::no_destroy]] Vector<Bits> sAside; // the userdata this collection finalizes, in order; for AskAhead only
  [[clang::no_destroy]] Vector<Bits> sHeld;
  [[clang::no_destroy]] Vector<WeakTable> sWeak;
  [[clang::no_destroy]] Vector<WeakTable> sModes;
  [[clang::no_destroy]] Vector<RemovedKey> sRemoved;
  Bits sMainBits = 0;                                // the main thread
  Ref sMainList = kNoList;                           // the main thread's edges: it is walked, but not marked
  Table* sDefaultMetatables[2] = {nullptr, nullptr}; // a table's and a userdata's
  std::array<LuaObject*, kSentinels> sSentinels{};   // empty LuaObjects that split the root state's list
  // LuaGcUpdateGetStats
  std::atomic<long> sCollections{0};
  std::atomic<long> sFullMarks{0};
  std::atomic<long> sFailures{0};
  std::atomic<long> sSpreads{0};
  std::atomic<long> sRereads{0};
  std::atomic<long> sChecked{0};
  std::atomic<long> sUnchecked{0};
  std::atomic<std::size_t> sMemory{0};    // of the tables and lists, but for `sMarks`, which stay
  std::atomic<std::size_t> sGiveBacks{0}; // of `Between`'s last step

  // ---- the side tables

  // The compiler's own atomics where every object passes: Microsoft's <atomic> gives its functions a processor feature
  // that our x64 build does not name (cmpxchg16b), so LLVM 23 inlines none of them and each access would be a call.

  /// Zeroed memory for the tables and lists beside the heap; null when there is none.
  template <class T>
  [[nodiscard]] T* TakeMemory(
    const std::size_t bytes
  ) noexcept
  {
    void* const block = lua::LargeBufferAllocate(bytes);
    sMemory.fetch_add(block != nullptr ? bytes : 0u, std::memory_order_relaxed);
    return static_cast<T*>(block);
  }

  /// Puts the pages of `count` items in memory and changes nothing: other threads may be writing there. A page has no
  /// memory before its first write, and compilers may drop a plain store of 0 or make a load of an atomic `or` with 0.
  template <class T>
  void MakePages(
    T* const items,
    const std::size_t count
  ) noexcept
  {
    constexpr std::size_t kPage = 4096u;
    for (std::size_t at = 0; at < count; at += kPage / sizeof(T)) {
      T zero{};
      (void)std::atomic_ref<T>(items[at]).compare_exchange_strong(zero, T{}, std::memory_order_relaxed);
    }
  }

  template <class T>
  void GiveBack(
    T*& block,
    const std::size_t bytes
  ) noexcept
  {
    if (block != nullptr) {
      lua::LargeBufferFree(block, bytes);
      block = nullptr;
      sMemory.fetch_sub(bytes, std::memory_order_relaxed);
    }
  }

  [[nodiscard]] inline GCObject* ObjectOf(
    const Bits edge
  ) noexcept
  {
    return static_cast<GCObject*>(lua::PointerFromBits(edge & kAddress));
  }

  [[nodiscard]] inline std::size_t IndexOf(
    const Bits edge
  ) noexcept
  {
    return static_cast<std::size_t>((edge - sBase) >> kIndexShift);
  }

  [[nodiscard]] inline Entry& EntryOf(
    const Bits edge
  ) noexcept
  {
    const std::size_t index = IndexOf(edge);
    return sEntries[index >> kChunkShift][index & (kChunkEntries - 1u)];
  }

  [[nodiscard]] inline Bits LoadParent(
    Entry& entry
  ) noexcept
  {
    return __atomic_load_n(&entry.parent, __ATOMIC_RELAXED);
  }

  inline void StoreParent(
    Entry& entry,
    const Bits parent
  ) noexcept
  {
    __atomic_store_n(&entry.parent, parent, __ATOMIC_RELAXED);
  }

  [[nodiscard]] inline bool TestBit(
    std::uint64_t* const words,
    const std::size_t index
  ) noexcept
  {
    return (__atomic_load_n(&words[index >> 6], __ATOMIC_RELAXED) >> (index & 63u) & 1u) != 0u;
  }

  /// True for the one caller that set it.
  [[nodiscard]] inline bool SetBit(
    std::uint64_t* const words,
    const std::size_t index
  ) noexcept
  {
    const std::uint64_t bit = std::uint64_t{1} << (index & 63u);
    return (__atomic_fetch_or(&words[index >> 6], bit, __ATOMIC_RELAXED) & bit) == 0u;
  }

  inline void ClearBit(
    std::uint64_t* const words,
    const std::size_t index
  ) noexcept
  {
    (void)__atomic_fetch_and(&words[index >> 6], ~(std::uint64_t{1} << (index & 63u)), __ATOMIC_RELAXED);
  }

  [[nodiscard]] inline bool Marked(
    const Bits edge
  ) noexcept
  {
    return TestBit(sMarks, IndexOf(edge));
  }

  void CountChanges::Apply(
    const Slot& slot
  ) noexcept
  {
    (void)__atomic_fetch_add(&EntryOf(slot.object).count, static_cast<std::uint32_t>(slot.change), __ATOMIC_RELAXED);
  }

  void CountChanges::Add(
    const Bits edge,
    const std::int32_t change
  ) noexcept
  {
    const Bits object = edge & kAddress;
    Slot& slot = mSlots[(object >> 4) * 2654435761u >> 22];
    if (slot.object != object) {
      if (slot.change != 0) {
        Apply(slot);
      }
      slot = Slot{object, 0};
      __builtin_prefetch(&EntryOf(object), 1); // here by the time it is added
      mDirty = true;
    }
    slot.change += change;
  }

  /// Every participant flushes before anyone reads a count.
  void CountChanges::Flush() noexcept
  {
    if (!mDirty) {
      return;
    }
    for (Slot& slot : mSlots) {
      if (slot.change != 0) {
        Apply(slot);
      }
      slot = Slot{};
    }
    mDirty = false;
  }

  /// The sweep's rule (sweeplist with limit 0, FAF's weak-mode mask) with the bitmap's mark.
  [[nodiscard]] bool KeptBySweep(
    const GCObject* const object
  ) noexcept
  {
    return (object->gch.marked & 0xF9u) != 0u || Marked(lua::PointerBits(object));
  }

  // ---- the write hooks

  /// Reports `object`, of any heap and on any thread, as written. Only objects of the kept heap have a mark: another
  /// heap never touches what is shared, and what has no mark is read whole when it is reached.
  void NoteWritten(
    const void* const object
  ) noexcept
  {
    if (!sValid.load(std::memory_order_acquire)) { // else the marks are those `Mark` finished with
      return;
    }
    // The whole address: a host's own block can lie outside the range.
    const std::uintptr_t index = (reinterpret_cast<std::uintptr_t>(object) - lua::gArenaBias - sBase) >> kIndexShift;
    if (index >= kRangeBits || !TestBit(sMarks, index) || !SetBit(sWritten, index)) {
      return;
    }
    const Bits bits = lua::PointerBits(object);
    const std::uint32_t at = sWrittenCount.fetch_add(1u, std::memory_order_relaxed);
    if (at < kMaxWritten) {
      std::atomic_ref<Bits>(sWrittenList[at]).store(bits, std::memory_order_relaxed);
    } else {
      sValid.store(false, std::memory_order_relaxed);
    }
  }

  /// A userdata of `g` got another metatable. A call of its own, as lua::gc_log::Note.
  [[gnu::noinline]] void NoteUserdataWritten(
    const global_State* const g,
    const GCObject* const userdata
  ) noexcept
  {
    if (sHeap.load(std::memory_order_relaxed) == g) {
      NoteWritten(userdata);
    }
  }

  /// Any thread: the kept data no longer describes the heap; the next collection marks it in full.
  void Invalidate() noexcept
  {
    sValid.store(false, std::memory_order_relaxed);
  }

  /// Any thread, before other code than this file's frees objects of `g` or takes them off their list. Whoever hands
  /// the heap back to the sim thread orders this before its next collection, as it does the heap's own words.
  void ObjectsGoUnseen(
    const global_State* const g
  ) noexcept
  {
    if (sHeap.load(std::memory_order_relaxed) == g) {
      Invalidate(); // only that: the thread between two collections may be in the side data
    }
  }

  // ---- edge lists

  [[nodiscard]] inline std::uint32_t* ListAt(
    const Ref list
  ) noexcept
  {
    return sSegments[list >> 16]->words + (list & 0xFFFFu);
  }

  template <class Visit>
  inline void EachEdge(
    Ref list,
    Visit&& visit
  )
  {
    while (list > kEmptyList) {
      const std::uint32_t* const words = ListAt(list);
      const std::uint32_t count = words[1];
      for (std::uint32_t index = 0; index < count; ++index) {
        visit(words[kListHeader + index]);
      }
      list = words[2];
    }
  }

  /// With the clears begun there is no way back to the shipped mark, so the limit no longer counts.
  [[nodiscard]] std::size_t SegmentLimit() noexcept
  {
    return sClearing ? kMaxSegments : sSegmentLimit;
  }

  /// One more segment, on no list yet. The caller holds the lock, or is alone.
  [[nodiscard]] std::uint32_t NewSegment()
  {
    if (sSegmentCount >= SegmentLimit()) {
      throw std::bad_alloc();
    }
    auto segment = std::make_unique<Segment>();
    segment->words = TakeMemory<std::uint32_t>(kSegmentBytes);
    if (segment->words == nullptr) {
      throw std::bad_alloc();
    }
    sSegments[sSegmentCount] = segment.release();
    return sSegmentCount++;
  }

  /// One more segment to write to, its pages in memory. The caller is alone.
  void AddFreeSegment()
  {
    const std::uint32_t index = NewSegment();
    MakePages(sSegments[index]->words, kSegmentWords);
    sFreeSegments.push_back(index);
  }

  void OpenSegment(
    Participant& p
  )
  {
    const std::lock_guard lock(sSegmentLock);
    if (p.segment != 0u) {
      sSegments[p.segment]->open = false;
      p.segment = 0u;
    }
    std::uint32_t index = 0;
    if (!sFreeSegments.empty()) {
      index = sFreeSegments.back();
      sFreeSegments.pop_back();
    } else {
      index = NewSegment();
    }
    Segment& segment = *sSegments[index];
    segment.used = 0;
    segment.dropped.store(0u, std::memory_order_relaxed);
    segment.open = true;
    p.segment = index;
  }

  /// Writes one container's edge list, in as many pieces as segments ask for.
  class ListWriter
  {
  public:
    ListWriter(
      Participant& p,
      const Bits owner
    )
      : mParticipant(p)
      , mOwner(owner)
    {}

    [[gnu::always_inline]] void Add(
      const Bits edge
    )
    {
      if (mNext == mEnd) [[unlikely]] {
        NewPiece();
      }
      *mNext++ = edge;
    }

    /// The list's first piece; `last` gets the last one.
    [[nodiscard]] Ref Finish(
      Ref* const last = nullptr
    )
    {
      ClosePiece();
      if (last != nullptr) {
        *last = mPiece;
      }
      return mFirst != kNoList ? mFirst : kEmptyList;
    }

    /// Whether what was written is `list` again: then its place is free again, and there is nothing to finish.
    [[nodiscard]] bool TakeBackIfSame(
      const Ref list
    ) noexcept
    {
      if (mFirst == kNoList) {
        return list <= kEmptyList;
      }
      ClosePiece();
      const std::uint32_t* const written = ListAt(mPiece);
      if (mFirst != mPiece || list <= kEmptyList) {
        return false;
      }
      const std::uint32_t* const words = ListAt(list);
      if (
        words[1] != written[1] || words[2] != kNoList ||
        std::memcmp(words + kListHeader, written + kListHeader, words[1] * sizeof(Bits)) != 0
      ) {
        return false;
      }
      sSegments[mPiece >> 16]->used = mPiece & 0xFFFFu;
      return true;
    }

  private:
    [[gnu::noinline]] void NewPiece()
    {
      constexpr std::size_t kSmallestPiece = kListHeader + 13u;
      ClosePiece();
      Segment* segment = mParticipant.segment != 0u ? sSegments[mParticipant.segment] : nullptr;
      if (segment == nullptr || segment->used + kSmallestPiece > kSegmentWords) {
        OpenSegment(mParticipant);
        segment = sSegments[mParticipant.segment];
      }
      const Ref piece = (mParticipant.segment << 16) | segment->used;
      std::uint32_t* const words = segment->words + segment->used;
      words[0] = mOwner;
      words[1] = 0u;
      words[2] = kNoList;
      if (mPiece != kNoList) {
        ListAt(mPiece)[2] = piece;
      } else {
        mFirst = piece;
      }
      mPiece = piece;
      mNext = words + kListHeader;
      mEnd = segment->words + kSegmentWords;
    }

    void ClosePiece() noexcept
    {
      if (mNext == nullptr) {
        return;
      }
      Segment& segment = *sSegments[mPiece >> 16];
      std::uint32_t* const words = ListAt(mPiece);
      words[1] = static_cast<std::uint32_t>(mNext - words - kListHeader);
      segment.used = static_cast<std::uint32_t>(mNext - segment.words);
      mNext = mEnd = nullptr;
    }

    Participant& mParticipant;
    Bits mOwner;
    Ref mFirst = kNoList;
    Ref mPiece = kNoList;
    std::uint32_t* mNext = nullptr;
    std::uint32_t* mEnd = nullptr;
  };

  void DropPiece(
    const Ref piece
  ) noexcept
  {
    std::uint32_t* const words = ListAt(piece);
    std::atomic_ref<std::uint32_t>(words[0]).store(0u, std::memory_order_relaxed);
    (void)sSegments[piece >> 16]->dropped.fetch_add(
      words[1] + static_cast<std::uint32_t>(kListHeader), std::memory_order_relaxed
    );
  }

  void DropList(
    Ref list
  ) noexcept
  {
    while (list > kEmptyList) {
      const Ref next = ListAt(list)[2];
      DropPiece(list);
      list = next;
    }
  }
  // ---- reading an object

  [[nodiscard]] inline Bits EdgeOf(
    const TObject& slot
  ) noexcept
  {
    if (slot.tt < LUA_TSTRING) {
      return 0u;
    }
    const Bits bits = lua::PointerBits(static_cast<GCObject*>(slot.value.p));
    return bits == 0u ? 0u : (slot.tt == LUA_TSTRING ? bits | kEdgeString : bits);
  }

  /// `luaT_gettm(metatable, TM_MODE)` as the parallel mark asks it: a miss is remembered in the metatable's flags.
  [[nodiscard]] std::uint32_t ModeOf(
    const global_State* const g,
    Table* const metatable
  )
  {
    constexpr int kModeBit = 1 << parallel_mark::kLuaTagMethodMode;
    if ((__atomic_load_n(&metatable->flags, __ATOMIC_RELAXED) & kModeBit) != 0) {
      return 0u;
    }
    const TObject* const mode = luaH_getstr(metatable, g->tmname[parallel_mark::kLuaTagMethodMode]);
    if (mode->tt == LUA_TNIL) {
      (void)std::atomic_ref<int8_t>(metatable->flags)
        .fetch_or(static_cast<int8_t>(kModeBit), std::memory_order_relaxed);
      return 0u;
    }
    if (mode->tt != LUA_TSTRING) {
      return 0u;
    }
    const char* const text = static_cast<TString*>(mode->value.p)->str;
    return (std::strchr(text, 'k') != nullptr ? kWeakKey : 0u) | (std::strchr(text, 'v') != nullptr ? kWeakValue : 0u);
  }

  [[nodiscard]] inline int SlotCount(
    const Table* const h
  ) noexcept
  {
    return h->sizearray + (1 << h->lsizenode);
  }

  /// The strong references of the slots [begin, end), array first, and the slots with a removed key.
  template <class Sink>
  void ReadSlots(
    Participant& p,
    Table* const h,
    const std::uint32_t mode,
    const int begin,
    const int end,
    Sink&& sink
  )
  {
    const int array = h->sizearray;
    if ((mode & kWeakValue) == 0u) {
      for (int index = begin; index < std::min(end, array); ++index) {
        if (const Bits edge = EdgeOf(h->array[index]); edge != 0u) {
          sink(edge);
        }
      }
    }
    if (mode == (kWeakKey | kWeakValue)) {
      return; // nothing strong, and the key clear sees every node
    }
    const bool keys = (mode & kWeakKey) == 0u;
    for (int index = std::max(begin - array, 0); index < end - array; ++index) {
      Node& node = h->node[index];
      if (node.i_val.tt != LUA_TNIL) {
        if (keys) {
          if (const Bits edge = EdgeOf(node.Key()); edge != 0u) {
            sink(edge);
          }
        }
        if ((mode & kWeakValue) == 0u) {
          if (const Bits edge = EdgeOf(node.i_val); edge != 0u) {
            sink(edge);
          }
        }
      } else if (keys && node.KeyTag() >= LUA_TSTRING) {
        p.removed.push_back(RemovedKey{lua::PointerBits(&node), lua::PointerBits(h)});
      }
    }
  }

  /// What reading a table does besides its slots: the metatable, the weak modes, the written flag. Returns the mode.
  template <class Sink>
  std::uint32_t ReadTableHead(
    const global_State* const g,
    Participant& p,
    Table* const h,
    Sink&& sink
  )
  {
    Table* const metatable = h->metatable;
    if (metatable != sDefaultMetatables[0]) {
      sink(lua::PointerBits(metatable));
    }
    const std::uint32_t mode = ModeOf(g, metatable);
    if (
      const std::size_t index = IndexOf(lua::PointerBits(metatable));
      !TestBit(sMode, index) && SetBit(sMode, index) && mode != 0u
    ) {
      p.modes.push_back(WeakTable{lua::PointerBits(metatable), mode});
    }
    if (mode != 0u) {
      h->marked = static_cast<lu_byte>(
        (h->marked & ~0x6u) | ((mode & kWeakKey) != 0u ? 0x2u : 0u) | ((mode & kWeakValue) != 0u ? 0x4u : 0u)
      );
      p.weak.push_back(WeakTable{lua::PointerBits(h), mode});
    }
    h->gcFlags = 0u; // the next store reports it; no list buffer has number 0, so lua_GcCleanLists reads the slots
    return mode;
  }

  /// Every reference of a container that is not a table.
  template <class Sink>
  void ReadOther(
    GCObject* const object,
    Sink&& sink
  )
  {
    const auto value = [&sink](const TObject& slot) {
      if (const Bits edge = EdgeOf(slot); edge != 0u) {
        sink(edge);
      }
    };
    const auto string = [&sink](const TString* const text) {
      sink(lua::PointerBits(text) | kEdgeString);
    };
    switch (object->gch.tt) {
    case LUA_CFUNCTION:
      for (int index = 0; index < object->cl.c.nupvalues; ++index) {
        value(object->cl.c.upvalue[index]);
      }
      return;
    case LUA_TFUNCTION: {
      LClosure* const cl = &object->cl.l;
      value(cl->g);
      if (cl->p != nullptr) {
        sink(lua::PointerBits(cl->p));
      }
      for (int index = 0; index < cl->nupvalues; ++index) {
        if (cl->upvals[index] != nullptr) {
          sink(lua::PointerBits(cl->upvals[index]) | kEdgeUpvalue);
        }
      }
      return;
    }
    case LUA_TUPVALUE:
      value(object->uv.value);
      return;
    case LUA_TUSERDATA:
      if (object->u.metatable != nullptr && object->u.metatable != sDefaultMetatables[1]) {
        sink(lua::PointerBits(object->u.metatable));
      }
      return;
    case LUA_TTHREAD: {
      const lua_State* const thread = &object->th;
      value(thread->_gt);
      for (const TObject* slot = thread->stack; slot < thread->top; ++slot) {
        value(*slot);
      }
      return;
    }
    case LUA_TPROTO: {
      const Proto* const f = &object->p;
      if (f->source != nullptr) {
        string(f->source);
      }
      for (int index = 0; index < f->sizek; ++index) {
        if (f->k[index].tt == LUA_TSTRING) {
          value(f->k[index]);
        }
      }
      for (int index = 0; index < f->sizeupvalues; ++index) {
        if (f->upvalues[index] != nullptr) {
          string(f->upvalues[index]);
        }
      }
      for (int index = 0; index < f->sizep; ++index) {
        if (f->p[index] != nullptr) {
          sink(lua::PointerBits(f->p[index]));
        }
      }
      for (int index = 0; index < f->sizelocvars; ++index) {
        // traverseproto skips the same malformed names (and reports them).
        const auto name = reinterpret_cast<std::uintptr_t>(f->locvars[index].varname);
        if (name >= 0x00100000u && (name & 3u) == 0u) {
          string(f->locvars[index].varname);
        }
      }
      return;
    }
    default:
      return;
    }
  }

  /// Every reference of a container, and what reading a table notes besides.
  template <class Sink>
  void ReadInto(
    const global_State* const g,
    Participant& p,
    GCObject* const object,
    Sink&& sink
  )
  {
    if (object->gch.tt == LUA_TTABLE) {
      Table* const h = &object->h;
      const std::uint32_t mode = ReadTableHead(g, p, h, sink);
      ReadSlots(p, h, mode, 0, SlotCount(h), sink);
    } else {
      ReadOther(object, sink);
    }
  }

  /// Reads a container whole into a new list, telling `sink` every edge.
  template <class Sink>
  [[nodiscard]] Ref ReadContainer(
    const global_State* const g,
    Participant& p,
    GCObject* const object,
    Sink&& sink
  )
  {
    const Bits bits = lua::PointerBits(object);
    ListWriter list(p, object->gch.tt == LUA_TTHREAD ? bits | 1u : bits);
    ReadInto(g, p, object, [&](const Bits edge) {
      list.Add(edge);
      sink(edge);
    });
    return list.Finish();
  }
  // ---- marking

  /// `if (!ismarked(o)) mark(o)`: the one caller that marks it becomes its parent and walks it.
  [[gnu::always_inline]] inline bool Claim(
    Participant& p,
    const Bits edge,
    const Bits parent
  )
  {
    const std::size_t index = IndexOf(edge);
    if (TestBit(sMarks, index)) [[likely]] {
      return false;
    }
    if ((edge & kEdgeUpvalue) != 0u && ObjectOf(edge)->gch.marked != 0u) {
      return false; // open: traverselclosure leaves it to its thread's stack
    }
    if (!SetBit(sMarks, index)) {
      return false;
    }
    StoreParent(EntryOf(edge), parent);
    if ((edge & kEdgeString) == 0u) {
      p.gray.push_back(edge & kAddress);
      p.recent.push_back(edge & kAddress);
    }
    return true;
  }

  /// `traversestack` for a marked thread (or the main one): the nil tail, and whether to trim it later.
  void ClearThreadTail(
    Participant& p,
    lua_State* const thread
  )
  {
    if (parallel_mark::ThreadNeedsSimThread(thread, parallel_mark::ClearThreadStackTail(thread))) {
      p.shrink.push_back(lua::PointerBits(thread));
    }
  }

  /// Walks a marked object, from its list if it has one, else from the object; its edges count from now on.
  void Walk(
    const global_State* const g,
    Participant& p,
    const Bits bits
  )
  {
    ++p.walked;
    GCObject* const object = ObjectOf(bits);
    if (object == valtogco(g->mainthread)) {
      return; // a root of its own, with sMainList
    }
    Entry& entry = EntryOf(bits);
    const auto claim = [&p, bits](const Bits edge) {
      p.counts.Add(edge, 1);
      (void)Claim(p, edge, bits);
    };
    if (entry.list != kNoList) {
      EachEdge(entry.list, claim);
      return;
    }
    const lu_byte type = object->gch.tt;
    if (type == LUA_TUSERDATA) {
      if (object->u.metatable == nullptr || object->u.metatable == sDefaultMetatables[1]) {
        return; // its one reference is a root
      }
    } else if (type != LUA_TTABLE && type != LUA_TTHREAD) {
      p.functions.push_back(bits);
    }
    entry.list = ReadContainer(g, p, object, claim);
    if (type == LUA_TTHREAD) {
      ClearThreadTail(p, &object->th);
    }
  }

  [[clang::no_destroy]] Vector<Bits> sPool;

  /// Work shared between the participants of one round.
  struct Shared
  {
    std::mutex mutex;
    Vector<Bits>& pool = sPool; // keeps its memory
    std::atomic<std::size_t> poolSize{0};
    std::atomic<bool> failed{false}; // a participant threw: the round is void, nobody waits for its work
    std::atomic<bool> again{false};  // the round ends early with work in the pool: see `Participate`
    std::atomic<std::size_t> here{0};
    int busy = 0;
    int rounds = 0;

    Shared()
    {
      pool.clear();
    }

    /// True when there is a round to run: the first one, and one after each that ended early.
    [[nodiscard]] bool NextRound() noexcept
    {
      if (rounds++ == 0) {
        return true;
      }
      const bool early = again.exchange(false, std::memory_order_relaxed);
      sSpreads += early ? 1 : 0;
      return early;
    }

    /// `work` for ForAll: what an early end left is for all threads.
    [[nodiscard]] std::size_t Work(
      const std::size_t work
    ) const noexcept
    {
      return rounds == 1 ? work : kSmallWork;
    }

    /// Puts what every participant's `member` holds into the pool, before a round.
    void Fill(
      Vector<Bits> Participant::* const member
    )
    {
      for (Participant& p : sParticipants) {
        pool.insert(pool.end(), (p.*member).begin(), (p.*member).end());
        (p.*member).clear();
      }
      poolSize.store(pool.size(), std::memory_order_relaxed);
    }
  };

  /// One participant of a round: `source(p)` hands out the round's own work until it returns false, `visit(p, bits)`
  /// takes an object off the gray stack.
  template <class Source, class Visit>
  void ParticipateUnguarded(
    Participant& p,
    Vector<Bits>& gray,
    Shared& shared,
    Source&& source,
    Visit&& visit
  )
  {
    constexpr std::size_t kShareAbove = 32u;
    constexpr std::size_t kBatch = 16u;
    constexpr unsigned kPatience = 600u;        // pauses: 10 to 30 microseconds
    constexpr std::size_t kSpreadAfter = 1500u; // objects, about 100 microseconds: a round's start costs less
    constexpr int kMaxRounds = 32;
    {
      const std::lock_guard lock(shared.mutex);
      ++shared.busy;
      ++shared.here;
    }
    const auto leave = [&shared] {
      shared.here.fetch_sub(1u, std::memory_order_relaxed);
    };
    std::size_t visited = 0;
    bool holding = true;
    bool sourceLeft = true;
    unsigned waited = 0;
    long long waitStart = 0;
    const bool timed = p.busy != 0;
    for (;;) {
      if (shared.failed.load(std::memory_order_relaxed)) {
        return;
      }
      if (shared.again.load(std::memory_order_relaxed)) {
        const std::lock_guard lock(shared.mutex);
        shared.pool.insert(shared.pool.end(), gray.begin(), gray.end());
        gray.clear();
        shared.poolSize.store(shared.pool.size(), std::memory_order_relaxed);
        shared.busy -= holding ? 1 : 0;
        if (timed && !holding) {
          p.waited += lua::GcTimer::Now() - waitStart;
        }
        leave();
        return; // `source` keeps what it has left for the next round
      }
      if (gray.empty()) {
        if (sourceLeft) {
          sourceLeft = source(p);
          continue;
        }
        if (holding || waited % 16u == 0u) {
          const std::lock_guard lock(shared.mutex);
          if (holding) {
            holding = false;
            --shared.busy;
            waitStart = timed ? lua::GcTimer::Now() : 0;
          }
          if (!shared.pool.empty()) {
            const std::size_t take = std::max<std::size_t>(1u, shared.pool.size() / (sParticipants.size() + 1u));
            gray.assign(shared.pool.end() - static_cast<std::ptrdiff_t>(take), shared.pool.end());
            shared.pool.resize(shared.pool.size() - take);
            shared.poolSize.store(shared.pool.size(), std::memory_order_relaxed);
            ++shared.busy;
            holding = true;
            waited = 0;
            if (timed) {
              p.waited += lua::GcTimer::Now() - waitStart;
            }
            continue;
          }
          if (shared.busy == 0) {
            waited = kPatience;
          }
        }
        if (++waited > kPatience) {
          if (timed) {
            p.waited += lua::GcTimer::Now() - waitStart;
          }
          leave();
          return;
        }
        platform::SpinPause();
        continue;
      }

      std::array<Bits, kBatch> taken{};
      const std::size_t count = std::min(kBatch, gray.size());
      for (std::size_t index = 0; index < count; ++index) {
        taken[index] = gray.back();
        gray.pop_back();
        __builtin_prefetch(ObjectOf(taken[index]));
        __builtin_prefetch(&EntryOf(taken[index]));
      }
      for (std::size_t index = 0; index < count; ++index) {
        visit(p, taken[index]);
      }
      visited += count;

      if (gray.size() <= kShareAbove) {
        continue;
      }
      if (shared.poolSize.load(std::memory_order_relaxed) != 0u) {
        if (
          visited >= kSpreadAfter && shared.here.load(std::memory_order_relaxed) * 2u < sParticipants.size() &&
          shared.rounds < kMaxRounds
        ) {
          shared.again.store(true, std::memory_order_relaxed);
        }
      } else {
        const std::lock_guard lock(shared.mutex);
        const std::size_t give = gray.size() / 2u;
        shared.pool.insert(shared.pool.end(), gray.end() - static_cast<std::ptrdiff_t>(give), gray.end());
        gray.resize(gray.size() - give);
        shared.poolSize.store(shared.pool.size(), std::memory_order_relaxed);
      }
    }
  }

  /// `ParticipateUnguarded`; what it throws (memory for a list) ends the round for everyone and goes to the caller.
  template <class Source, class Visit>
  void Participate(
    Participant& p,
    Vector<Bits>& gray,
    Shared& shared,
    Source&& source,
    Visit&& visit
  )
  {
    try {
      ParticipateUnguarded(p, gray, shared, source, visit);
    } catch (...) {
      shared.failed.store(true, std::memory_order_relaxed);
      throw;
    }
  }

  /// Hands out [0, count) in runs of `grain` to whoever asks.
  struct Counter
  {
    std::size_t count = 0;
    std::size_t grain = 1;
    std::atomic<std::size_t> next{0};

    [[nodiscard]] bool Take(
      std::size_t& begin,
      std::size_t& end
    ) noexcept
    {
      if (next.load(std::memory_order_relaxed) >= count) {
        return false;
      }
      begin = next.fetch_add(grain, std::memory_order_relaxed);
      end = std::min(count, begin + grain);
      return begin < count;
    }

    template <class Body>
    void Run(
      Body&& body
    )
    {
      std::size_t begin = 0;
      std::size_t end = 0;
      while (Take(begin, end)) {
        for (std::size_t index = begin; index < end; ++index) {
          body(index);
        }
      }
    }
  };

  /// One collection; its times are for SCFA_LUAGC_TIMING only.
  struct Collection
  {
    global_State* g = nullptr;
    lua_State* state = nullptr;
    GcWorkerPoolInfo pool;
    const char* full = nullptr; // why it marks everything
    std::size_t undecided = 0;
    std::size_t rescued = 0;
    std::size_t written = 0;
    std::size_t fresh = 0; // new objects the sweep split
    std::size_t walked = 0;
    std::size_t freed = 0;
    std::size_t freedThreads = 0;
    struct SLap
    {
      const char* name;
      long long wall;
      long long busy; // each round's longest share, added up
      long long mean; // and its mean one
    };
    Vector<SLap> laps;
    long long last = 0;
    long long busy = 0;
    long long mean = 0;
    int rounds = 0;
    int alone = 0; // rounds the sim thread ran by itself

    void Lap(
      const char* const name
    )
    {
      if (last != 0) {
        const long long now = lua::GcTimer::Now();
        laps.push_back(SLap{name, now - last, busy, mean});
        last = now;
        busy = 0;
        mean = 0;
      }
    }
  };
  Collection sNow;

  /// A round: `body` runs once per participant, on as many threads as are free; with little `work` (items of about
  /// 50 ns) only once, so it takes everything from what the participants share.
  template <class Body>
  void ForAll(
    Collection& now,
    const std::size_t work,
    Body&& body
  )
  {
    const bool timed = now.last != 0;
    const auto run = [&body, timed](Participant& p) {
      if (!timed) {
        body(p);
        return;
      }
      p.waited = 0;
      p.busy = lua::GcTimer::Now();
      body(p);
      p.busy = lua::GcTimer::Now() - p.busy - p.waited;
    };
    ++now.rounds;
    if (work < kSmallWork) {
      ++now.alone;
      run(sParticipants[0]);
      now.busy += sParticipants[0].busy;
      sParticipants[0].busy = 0;
      return;
    }
    now.pool.ParallelFor(sParticipants.size(), 1u, [&run](const std::size_t begin, const std::size_t end) {
      for (std::size_t index = begin; index < end; ++index) {
        run(sParticipants[index]);
      }
    });
    if (timed) {
      long long longest = 0;
      long long sum = 0;
      for (Participant& p : sParticipants) {
        longest = std::max(longest, p.busy);
        sum += p.busy;
        p.busy = 0;
      }
      now.busy += longest;
      now.mean += sum / static_cast<long long>(sParticipants.size());
    }
  }

  /// Moves every participant's `member` behind `target`.
  template <class T>
  void Gather(
    Vector<T>& target,
    Vector<T> Participant::* const member
  )
  {
    for (Participant& p : sParticipants) {
      Vector<T>& part = p.*member;
      target.insert(target.end(), part.begin(), part.end());
      part.clear();
    }
  }

  /// `Participate` on every participant's gray stack; `work` is the source's, see ForAll.
  template <class Source>
  void MarkRound(
    Collection& now,
    const std::size_t work,
    Source&& source
  )
  {
    Shared shared;
    const global_State* const g = now.g;
    while (shared.NextRound()) {
      ForAll(now, shared.Work(work), [&](Participant& p) {
        Participate(p, p.gray, shared, source, [g](Participant& self, const Bits bits) {
          Walk(g, self, bits);
        });
        p.counts.Flush();
      });
    }
  }

  // ---- step 1: what changed

  /// A list's edges in one piece; `flat` takes them when it lies in several.
  [[nodiscard]] std::span<const Bits> EdgesOf(
    const Ref list,
    Vector<Bits>& flat
  )
  {
    if (list <= kEmptyList) {
      return {};
    }
    const std::uint32_t* const words = ListAt(list);
    if (words[2] == kNoList) {
      return {words + kListHeader, words[1]};
    }
    flat.clear();
    EachEdge(list, [&flat](const Bits edge) {
      flat.push_back(edge);
    });
    return flat;
  }

  /// `owner`, which is marked, has the edges of `now` in place of those of `old`: only what differs is touched.
  void Exchange(
    Participant& p,
    const Ref old,
    const Ref now,
    const Bits owner
  )
  {
    const std::span<const Bits> before = EdgesOf(old, p.before);
    const std::span<const Bits> after = EdgesOf(now, p.after);
    p.leaving.clear();
    p.added.clear();
    const auto leaves = [&p, owner](const Bits edge) {
      p.counts.Add(edge, -1);
      Entry& entry = EntryOf(edge);
      if (LoadParent(entry) == owner) {
        StoreParent(entry, owner | kLeaving);
        p.leaving.push_back(edge);
      }
    };
    std::size_t a = 0;
    std::size_t b = 0;
    std::size_t aEnd = before.size();
    std::size_t bEnd = after.size();
    while (aEnd != 0u && bEnd != 0u && before[aEnd - 1u] == after[bEnd - 1u]) {
      --aEnd;
      --bEnd;
    }
    while (a < aEnd && b < bEnd) {
      if (before[a] == after[b]) {
        ++a;
        ++b;
      } else if (a + 1u < aEnd && before[a + 1u] == after[b]) {
        leaves(before[a++]);
      } else if (b + 1u < bEnd && before[a] == after[b + 1u]) {
        p.added.push_back(after[b++]);
      } else {
        leaves(before[a++]);
        p.added.push_back(after[b++]);
      }
    }
    for (; a < aEnd; ++a) {
      leaves(before[a]);
    }
    p.added.insert(
      p.added.end(), after.begin() + static_cast<std::ptrdiff_t>(b), after.begin() + static_cast<std::ptrdiff_t>(bEnd)
    );

    for (const Bits edge : p.added) {
      p.counts.Add(edge, 1);
      if (Entry& entry = EntryOf(edge); LoadParent(entry) == (owner | kLeaving)) {
        StoreParent(entry, owner);
      }
      if (!Marked(edge)) {
        p.named.push_back(Named{edge, owner});
      }
    }
    for (const Bits edge : p.leaving) {
      if (Entry& entry = EntryOf(edge); LoadParent(entry) == (owner | kLeaving)) {
        StoreParent(entry, kParentNone);
        p.lost.push_back(edge);
      }
    }
  }

  /// Reads a marked container again.
  void Reread(
    const global_State* const g,
    Participant& p,
    GCObject* const object,
    Ref& list
  )
  {
    const Bits bits = lua::PointerBits(object);
    const Ref old = list;
    ListWriter writer(p, object->gch.tt == LUA_TTHREAD ? bits | 1u : bits);
    ReadInto(g, p, object, [&](const Bits edge) {
      writer.Add(edge);
      if ((edge & kEdgeUpvalue) != 0u && !Marked(edge)) {
        p.named.push_back(Named{edge, bits}); // open at the last collection, perhaps closed since
      }
    });
    if (writer.TakeBackIfSame(old)) {
      return;
    }
    list = writer.Finish();
    Exchange(p, old, list, bits);
    DropList(old);
  }

  /// Whether a function, upvalue or prototype still has exactly the edges of its list.
  [[nodiscard]] bool SameEdges(
    Participant& p,
    GCObject* const object,
    Ref list
  )
  {
    std::uint32_t at = 0;
    bool same = list != kNoList;
    ReadOther(object, [&](const Bits edge) {
      while (list > kEmptyList && at == ListAt(list)[1]) {
        list = ListAt(list)[2];
        at = 0;
      }
      same = same && list > kEmptyList && ListAt(list)[kListHeader + at] == edge;
      ++at;
      if ((edge & kEdgeUpvalue) != 0u && !Marked(edge)) {
        p.named.push_back(Named{edge, lua::PointerBits(object)}); // see Reread
      }
    });
    if (!same) {
      return false;
    }
    return list <= kEmptyList || (at == ListAt(list)[1] && ListAt(list)[2] == kNoList);
  }

  /// A big table, read in ranges of slots by whoever has time; the last one to finish a range compares the lists.
  struct BigTable
  {
    struct SRange
    {
      Ref first = kNoList;
      Ref last = kNoList;
    };
    Bits table = 0;
    std::uint32_t mode = 0;
    Ref head = kEmptyList;
    Vector<SRange> ranges;
    std::atomic<std::size_t> next{0};
    std::atomic<std::size_t> left{0};
  };

  struct BigTables
  {
    std::mutex lock;
    std::deque<BigTable> tables;

    void Add(
      const global_State* const g,
      Participant& p,
      const Bits bits
    )
    {
      Table* const h = &ObjectOf(bits)->h;
      ListWriter list(p, bits);
      const std::uint32_t mode = ReadTableHead(g, p, h, [&list](const Bits edge) {
        list.Add(edge);
      });
      const std::lock_guard guard(lock);
      BigTable& big = tables.emplace_back();
      big.table = bits;
      big.mode = mode;
      big.head = list.Finish();
      big.ranges.resize(static_cast<std::size_t>((SlotCount(h) + kSlotsPerRange - 1) / kSlotsPerRange));
      big.left.store(big.ranges.size(), std::memory_order_relaxed);
    }

    /// Whoever adds a table also runs this afterwards, so none is left.
    void Run(
      Participant& p
    )
    {
      for (std::size_t at = 0;; ++at) {
        BigTable* big = nullptr;
        {
          const std::lock_guard guard(lock);
          if (at >= tables.size()) {
            return;
          }
          big = &tables[at];
        }
        for (;;) {
          const std::size_t index = big->next.fetch_add(1u, std::memory_order_relaxed);
          if (index >= big->ranges.size()) {
            break;
          }
          Table* const h = &ObjectOf(big->table)->h;
          const int begin = static_cast<int>(index) * kSlotsPerRange;
          ListWriter list(p, big->table);
          ReadSlots(p, h, big->mode, begin, std::min(begin + kSlotsPerRange, SlotCount(h)), [&list](const Bits edge) {
            list.Add(edge);
          });
          big->ranges[index].first = list.Finish(&big->ranges[index].last);
          if (big->left.fetch_sub(1u, std::memory_order_acq_rel) == 1u) {
            Join(p, *big);
          }
        }
      }
    }

    static void Join(
      Participant& p,
      const BigTable& big
    )
    {
      Ref first = big.head;
      Ref last = first; // the head's one edge fits one piece
      for (const BigTable::SRange& range : big.ranges) {
        if (range.first <= kEmptyList) {
          continue;
        }
        if (first <= kEmptyList) {
          first = range.first;
        } else {
          ListAt(last)[2] = range.first;
        }
        last = range.last;
      }
      Entry& entry = EntryOf(big.table);
      const Ref old = entry.list;
      Exchange(p, old, first, big.table);
      entry.list = first;
      DropList(old);
    }
  };

  void RereadWritten(
    const global_State* const g,
    Participant& p,
    BigTables& big,
    const Bits bits
  )
  {
    if (!Marked(bits)) {
      return; // the collection has taken it back already
    }
    GCObject* const object = ObjectOf(bits);
    if (object->gch.tt == LUA_TTABLE) {
      Table* const h = &object->h;
      if (TestBit(sMode, IndexOf(bits))) {
        std::uint32_t before = 0;
        for (const WeakTable& known : sModes) {
          before = known.table == bits ? known.mode : before;
        }
        p.modeChanged = p.modeChanged || ModeOf(g, h) != before;
      }
      if (SlotCount(h) > kBigTable) {
        big.Add(g, p, bits);
        return;
      }
    }
    Reread(g, p, object, EntryOf(bits).list);
  }

  // ---- the root state's LuaObjects

  [[nodiscard]] LuaState* RootStateOf(
    const global_State* const g
  ) noexcept
  {
    auto* const root = static_cast<LuaState*>(g->mainthread->stateUserData);
    return g->userGCFunction != nullptr && root != nullptr && root == root->m_rootState ? root : nullptr;
  }

  void LinkSentinel(
    LuaObject* const sentinel,
    LuaObject** const link
  ) noexcept
  {
    LuaObject* const next = *link;
    sentinel->m_next = next;
    sentinel->m_prev = link;
    *link = sentinel;
    next->m_prev = &sentinel->m_next;
  }

  void UnlinkSentinel(
    LuaObject* const sentinel
  ) noexcept
  {
    if (sentinel->m_state != nullptr) {
      *sentinel->m_prev = sentinel->m_next;
      sentinel->m_next->m_prev = sentinel->m_prev;
      sentinel->m_next = nullptr;
      sentinel->m_prev = nullptr;
      sentinel->m_state = nullptr;
    }
  }

  void DropSentinels() noexcept
  {
    for (LuaObject* const sentinel : sSentinels) {
      if (sentinel != nullptr) {
        UnlinkSentinel(sentinel);
      }
    }
  }

  /// The list of LuaObjects cut at the sentinels, walked in pieces.
  struct RootWalk
  {
    LuaState* root = nullptr;
    struct Piece
    {
      LuaObject* first = nullptr;
      const LuaObject* stop = nullptr;
      Vector<Bits> edges;
      Vector<LuaObject*> every; // each kNotedth node, to place the sentinels again
      std::size_t nodes = 0;
    };
    Vector<Piece> pieces;
    static constexpr std::size_t kNoted = 128u;

    void Plan(
      const global_State* const g
    )
    {
      root = RootStateOf(g);
      for (Piece& piece : pieces) {
        piece.edges.clear();
        piece.every.clear();
        piece.nodes = 0;
      }
      if (root == nullptr) {
        pieces.clear();
        return;
      }
      // The sentinels still in this list, in list order (sSentinels is kept so).
      Vector<LuaObject*> cuts;
      for (LuaObject* const sentinel : sSentinels) {
        if (sentinel != nullptr && sentinel->m_state == root) {
          cuts.push_back(sentinel);
        }
      }
      pieces.resize(cuts.size() + 1u);
      LuaObject* first = root->m_headObject.m_next;
      for (std::size_t index = 0; index < cuts.size(); ++index) {
        pieces[index].first = first;
        pieces[index].stop = cuts[index];
        first = cuts[index]->m_next;
      }
      pieces.back().first = first;
      pieces.back().stop = reinterpret_cast<const LuaObject*>(&root->m_tailObject);
    }

    void Run(
      const std::size_t index
    )
    {
      Piece& piece = pieces[index];
      for (LuaObject* node = piece.first; node != piece.stop; node = node->m_next) {
        __builtin_prefetch(node->m_next);
        if (const Bits edge = EdgeOf(node->m_object); edge != 0u) {
          piece.edges.push_back(edge);
        }
        if (++piece.nodes % kNoted == 0u) {
          piece.every.push_back(node);
        }
      }
    }

    /// Places the sentinels evenly again when the longest piece has grown to twice its share.
    void Balance()
    {
      if (root == nullptr) {
        return;
      }
      std::size_t total = 0;
      std::size_t longest = 0;
      std::size_t noted = 0;
      for (const Piece& piece : pieces) {
        total += piece.nodes;
        longest = std::max(longest, piece.nodes);
        noted += piece.every.size();
      }
      if (noted < 2u * kSentinels || longest * kSentinels < 2u * total) {
        return;
      }
      DropSentinels();
      std::size_t seen = 0;
      std::size_t placed = 0;
      for (const Piece& piece : pieces) {
        for (LuaObject* const node : piece.every) {
          ++seen;
          if (placed < kSentinels && seen * (kSentinels + 1u) >= noted * (placed + 1u)) {
            LuaObject*& sentinel = sSentinels[placed];
            if (sentinel == nullptr) {
              sentinel = new LuaObject(); // never deleted: a closing state still resets it
            }
            sentinel->m_state = root;
            LinkSentinel(sentinel, &node->m_next);
            ++placed;
          }
        }
      }
    }
  };
  [[clang::no_destroy]] RootWalk sRootWalk;

  // ---- the object lists as arrays

  /// A stretch of a list, newest first, read by one thread.
  struct ListPart
  {
    Vector<Bits> objects;
    bool ended = true;
  };

  /// The objects from `head` up to `stop`, from their links: a part from each of `starts`, which are on the way in this
  /// order. False: they are not, and the parts say nothing.
  [[nodiscard]] bool ReadLinks(
    const GcWorkerPoolInfo& pool,
    GCObject* const head,
    const std::vector<GCObject*>& starts,
    const GCObject* const stop,
    Vector<ListPart>& parts
  )
  {
    parts.clear();
    parts.resize(starts.size() + 1u);
    pool.ParallelFor(parts.size(), 1u, [&](const std::size_t begin, const std::size_t end) {
      for (std::size_t index = begin; index < end; ++index) {
        ListPart& part = parts[index];
        GCObject* object = index == 0u ? head : starts[index - 1u];
        const GCObject* const partEnd = index < starts.size() ? starts[index] : stop;
        for (; object != partEnd; object = object->gch.next) {
          if (object == nullptr || object == stop) {
            part.ended = false;
            break;
          }
          part.objects.push_back(lua::PointerBits(object));
        }
      }
    });
    return std::all_of(parts.begin(), parts.end(), [](const ListPart& part) {
      return part.ended;
    });
  }

  /// `list` from its links, whole (after the kept data became unknown); this collection asks every slot.
  void ReadList(
    const GcWorkerPoolInfo& pool,
    const global_State* const g,
    const sweep_boundaries::EList list,
    GCObject* const head
  )
  {
    Vector<ListPart> parts;
    if (!ReadLinks(pool, head, parallel_sweep::ListStarts(g, list), nullptr, parts)) { // another list's boundaries
      (void)ReadLinks(pool, head, {}, nullptr, parts);
    }
    std::size_t size = 0;
    for (const ListPart& part : parts) {
      size += part.objects.size();
    }
    KeptList& kept = sKept[list];
    kept.slots.resize(size);
    kept.going.assign(size / 64u + 1u, 0u);
    kept.byHeader.clear();
    kept.holes = 0;
    kept.asked = 0;
    Vector<std::size_t> ends; // one past the slot of each part's first object
    for (std::size_t at = size; const ListPart& part : parts) {
      ends.push_back(at);
      at -= part.objects.size();
    }
    pool.ParallelFor(parts.size(), 1u, [&](const std::size_t begin, const std::size_t end) {
      for (std::size_t index = begin; index < end; ++index) {
        std::size_t place = ends[index];
        for (const Bits bits : parts[index].objects) {
          --place;
          kept.slots[place] = bits;
          EntryOf(bits).place = static_cast<std::uint32_t>(place);
        }
      }
    });
  }

  void ReadStrings(
    const GcWorkerPoolInfo& pool,
    const global_State* const g
  )
  {
    constexpr std::size_t kBuckets = 4096u; // per part
    const std::size_t size = static_cast<std::size_t>(g->strt.size);
    Vector<Vector<Bits>> parts((size + kBuckets - 1u) / kBuckets);
    pool.ParallelFor(parts.size(), 1u, [&](const std::size_t begin, const std::size_t end) {
      for (std::size_t part = begin; part < end; ++part) {
        const std::size_t stop = std::min(size, (part + 1u) * kBuckets);
        for (std::size_t bucket = part * kBuckets; bucket < stop; ++bucket) {
          for (GCObject* object = g->strt.hash[bucket]; object != nullptr; object = object->gch.next) {
            parts[part].push_back(lua::PointerBits(object));
          }
        }
      }
    });
    sStringSuspects.clear();
    for (const Vector<Bits>& part : parts) {
      sStringSuspects.insert(sStringSuspects.end(), part.begin(), part.end());
    }
  }

  bool sLinkedElsewhere = false; // since the last collection, by another thread than the sim

  /// How many objects every thread together linked into a list since the last sweep; -1: nobody counted them.
  [[nodiscard]] std::size_t LinkedSinceSweep(
    const global_State* const g,
    const sweep_boundaries::EList list
  ) noexcept
  {
    const sweep_boundaries::HeapBoundaries* const b = sweep_boundaries::FindBoundaries(g);
    return b == nullptr ? static_cast<std::size_t>(-1)
                        : (b->linked[list].size() + 1u) * sweep_boundaries::kObjectsPerBoundary - b->countdown[list];
  }

  /// The objects linked into one list since the last collection, newest first.
  struct ListView
  {
    Vector<Bits> fresh;
    GCObject* head = nullptr;
    std::atomic<bool> broken{false};

    void Plan(
      const global_State* const g,
      const sweep_boundaries::EList list,
      GCObject* const listHead
    )
    {
      head = listHead;
      broken.store(false, std::memory_order_relaxed);
      lua::gc_log::Log& made = lua::gc_log::Current();
      bool elsewhere = made.g != g;
      if (list == sweep_boundaries::kListObjects) {
        link_log::Log& log = link_log::tLog;
        elsewhere = elsewhere || log.g != g || log.objects.size() != LinkedSinceSweep(g, list);
        fresh.resize(elsewhere ? 0u : log.objects.size());
        std::transform(log.objects.rbegin(), log.objects.rbegin() + fresh.size(), fresh.begin(), lua::PointerBits);
        log.objects.clear();
      } else {
        elsewhere = elsewhere || sLinkedElsewhere;
        std::vector<Bits>& linked = made.made[list];
        fresh.assign(linked.rbegin(), linked.rend());
        linked.clear();
      }
      const Bits first = !fresh.empty() ? fresh.front() : sKept[list].Top();
      broken.store(elsewhere || lua::PointerBits(head) != first, std::memory_order_relaxed);
      if (moho::lua_GcCheck && !elsewhere) {
        Check(0u, fresh.size(), sKept[list]);
        if (broken.load(std::memory_order_relaxed)) {
          scfa::Warnf("[GCCHECK] lua_GcUpdate: the log of new objects of list %d misses some", static_cast<int>(list));
        }
      }
    }

    /// lua_GcCheck: the links of fresh[begin, end), with which these and the array are the list.
    void Check(
      const std::size_t begin,
      const std::size_t end,
      const KeptList& kept
    ) noexcept
    {
      for (std::size_t index = begin; index < end; ++index) {
        if (index + 8u < end) {
          __builtin_prefetch(ObjectOf(fresh[index + 8u]));
        }
        const Bits next = index + 1u < fresh.size() ? fresh[index + 1u] : kept.Top();
        if (lua::PointerBits(ObjectOf(fresh[index])->gch.next) != next) {
          broken.store(true, std::memory_order_relaxed);
          return;
        }
      }
    }

    /// The log does not have them all (another thread linked something, or it was full): the new objects from the
    /// links.
    void Repair(
      const GcWorkerPoolInfo& pool,
      const global_State* const g,
      const sweep_boundaries::EList list
    )
    {
      if (!broken.load(std::memory_order_relaxed)) {
        return;
      }
      fresh.clear();
      const Bits top = sKept[list].Top();
      const GCObject* const stop = top != 0u ? ObjectOf(top) : nullptr;
      if (head == stop) {
        return;
      }
      ++sRereads;
      std::vector<GCObject*> starts;
      if (
        const sweep_boundaries::HeapBoundaries* const b = sweep_boundaries::FindBoundaries(g);
        b != nullptr && list == sweep_boundaries::kListObjects
      ) { // nothing leaves this list between two sweeps
        starts.assign(b->linked[list].rbegin(), b->linked[list].rend());
      }
      Vector<ListPart> parts;
      if (!ReadLinks(pool, head, starts, stop, parts) && !ReadLinks(pool, head, {}, stop, parts)) {
        throw std::logic_error("lua_GcUpdate: the survivors are not on their list");
      }
      for (const ListPart& part : parts) {
        fresh.insert(fresh.end(), part.objects.begin(), part.objects.end());
      }
    }
  };
  [[clang::no_destroy]] std::array<ListView, sweep_boundaries::kListCount> sViews;

  // ---- between two collections

  /// How much scratch memory the collections need. What a load or a full mark made large goes back when none of the
  /// next `kIdle` needs a quarter of it: soon enough to matter, and a second large one finds it still there.
  struct ScratchNeeds
  {
    static constexpr int kIdle = 8;

    std::size_t grownFor = 0; // objects of the largest collection since the last time
    std::size_t largest = 0;  // of those since the last that needed a quarter of it
    std::size_t pieces = 0;   // of gather memory, by this collection
    std::size_t mostPieces = 0;
    int idle = 0;
    bool giveBack = false; // for `Between`

    void NotePieces(
      const std::size_t used
    ) noexcept
    {
      pieces = std::max(pieces, used);
    }

    /// After a collection that dealt with so many objects.
    void Note(
      const std::size_t objects
    ) noexcept
    {
      const std::size_t used = std::exchange(pieces, 0u);
      if (used > sGatherWanted * kGatherPieces) {
        sGatherWanted = GatherBlocksFor(used);
      }
      if (objects * 4u >= grownFor) { // what a give-back that was cut off has left stays, too
        sGatherWanted = std::max(sGatherWanted, GatherBlocksFor(used));
        Restart(std::max(grownFor, objects));
        return;
      }
      largest = std::max(largest, objects);
      mostPieces = std::max(mostPieces, used);
      if (giveBack || ++idle == kIdle) {
        sGatherWanted = GatherBlocksFor(mostPieces);
        giveBack = true;
      }
    }

    /// Everything went back. Until then a collection is measured by the one the memory is from.
    void NoteGiven() noexcept
    {
      Restart(largest);
    }

    void Restart(
      const std::size_t objects
    ) noexcept
    {
      grownFor = objects;
      largest = mostPieces = 0;
      idle = 0;
      giveBack = false;
    }

    /// Half as much again, so that the next collections find enough.
    [[nodiscard]] static std::size_t GatherBlocksFor(
      const std::size_t pieces
    ) noexcept
    {
      return std::min(sGatherMemory.size(), (pieces + pieces / 2u) / kGatherPieces + 1u);
    }
  };
  ScratchNeeds sNeeds;

  /// How many of `sGatherMemory` are to stand ready now.
  [[nodiscard]] std::size_t GatherBlocks() noexcept
  {
    const std::size_t chunks = sChunksReady.load(std::memory_order_relaxed);
    return std::min(sGatherWanted, (chunks + kChunksPerGather - 1u) / kChunksPerGather);
  }

  /// One more block of gather memory; without `pages` they come with their first use. False: no room.
  [[nodiscard]] bool PlaceGather(
    const bool pages
  ) noexcept
  {
    const std::size_t at = sGatherReady.load(std::memory_order_relaxed);
    sGatherMemory[at] = TakeMemory<std::byte>(kGatherBlock);
    if (sGatherMemory[at] == nullptr) {
      return false;
    }
    if (pages) {
      MakePages(reinterpret_cast<std::uint64_t*>(sGatherMemory[at]), kGatherBlock / sizeof(std::uint64_t));
    }
    sGatherReady.store(at + 1u, std::memory_order_relaxed);
    return true;
  }

  /// Gives back the memory of vectors that use under a quarter of it, from the `at`-th on. False: none left.
  [[nodiscard]] bool GiveBackVectors(std::size_t& at);

  [[clang::no_destroy]] Participant sTidier; // the background job's writer

  /// The work of step 6 in pieces, each far below a millisecond. It reads no Lua object: only the side tables, which
  /// nothing else touches until a collection takes them. What isn't done by then may stay undone.
  class Between
  {
  public:
    void Begin() noexcept
    {
      BeginTidying();
      if (sUnknown.empty()) {
        sRecent.clear();
      } else {
        mStep = EStep::Recent;
      }
    }

    /// Only the memory of the lists and arrays.
    void BeginTidying() noexcept
    {
      mStep = EStep::Segments;
      mAt = 0;
    }

    [[nodiscard]] bool Done() const noexcept
    {
      return mStep == EStep::Done;
    }

    void RunPiece() noexcept
    {
      try {
        switch (mStep) {
        case EStep::Recent:
          NoteRecent();
          break;
        case EStep::Search:
          SearchSegment();
          break;
        case EStep::Segments:
          TidySegment();
          break;
        case EStep::Spare:
          MakeSpare();
          break;
        case EStep::Arrays:
          TidyArray();
          break;
        case EStep::Scratch:
          GiveBackScratch();
          break;
        case EStep::Done:
          break;
        }
      } catch (...) { // memory
        Invalidate();
        GiveUp();
      }
    }

    void RunAll() noexcept
    {
      while (!Done()) {
        RunPiece();
      }
    }

    /// `RunAll` for a collection's own thread, but for the memory to give back: that waits for the background thread.
    void RunTidying() noexcept
    {
      while (!Done() && mStep != EStep::Scratch) {
        RunPiece();
      }
      mStep = EStep::Done;
    }

    /// Ends the work where it is, with the side tables as a collection may find them.
    void GiveUp() noexcept
    {
      if (mStep == EStep::Recent || mStep == EStep::Search) {
        ForgetRecent();
      } else if (mStep == EStep::Arrays && mList < sKept.size() && mAt != mOut) {
        Vector<Bits>& slots = sKept[mList].slots; // what moved left as many holes behind it as it closed
        std::fill(
          slots.begin() + static_cast<std::ptrdiff_t>(mOut), slots.begin() + static_cast<std::ptrdiff_t>(mAt), 0u
        );
      }
      mStep = EStep::Done;
    }

  private:
    enum class EStep
    {
      Recent,
      Search,
      Segments,
      Spare,
      Arrays,
      Scratch,
      Done
    };

    static constexpr std::size_t kFilterBits = std::size_t{1} << 18; // 32 KB: most edges end here
    static constexpr std::size_t kPiece = std::size_t{1} << 14;      // objects or slots

    void NoteRecent()
    {
      if (mAt == 0) {
        mFilter.assign(kFilterBits / 64u, 0u);
        for (const Bits edge : sUnknown) {
          const std::size_t bit = IndexOf(edge) & (kFilterBits - 1u);
          mFilter[bit >> 6] |= std::uint64_t{1} << (bit & 63u);
        }
        mLeft = sUnknown.size();
      }
      const std::size_t end = std::min(sRecent.size(), mAt + kPiece);
      for (; mAt < end; ++mAt) {
        (void)SetBit(sNew, IndexOf(sRecent[mAt]));
      }
      if (mAt == sRecent.size()) {
        mStep = EStep::Search;
        mAt = 1;
      }
    }

    /// Gives the objects marked by count that one segment names a parent: a container of K, so one marked before them.
    void SearchSegment()
    {
      if (mAt < sSegmentCount && mLeft != 0u) {
        const std::uint32_t* words = sSegments[mAt]->words;
        const std::uint32_t* const stop = words + sSegments[mAt]->used;
        ++mAt;
        while (words < stop) {
          const Bits owner = words[0] & kAddress;
          const std::uint32_t* const list = words + kListHeader;
          const std::uint32_t* const end = list + words[1];
          words = end;
          if (owner == 0u) {
            continue;
          }
          for (const std::uint32_t* edge = list; edge < end; ++edge) {
            const std::size_t bit = IndexOf(*edge) & (kFilterBits - 1u);
            if ((mFilter[bit >> 6] >> (bit & 63u) & 1u) == 0u) [[likely]] {
              continue;
            }
            if (
              Entry& entry = EntryOf(*edge); entry.parent == kParentUnknown &&
              (owner == sMainBits || (Marked(owner) && !TestBit(sNew, IndexOf(owner))))
            ) {
              entry.parent = owner;
              --mLeft;
            }
          }
        }
        return;
      }
      ForgetRecent();
      BeginTidying();
    }

    void ForgetRecent() noexcept
    {
      std::memset(sNew, 0, sWordsUsed * sizeof(std::uint64_t));
      sRecent.clear();
    }

    /// Empties the next segment that is mostly dropped lists.
    void TidySegment()
    {
      if (mAt == 0) {
        mAt = 1;
        mCount = sSegmentCount;
      }
      for (; mAt < mCount; ++mAt) {
        Segment& segment = *sSegments[mAt];
        const std::uint32_t dropped = segment.dropped.load(std::memory_order_relaxed);
        if (segment.open || segment.used == 0u || dropped * 2u <= segment.used) {
          continue;
        }
        for (std::uint32_t at = 0; at < segment.used;) {
          const std::uint32_t* const words = segment.words + at;
          at += static_cast<std::uint32_t>(kListHeader) + words[1];
          if (words[0] == 0u) {
            continue;
          }
          const Bits owner = words[0] & kAddress;
          Ref& list = owner == sMainBits ? sMainList : EntryOf(owner).list;
          const Ref old = list;
          ListWriter copy(sTidier, words[0]);
          EachEdge(old, [&copy](const Bits edge) {
            copy.Add(edge);
          });
          if (
            moho::gLuaGcUpdateTidyFails.load(std::memory_order_relaxed) > 0 &&
            moho::gLuaGcUpdateTidyFails.fetch_sub(1, std::memory_order_relaxed) == 1
          ) {
            throw std::bad_alloc();
          }
          list = copy.Finish();
          DropList(old); // with all its pieces, this one among them
        }
        segment.used = 0;
        segment.dropped.store(0u, std::memory_order_relaxed);
        sFreeSegments.push_back(static_cast<std::uint32_t>(mAt++));
        return;
      }
      mStep = EStep::Spare;
    }

    void MakeSpare()
    {
      if (sFreeSegments.size() < kSpareSegments && sSegmentCount < SegmentLimit()) {
        AddFreeSegment();
        return;
      }
      if (sGatherReady.load(std::memory_order_relaxed) < GatherBlocks() && PlaceGather(true)) {
        return;
      }
      mStep = EStep::Arrays;
      mList = 0;
      mAt = mOut = 0;
    }

    /// Closes the holes of an array when they are a quarter of it, and leaves room for what comes.
    void TidyArray()
    {
      KeptList& kept = sKept[mList];
      Vector<Bits>& slots = kept.slots;
      if (mAt != 0u || (kept.holes > 4096u && kept.holes * 4u > slots.size())) {
        const std::size_t end = std::min(slots.size(), mAt + kPiece);
        for (; mAt < end; ++mAt) {
          if (const Bits bits = slots[mAt]; bits != 0u) {
            slots[mOut] = bits;
            EntryOf(bits).place = static_cast<std::uint32_t>(mOut);
            ++mOut;
          }
        }
        if (mAt != slots.size()) {
          return;
        }
        slots.resize(mOut);
        kept.holes = 0;
        mAt = mOut; // for `GiveUp`, should the memory below run out
      }
      if (slots.capacity() < slots.size() + slots.size() / 4u) {
        const std::size_t size = slots.size();
        slots.resize(size + size / 2u); // written, so that the pages are there, not only reserved
        slots.resize(size);
        const std::size_t going = kept.going.size();
        kept.going.resize(slots.capacity() / 64u + 1u);
        kept.going.resize(going);
      }
      mAt = mOut = 0;
      if (++mList == sKept.size()) {
        mStep = sNeeds.giveBack ? EStep::Scratch : EStep::Done;
      }
    }

    /// Gives back what only far larger collections used, one block per piece.
    void GiveBackScratch()
    {
      if (const int hold = moho::gLuaGcUpdateHoldGiveBackUs.load(std::memory_order_relaxed); hold > 0) {
        std::this_thread::sleep_for(std::chrono::microseconds(hold));
      }
      if (const std::size_t ready = sGatherReady.load(std::memory_order_relaxed); ready > sGatherWanted) {
        sGatherReady.store(ready - 1u, std::memory_order_relaxed);
        GiveBack(sGatherMemory[ready - 1u], kGatherBlock);
        return;
      }
      if (GiveBackVectors(mAt)) {
        return;
      }
      sNeeds.NoteGiven();
      ++sGiveBacks;
      mStep = EStep::Done;
    }

    EStep mStep = EStep::Done;
    std::size_t mAt = 0; // the step's next object, segment or slot
    std::size_t mCount = 0;
    std::size_t mLeft = 0; // objects without a parent
    std::size_t mList = 0;
    std::size_t mOut = 0;
    Vector<std::uint64_t> mFilter;
  };
  [[clang::no_destroy]] Between sBetween;

  constexpr std::size_t kChunksAhead = 2u; // 16 MB of heap
  constexpr std::size_t kChunkBytes = kChunkEntries * sizeof(Entry);
  std::size_t sPagesTouched = 0; // of the chunk after the ready ones

  /// Room for the side tables of one more chunk. False: none left.
  [[nodiscard]] bool PlaceChunk() noexcept
  {
    const std::size_t chunk = sChunksReady.load(std::memory_order_relaxed);
    if (chunk >= sEntries.size() || (chunk + 1u) * kChunkBytes > MaxSideBytes()) {
      return false;
    }
    if (sEntries[chunk] == nullptr) {
      sEntries[chunk] = TakeMemory<Entry>(kChunkBytes);
    }
    return sEntries[chunk] != nullptr;
  }

  void FinishChunk() noexcept
  {
    sPagesTouched = 0;
    sChunksReady.fetch_add(1u, std::memory_order_relaxed);
  }

  /// Puts the next pages of the side tables ahead of the heap in memory. False: none left.
  [[nodiscard]] bool TouchAhead() noexcept
  {
    constexpr std::size_t kPage = 4096u;
    constexpr std::size_t kPagesPerPiece = 64u;
    constexpr std::size_t kEntryPages = kChunkBytes / kPage;
    if (!PlaceChunk()) {
      return false;
    }
    const std::size_t chunk = sChunksReady.load(std::memory_order_relaxed);
    if (const std::size_t pages = std::min(kEntryPages - sPagesTouched, kPagesPerPiece); pages != 0u) {
      auto* const words = reinterpret_cast<std::uint32_t*>(sEntries[chunk]);
      MakePages(words + sPagesTouched * (kPage / sizeof(*words)), pages * (kPage / sizeof(*words)));
      sPagesTouched += pages;
      return true;
    }
    if (sSegmentCount <= (chunk + 1u) * kSegmentsPerChunk && sSegmentCount < SegmentLimit()) {
      try {
        AddFreeSegment();
      } catch (const std::bad_alloc&) {
        return false;
      }
      return true;
    }
    constexpr std::size_t kWords = kChunkEntries / 64u;
    for (std::uint64_t* const words : {sMarks, sWritten, sMode, sNew}) {
      MakePages(words + chunk * kWords, kWords);
    }
    if (chunk == 0u) {
      MakePages(sWrittenList, kWrittenReady);
    }
    FinishChunk();
    if (sGatherReady.load(std::memory_order_relaxed) < GatherBlocks()) {
      (void)PlaceGather(true);
    }
    return true;
  }

  void NoteGrowth(std::size_t committedBytes) noexcept;

  void ReleasePiece() noexcept;

  /// The thread between two collections: the work each one leaves, the side tables for a heap that grows, so that no
  /// collection waits for thousands of page faults, and their release. A collection waits only for the piece this
  /// thread is in. Nobody ends the thread: with no heap to follow it sleeps, until the next game or the program's end.
  class Background
  {
  public:
    /// After a collection: the thread goes on with the work it leaves (`work`), or only with the side tables ahead of
    /// the heap.
    void Start(
      const bool work
    )
    {
      if (work) {
        sBetween.Begin();
      }
      if (!mThread.joinable()) {
        // The placement comes from here, so that the thread builds no static object (see CSimWorkerPool::Impl::Start).
        using moho::EThreadRole;
        const moho::SThreadPlacement placement = moho::PlacementFor(EThreadRole::SimCollector);
        try {
          mThread = std::thread([this, placement] {
            Main(placement);
          });
        } catch (const std::system_error&) {
          sBetween.RunAll();
        }
      }
      const bool started = mThread.joinable();
      Rest(started);
      if (started) {
        lua::gArenaGrown.store(&NoteGrowth, std::memory_order_release);
      }
    }

    /// After a collection that left nothing new here.
    void Rest() noexcept
    {
      Rest(mThread.joinable());
    }

    /// After a collection that has no use for the memory, nor will the next ones.
    void RestWithoutHeap() noexcept
    {
      {
        const std::lock_guard lock(mMutex);
        DropHeap();
      }
      Rest();
    }

    /// Any thread: `g` closes. A collection of another heap that runs meanwhile may have taken the memory over.
    void Release(
      const global_State* const g
    ) noexcept
    {
      {
        const std::lock_guard lock(mMutex);
        if (sHeap.load(std::memory_order_relaxed) != g) {
          return;
        }
        DropHeap();
        ReleaseWithoutThread();
      }
      mWake.notify_all();
    }

    /// From here to `Start` or `Rest` the thread stands still. Returns whether its work was done; else the caller goes
    /// on with it or gives it up.
    [[nodiscard]] bool Take()
    {
      mHurry.store(true, std::memory_order_relaxed);
      std::unique_lock lock(mMutex);
      mDone.wait(lock, [this] {
        return !mBusy;
      });
      mState = EState::Taken;
      mHurry.store(false, std::memory_order_relaxed);
      return sBetween.Done();
    }

    /// `Take` for a collection. Parents that weren't looked for cost it some work, nothing else; the lists' memory is
    /// tidied here when the thread has had no time for it several collections in a row.
    void TakeForCollection()
    {
      constexpr int kMostMissed = 4;
      if (Take()) {
        mMissed = 0;
        return;
      }
      sBetween.GiveUp();
      if (++mMissed == kMostMissed) {
        mMissed = 0;
        sBetween.BeginTidying();
        sBetween.RunTidying();
      }
    }

    void Grow()
    {
      {
        const std::lock_guard lock(mMutex); // or the thread could miss it on its way to sleep
      }
      mWake.notify_all();
    }

  private:
    enum class EState
    {
      Runs,
      Taken // by a collection
    };

    void Rest(
      const bool started
    ) noexcept
    {
      {
        const std::lock_guard lock(mMutex);
        mStarted = started;
        mState = EState::Runs;
        ReleaseWithoutThread();
      }
      mWake.notify_all();
    }

    // The next four: the caller holds the lock.

    void DropHeap() noexcept
    {
      Invalidate();
      sFollows.store(false, std::memory_order_relaxed);
      sChunksWanted.store(0u, std::memory_order_relaxed);
      sHeap.store(nullptr, std::memory_order_relaxed);
    }

    [[nodiscard]] bool HasMemoryToRelease() const noexcept
    {
      return mState == EState::Runs && sHeap.load(std::memory_order_relaxed) == nullptr &&
        sMemory.load(std::memory_order_relaxed) != 0u;
    }

    void ReleaseWithoutThread() noexcept
    {
      while (!mStarted && HasMemoryToRelease()) {
        ReleasePiece();
      }
    }

    [[nodiscard]] bool HasWork() const noexcept
    {
      if (mState != EState::Runs || mHurry.load(std::memory_order_relaxed)) {
        return false;
      }
      if (sHeap.load(std::memory_order_relaxed) == nullptr) {
        return HasMemoryToRelease();
      }
      return !sBetween.Done() ||
        sChunksReady.load(std::memory_order_relaxed) < sChunksWanted.load(std::memory_order_relaxed);
    }

    void Main(
      const moho::SThreadPlacement placement
    )
    {
      scfa::SetThreadName(0xFFFFFFFFu, "SimGcBetween");
      moho::PlaceCurrentThread(placement);
      std::unique_lock lock(mMutex);
      for (;;) {
        mWake.wait(lock, [this] {
          return HasWork();
        });
        if (const int hold = moho::gLuaGcUpdateHoldUs.load(std::memory_order_relaxed); hold > 0) { // it gets no core
          lock.unlock();
          std::this_thread::sleep_for(std::chrono::microseconds(hold));
          lock.lock();
          if (!HasWork()) {
            continue;
          }
        }
        mBusy = true;
        const bool release = HasMemoryToRelease();
        lock.unlock();
        if (release) {
          ReleasePiece();
        } else if (!sBetween.Done()) {
          sBetween.RunPiece();
        } else if (!TouchAhead()) {
          sChunksWanted.store(0u, std::memory_order_relaxed);
        }
        lock.lock();
        mBusy = false;
        if (mHurry.load(std::memory_order_relaxed)) {
          mDone.notify_all();
        }
      }
    }

    std::mutex mMutex;
    std::condition_variable mWake;
    std::condition_variable mDone;
    std::atomic<bool> mHurry{false}; // a collection waits
    bool mBusy = false;              // with a piece
    bool mStarted = false;
    int mMissed = 0; // collections in a row that found the work undone
    EState mState = EState::Runs;
    std::thread mThread;
  };
  [[clang::no_destroy]] Background sBackground;

  /// The new objects are no longer noted.
  void DropLog() noexcept
  {
    lua::gc_log::Log& made = lua::gc_log::Current();
    if (link_log::tLog.g == made.g) {
      link_log::tLog = link_log::Log();
    }
    made = lua::gc_log::Log();
    lua::gc_log::gHeap.store(nullptr, std::memory_order_relaxed);
    lua::gc_log::gLog.store(nullptr, std::memory_order_relaxed);
  }

  /// `g` closes: the memory of what was kept about it goes. Its marks stay behind, and what comes to those addresses
  /// next must not be taken for its objects.
  void Forget(
    const global_State* const g
  ) noexcept
  {
    if (lua::gc_log::Current().g == g) {
      DropLog();
    }
    if (sHeap.load(std::memory_order_relaxed) == g) {
      sBackground.Release(g);
    }
  }

  /// `lua::gArenaGrown`
  void NoteGrowth(
    const std::size_t committedBytes
  ) noexcept
  {
    const std::size_t chunks =
      std::min(sEntries.size(), (committedBytes >> (kIndexShift + kChunkShift)) + 1u + kChunksAhead);
    if (chunks > sChunksWanted.load(std::memory_order_relaxed) && sFollows.load(std::memory_order_relaxed)) {
      sChunksWanted.store(chunks, std::memory_order_relaxed);
      sBackground.Grow();
    }
  }

  // ---- one collection

  /// The tables that no hook uses.
  void GiveBackTables() noexcept
  {
    GiveBack(sMode, kRangeBits / 8u);
    GiveBack(sNew, kRangeBits / 8u);
  }

  [[nodiscard]] bool AllocateTables()
  {
    if (sNew != nullptr) {
      return true;
    }
    // Given back never, so not counted as memory of the heap: a hook on another thread may be using them.
    if (sMarks == nullptr) {
      sMarks = static_cast<std::uint64_t*>(lua::LargeBufferAllocate(kRangeBits / 8u));
    }
    if (sWritten == nullptr) {
      sWritten = static_cast<std::uint64_t*>(lua::LargeBufferAllocate(kRangeBits / 8u));
    }
    if (sWrittenList == nullptr) {
      sWrittenList = static_cast<Bits*>(lua::LargeBufferAllocate(kMaxWritten * sizeof(Bits)));
    }
    sMode = TakeMemory<std::uint64_t>(kRangeBits / 8u);
    sNew = TakeMemory<std::uint64_t>(kRangeBits / 8u);
    if (sMarks == nullptr || sWritten == nullptr || sMode == nullptr || sNew == nullptr || sWrittenList == nullptr) {
      GiveBackTables();
      return false;
    }
    return true;
  }

  /// The side tables over the range as far as it is used now. False when memory is short, or they would take too much.
  [[nodiscard]] bool CoverRange()
  {
    std::uintptr_t base = 0;
    std::size_t bytes = 0;
    lua::ArenaUsedRange(base, bytes);
    if (const Bits bits = lua::PointerBits(reinterpret_cast<const void*>(base)); sBase != bits) {
      sBase = bits; // once: the hooks read it on any thread
    }
    const std::size_t used = (bytes + (std::size_t{1} << kIndexShift) - 1u) >> kIndexShift;
    if (used > kRangeBits || used * sizeof(Entry) + sSegmentCount * kSegmentBytes > MaxSideBytes()) {
      return false;
    }
    sChunksUsed = (used + kChunkEntries - 1u) >> kChunkShift;
    while (sChunksReady.load(std::memory_order_relaxed) < sChunksUsed) {
      if (!PlaceChunk()) { // its pages come with their first use
        return false;
      }
      FinishChunk();
    }
    while (sGatherReady.load(std::memory_order_relaxed) < GatherBlocks() && PlaceGather(false)) {}
    sWordsUsed = std::max(sWordsUsed, (used + 63u) / 64u);
    return true;
  }

  // ---- what the sweep keeps beside the lists

  /// What goes from one stretch of a list, in list order.
  struct SweepPart
  {
    Vector<Bits> dead; // unless it is freed at once
    // What freeing coroutines leaves to the sim's thread: upvalues to link, and the wrappers `coroutine.resume` made.
    Vector<Bits> closed;
    Vector<LuaPlus::LuaState*> wrappers;
    std::size_t live = 0;
    lu_mem refund = 0; // of `nblocks`, for what was freed
  };
  [[clang::no_destroy]] Vector<SweepPart> sSweepParts;
  [[clang::no_destroy]] Vector<lua::ArenaFreeList> sGathered; // by part
  std::atomic<std::size_t> sGatherNext{0};                    // the next free piece of `sGatherMemory`
  [[clang::no_destroy]] std::mutex sGatherLock;
  [[clang::no_destroy]] Vector<std::unique_ptr<std::byte[]>> sGatherMore; // beyond it: blocks far smaller than usual
  Bits* sStays = nullptr;                                                 // each part's survivors at the part's start
  std::size_t sStaysSize = 0;

  /// Calls `visit` with every vector that a large collection makes large and a small one needs little of.
  template <class Visit>
  void EachScratch(
    Visit&& visit
  )
  {
    const auto each = [&visit](auto&... vectors) {
      (visit(vectors), ...);
    };
    const auto participant = [&](Participant& p) {
      each(p.gray, p.lost, p.undecided, p.named, p.rescued, p.unknown, p.recent, p.objectChildren, p.staticChildren);
      each(p.held, p.functions, p.weakWritten, p.shrink, p.strings, p.byHeader, p.weak, p.weakKept, p.weakKeys);
      each(p.weakLater, p.modes, p.removed, p.removedKept, p.dying, p.leaving, p.added, p.before, p.after);
      for (Vector<Bits>& suspects : p.suspects) {
        visit(suspects);
      }
    };
    for (Participant& p : sParticipants) {
      participant(p);
    }
    participant(sTidier);
    for (ListView& view : sViews) {
      visit(view.fresh);
    }
    for (Vector<Bits>& suspects : sSuspects) {
      visit(suspects);
    }
    for (SweepPart& part : sSweepParts) {
      each(part.dead, part.closed, part.wrappers);
    }
    for (RootWalk::Piece& piece : sRootWalk.pieces) {
      each(piece.edges, piece.every);
    }
    // Not `sAside`: the sim's thread reads it (`AskAhead`) while this one gives the others back.
    each(sUndecided, sUnknown, sRecent, sFunctions, sObjectChildren, sStaticChildren, sKeptOfDropped, sHeld);
    each(sWeak, sModes, sRemoved, sStringsByHeader, sStringSuspects, sPool);
  }

  [[nodiscard]] bool GiveBackVectors(
    std::size_t& at
  )
  {
    constexpr std::size_t kSmall = std::size_t{1} << 12;
    constexpr std::size_t kPiece = std::size_t{1} << 19;
    // What the first ones hold means nothing between two collections.
    if (sStays != nullptr) {
      GiveBack(sStays, std::exchange(sStaysSize, 0u) * sizeof(Bits));
      return true;
    }
    std::size_t given = 0;
    if (sSweepParts.capacity() != 0u) {
      for (; !sSweepParts.empty() && given < kPiece; sSweepParts.pop_back()) {
        given += sSweepParts.back().dead.capacity() * sizeof(Bits);
      }
      if (sSweepParts.empty()) {
        sSweepParts = Vector<SweepPart>();
        sGathered = Vector<lua::ArenaFreeList>();
      }
      return true;
    }
    std::size_t index = 0;
    EachScratch([&](auto& vector) {
      const std::size_t bytes = vector.capacity() * sizeof(vector[0]);
      if (index++ >= at && given < kPiece && bytes > kSmall && vector.size() * 4u < vector.capacity()) {
        vector.shrink_to_fit();
        at = index;
        given += bytes;
      }
    });
    return given != 0u;
  }

  /// What `Between` gives back when it was idle for long.
  [[nodiscard]] std::size_t ScratchBytes() noexcept
  {
    return sVectorBytes.load(std::memory_order_relaxed) + sGatherReady.load(std::memory_order_relaxed) * kGatherBlock;
  }

  /// Gives back some of the memory beside the heap, the last of it when `sMemory` is 0.
  void ReleasePiece() noexcept
  {
    constexpr int kSegmentsPerPiece = 32;
    sBetween.GiveUp();
    sFreeSegments.clear();
    for (std::size_t chunk = sEntries.size(); chunk-- > 0u;) {
      if (sEntries[chunk] != nullptr) {
        GiveBack(sEntries[chunk], kChunkBytes);
        sChunksReady.store(std::min(sChunksReady.load(std::memory_order_relaxed), chunk), std::memory_order_relaxed);
        sChunksWritten = std::min(sChunksWritten, chunk);
        sPagesTouched = 0;
        return;
      }
    }
    if (const std::size_t ready = sGatherReady.load(std::memory_order_relaxed); ready != 0u) {
      sGatherReady.store(ready - 1u, std::memory_order_relaxed);
      GiveBack(sGatherMemory[ready - 1u], kGatherBlock);
      return;
    }
    sGatherWanted = sGatherMemory.size();
    sNeeds = {};
    if (sStays != nullptr) {
      GiveBack(sStays, std::exchange(sStaysSize, 0u) * sizeof(Bits));
      return;
    }
    for (int count = 0; sSegmentCount > 1u; ++count) {
      if (count == kSegmentsPerPiece) {
        return;
      }
      Segment*& segment = sSegments[--sSegmentCount];
      GiveBack(segment->words, kSegmentBytes);
      delete segment;
      segment = nullptr;
    }
    const auto empty = [](auto&... kept) {
      ((kept = std::remove_reference_t<decltype(kept)>()), ...); // `= {}` would keep a vector's memory
    };
    empty(sFreeSegments, sParticipants, sTidier, sKept, sStringsByHeader, sStringSuspects, sSuspects, sUndecided);
    empty(sUnknown, sRecent, sFunctions, sObjectChildren, sStaticChildren, sAside, sHeld, sWeak, sModes, sRemoved);
    empty(sPool, sRootWalk, sSweepParts, sGathered, sGatherMore);
    for (ListView& view : sViews) {
      empty(view.fresh);
    }
    GiveBackTables();
  }

  // A mark found no room for its lists, or the side tables would take too much. A try can cost a full mark, so the next
  // one waits until the heap is a quarter smaller, or the lists may take more.
  lu_mem sNoRoomFrom = 0; // `nblocks` from which on none is made; 0: there was room
  std::size_t sNoRoomLimit = 0;

  [[nodiscard]] bool HasRoom(
    const global_State* const g
  ) noexcept
  {
    return sNoRoomFrom == 0u || g->nblocks < sNoRoomFrom || moho::gLuaGcUpdateListSegments > sNoRoomLimit;
  }

  void NoteNoRoom(
    const global_State* const g
  ) noexcept
  {
    sNoRoomFrom = g->nblocks - g->nblocks / 4u;
    sNoRoomLimit = moho::gLuaGcUpdateListSegments;
  }

  /// Everything unknown: empty marks and lists, the arrays read from the heap's own lists.
  void Reset(
    Collection& now,
    const char* const reason
  )
  {
    global_State* const g = now.g;
    now.full = reason;
    ++sFullMarks;
    now.pool.ParallelFor(sChunksWritten, 1u, [](const std::size_t begin, const std::size_t end) {
      for (std::size_t chunk = begin; chunk < end; ++chunk) {
        std::memset(sEntries[chunk], 0, kChunkBytes);
      }
    });
    sChunksWritten = sChunksUsed;
    for (std::uint64_t* const words : {sMode, sNew}) {
      std::memset(words, 0, sWordsUsed * sizeof(std::uint64_t));
    }
    // Another heap's hook may be at its own objects' bits, and set one of them when these marks were that heap's: the
    // count goes first, so that a bit set after its word was cleared has its place in the list, and is taken back.
    sWrittenCount.store(0u, std::memory_order_seq_cst);
    for (std::uint64_t* const words : {sMarks, sWritten}) {
      for (std::size_t word = 0; word < sWordsUsed; ++word) {
        std::atomic_ref<std::uint64_t>(words[word]).store(0u, std::memory_order_relaxed);
      }
    }
    sFreeSegments.clear();
    for (std::uint32_t index = sSegmentCount; index-- > 1u;) {
      sSegments[index]->open = false;
      sSegments[index]->used = 0;
      sSegments[index]->dropped.store(0u, std::memory_order_relaxed);
      sFreeSegments.push_back(index);
    }
    for (Participant& p : sParticipants) {
      p = Participant{};
    }
    sTidier = Participant{};
    sUndecided.clear();
    sUnknown.clear();
    sRecent.clear();
    sFunctions.clear();
    sObjectChildren.clear();
    sStaticChildren.clear();
    sHeld.clear();
    sWeak.clear();
    sModes.clear();
    sRemoved.clear();
    sStringsByHeader.clear();
    for (Vector<Bits>& suspects : sSuspects) {
      suspects.clear();
    }
    sMainList = kNoList;
    sDefaultMetatables[0] = DefaultTableMetatable(g);
    sDefaultMetatables[1] = DefaultUserdataMetatable(g);

    lua::gc_log::Log& made = lua::gc_log::Current();
    for (std::vector<Bits>& linked : made.made) {
      linked.clear();
    }
    link_log::tLog.objects.clear();
    made.g = g;
    lua::gc_log::gHeap.store(g, std::memory_order_relaxed);
    lua::gc_log::gLog.store(&made, std::memory_order_relaxed);
    sLinkedElsewhere = false;
    ReadList(now.pool, g, sweep_boundaries::kListUserdata, g->rootudata);
    ReadList(now.pool, g, sweep_boundaries::kListThreads, g->rootgc1);
    ReadList(now.pool, g, sweep_boundaries::kListObjects, g->rootgc);
    sStringCount = static_cast<std::size_t>(-1); // asks for all of them
  }

  template <class Visit>
  void EachStaticRoot(
    const Collection& now,
    Visit&& visit
  )
  {
    const auto value = [&visit](const TObject& slot) {
      if (const Bits edge = EdgeOf(slot); edge != 0u) {
        visit(edge);
      }
    };
    const global_State* const g = now.g;
    value(g->_defaultmeta);
    for (const TObject& slot : g->_defaultmetatypes) {
      value(slot);
    }
    value(g->_registry);
    if (now.state != g->mainthread) {
      visit(lua::PointerBits(now.state));
    }
  }

  /// Steps 1 and 2. False: a metatable's `__mode` changed, so this collection has to start over in full.
  [[nodiscard]] bool TakeBack(
    Collection& now
  )
  {
    global_State* const g = now.g;
    now.written = sWrittenCount.load(std::memory_order_relaxed);
    for (KeptList& kept : sKept) {
      kept.asked = kept.slots.size();
    }
    sRootWalk.Plan(g);

    // The fixed roots.
    EachStaticRoot(now, [](const Bits edge) {
      if (Entry& entry = EntryOf(edge); entry.parent == kParentStatic) {
        entry.parent = kParentStatic | kSeen;
      }
    });
    std::erase_if(sStaticChildren, [](const Bits child) {
      Entry& entry = EntryOf(child);
      if (entry.parent == (kParentStatic | kSeen)) {
        entry.parent = kParentStatic;
        return false;
      }
      if (entry.parent == kParentStatic) {
        entry.parent = kParentNone;
        sParticipants[0].lost.push_back(child);
      }
      return true;
    });

    const Vector<Bits>& threads = sKept[sweep_boundaries::kListThreads].slots;
    Counter written{now.written, 16u, {}};
    Counter functions{sFunctions.size(), 64u, {}};
    Counter threadNext{threads.size() + 1u, 8u, {}};
    Counter pieces{sRootWalk.pieces.size(), 1u, {}};
    Counter held{sHeld.size(), 1024u, {}};
    Counter unknown{sUnknown.size(), 1024u, {}};
    BigTables big;
    const std::size_t work =
      now.written * 4u + sFunctions.size() + threads.size() * 8u + sObjectChildren.size() + sHeld.size();
    ForAll(now, work, [&](Participant& p) {
      // The long pieces of work first, so that no thread is left with one at the end.
      pieces.Run([](const std::size_t index) {
        sRootWalk.Run(index);
        for (const Bits edge : sRootWalk.pieces[index].edges) {
          if (Entry& entry = EntryOf(edge); LoadParent(entry) == kParentObject) {
            StoreParent(entry, kParentObject | kSeen);
          }
        }
      });
      threadNext.Run([&](const std::size_t index) {
        if (index == threads.size()) {
          Reread(g, p, valtogco(g->mainthread), sMainList);
          ClearThreadTail(p, g->mainthread);
        } else if (threads[index] != 0u && Marked(threads[index])) {
          Reread(g, p, ObjectOf(threads[index]), EntryOf(threads[index]).list);
          ClearThreadTail(p, &ObjectOf(threads[index])->th);
        }
      });
      written.Run([&](const std::size_t index) {
        if (index + 4u < now.written) {
          __builtin_prefetch(ObjectOf(sWrittenList[index + 4u]));
        }
        RereadWritten(g, p, big, sWrittenList[index]);
      });
      big.Run(p);
      functions.Run([&](const std::size_t index) {
        if (index + 8u < sFunctions.size()) {
          __builtin_prefetch(ObjectOf(sFunctions[index + 8u]));
        }
        GCObject* const object = ObjectOf(sFunctions[index]);
        if (Ref& list = EntryOf(sFunctions[index]).list; !SameEdges(p, object, list)) {
          Reread(g, p, object, list);
        }
      });
      const auto orphan = [&p](const Bits edge, const Bits parent) {
        if (Entry& entry = EntryOf(edge); LoadParent(entry) == parent) {
          StoreParent(entry, kParentNone);
          p.lost.push_back(edge);
        }
      };
      held.Run([&](const std::size_t index) {
        orphan(sHeld[index], kParentHeld);
      });
      unknown.Run([&](const std::size_t index) {
        orphan(sUnknown[index], kParentUnknown); // the search found none
      });
      big.Run(p);
      p.counts.Flush();
    });
    sHeld.clear();
    sUnknown.clear();
    now.Lap("reread");
    for (const Participant& p : sParticipants) {
      if (p.modeChanged) {
        return false;
      }
    }

    // Step 2: a child without a parent takes the mark from all below it.
    Counter objectChildren{sObjectChildren.size(), 1024u, {}};
    Shared shared;
    shared.Fill(&Participant::lost);
    const std::size_t below = sObjectChildren.size() + shared.pool.size() * 8u;
    while (shared.NextRound()) {
      ForAll(now, shared.Work(below), [&](Participant& p) {
        objectChildren.Run([&](const std::size_t index) {
          Entry& entry = EntryOf(sObjectChildren[index]);
          const Bits parent = LoadParent(entry);
          if (parent == (kParentObject | kSeen)) {
            StoreParent(entry, kParentObject);
            p.objectChildren.push_back(sObjectChildren[index]);
          } else if (parent == kParentObject) {
            StoreParent(entry, kParentNone);
            p.lost.push_back(sObjectChildren[index]);
          }
        });
        Participate(p, p.lost, shared, [](Participant&) {
          return false;
        }, [](Participant& self, const Bits edge) {
          ClearBit(sMarks, IndexOf(edge));
          self.undecided.push_back(edge);
          if ((edge & kEdgeString) != 0u) {
            return;
          }
          const Bits owner = edge & kAddress;
          EachEdge(EntryOf(owner).list, [&self, owner](const Bits child) {
            self.counts.Add(child, -1);
            if (Entry& entry = EntryOf(child); LoadParent(entry) == owner) {
              StoreParent(entry, kParentNone);
              self.lost.push_back(child);
            }
          });
        });
        p.counts.Flush();
      });
    }
    sObjectChildren.clear();
    Gather(sObjectChildren, &Participant::objectChildren);
    Gather(sUndecided, &Participant::undecided);
    now.undecided = sUndecided.size();
    now.Lap("take back");
    return true;
  }

  /// Step 3: what K names, found before anything is marked, then the marking from there and from the roots.
  void MarkFromRoots(
    Collection& now
  )
  {
    global_State* const g = now.g;
    const Bits mainBits = lua::PointerBits(g->mainthread);
    Vector<Named> rescued;
    if (now.full == nullptr) {
      Vector<Named> named;
      Gather(named, &Participant::named);
      Counter lostNext{sUndecided.size(), 256u, {}};
      Counter namedNext{named.size(), 256u, {}};
      ForAll(now, sUndecided.size() + named.size(), [&](Participant& p) {
        const auto ask = [&p, mainBits](const Bits edge, const Bits owner) {
          if (Marked(edge) || EntryOf(edge).count == 0u) {
            return;
          }
          if ((edge & kEdgeUpvalue) != 0u && ObjectOf(edge)->gch.marked != 0u) {
            return; // open
          }
          const bool known = owner != 0u && (owner == mainBits || Marked(owner));
          p.rescued.push_back(Named{edge, known ? owner : kParentUnknown});
        };
        lostNext.Run([&](const std::size_t index) {
          if (index + 16u < sUndecided.size()) {
            __builtin_prefetch(&EntryOf(sUndecided[index + 16u]));
          }
          ask(sUndecided[index], 0u);
        });
        namedNext.Run([&](const std::size_t index) {
          ask(named[index].edge, named[index].parent);
        });
      });
      Gather(rescued, &Participant::rescued);
      now.rescued = rescued.size();
      now.Lap("rescue");
    } else {
      GCObject* const object = valtogco(g->mainthread);
      Participant& first = sParticipants[0];
      sMainList = ReadContainer(g, first, object, [&first, mainBits](const Bits edge) {
        first.counts.Add(edge, 1);
        (void)Claim(first, edge, mainBits);
      });
      ClearThreadTail(first, &object->th);
      sRootWalk.Plan(g);
    }

    Participant& first = sParticipants[0];
    EachStaticRoot(now, [&first](const Bits edge) {
      if (Claim(first, edge, kParentStatic)) {
        first.staticChildren.push_back(edge);
      }
    });
    std::size_t rootWork = 0;
    for (const RootWalk::Piece& piece : sRootWalk.pieces) {
      rootWork += piece.edges.size() / 4u;
    }
    Counter pieces{sRootWalk.pieces.size(), 1u, {}};
    Counter rescuedNext{rescued.size(), 32u, {}};
    MarkRound(now, now.full != nullptr ? kSmallWork : rootWork + rescued.size() * 8u, [&](Participant& p) {
      std::size_t begin = 0;
      std::size_t end = 0;
      if (pieces.Take(begin, end)) { // first: a root is a parent that needs no search
        if (now.full != nullptr) {
          sRootWalk.Run(begin);
        }
        for (const Bits edge : sRootWalk.pieces[begin].edges) {
          if (Claim(p, edge, kParentObject)) {
            p.objectChildren.push_back(edge);
          }
        }
        return true;
      }
      if (rescuedNext.Take(begin, end)) {
        for (std::size_t index = begin; index < end; ++index) {
          if (Claim(p, rescued[index].edge, rescued[index].parent) && rescued[index].parent == kParentUnknown) {
            p.unknown.push_back(rescued[index].edge);
          }
        }
        return true;
      }
      return false;
    });
    sRootWalk.Balance();
    now.Lap("mark");
  }

  /// NamedUpvalues::MarkValues with the counts in place of notes: whether a list names an upvalue. `search` once, after
  /// the first marking; later marks only take threads away. In the thread list's order, as the shipped mark goes: that
  /// is the order they are closed in, and so the one of the object list.
  void KeepDroppedValues(
    Collection& now,
    const bool search
  )
  {
    if (search) {
      sDropped.clear();
      sKeptOfDropped.clear();
      const auto ask = [](const Bits bits) {
        if (bits != 0u && !Marked(bits) && !KeptBySweep(ObjectOf(bits)) && ObjectOf(bits)->th.openupval != nullptr) {
          sDropped.push_back(&ObjectOf(bits)->th);
        }
      };
      std::ranges::for_each(sViews[sweep_boundaries::kListThreads].fresh, ask);
      const Vector<Bits>& threads = sKept[sweep_boundaries::kListThreads].slots;
      std::for_each(threads.rbegin(), threads.rend(), ask); // the last slot is the first on the list
    }
    Participant& first = sParticipants[0];
    for (std::size_t marked = 1u; marked != 0u;) {
      marked = 0;
      for (lua_State* const thread : sDropped) {
        if (KeptBySweep(valtogco(thread))) {
          continue;
        }
        for (GCObject* object = thread->openupval; object != nullptr; object = object->gch.next) {
          if (EntryOf(lua::PointerBits(object)).count == 0u) {
            continue;
          }
          if (const Bits edge = EdgeOf(*object->uv.v); edge != 0u && Claim(first, edge, kParentUnknown)) {
            first.unknown.push_back(edge);
            sKeptOfDropped.push_back(edge);
            ++marked;
          }
        }
      }
      if (marked != 0u) {
        MarkRound(now, marked * 8u, [](Participant&) {
          return false;
        });
      }
    }
  }

  /// NamedUpvalues::Close, after the last marking: from here on they are objects like any other.
  void CloseDropped(
    Collection& now
  )
  {
    Participant& first = sParticipants[0];
    std::size_t closed = 0;
    for (lua_State* const thread : sDropped) {
      if (KeptBySweep(valtogco(thread))) {
        continue;
      }
      NamedUpvalues::CloseOf(thread, [](const GCObject* const object) {
        return EntryOf(lua::PointerBits(object)).count != 0u;
      }, [&](GCObject* const object) {
        luaC_link(now.state, object, LUA_TUPVALUE);
        const Bits edge = lua::PointerBits(object) | kEdgeUpvalue;
        if (Claim(first, edge, kParentUnknown)) {
          first.unknown.push_back(edge);
          sKeptOfDropped.push_back(edge);
          ++closed;
        }
      });
    }
    sDropped.clear();
    if (closed != 0u) {
      MarkRound(now, closed, [](Participant&) {
        return false;
      });
    }
  }

  // ---- the lists: what stays and what goes

  // New objects per part: few enough that what is read to split them still lies in the cache when it is freed.
  constexpr std::size_t kPerSweepPart = 4096u;
  constexpr std::size_t kThreadsPerPart = 512u; // each is three blocks, and there are far fewer of them

  inline void LinkTo(
    const Bits object,
    const Bits next
  ) noexcept
  {
    __atomic_store_n(&ObjectOf(object)->gch.next, next != 0u ? ObjectOf(next) : nullptr, __ATOMIC_RELAXED);
  }

  /// Memory for the addresses of what is freed, from what stands ready beside the heap.
  [[nodiscard]] bool MoreGatherMemory(
    lua::ArenaFreeMemory& memory
  ) noexcept
  {
    const std::size_t piece = sGatherNext.fetch_add(1u, std::memory_order_relaxed);
    if (const std::size_t block = piece / kGatherPieces; block < sGatherReady.load(std::memory_order_relaxed)) {
      memory.next = sGatherMemory[block] + piece % kGatherPieces * kGatherPiece;
    } else {
      try {
        const std::lock_guard lock(sGatherLock);
        memory.next = sGatherMore.emplace_back(std::make_unique_for_overwrite<std::byte[]>(kGatherPiece)).get();
      } catch (const std::bad_alloc&) {
        return false;
      }
    }
    memory.end = memory.next + kGatherPiece;
    return true;
  }

  struct Gathering
  {
    lua::ArenaFreeList& list;
    lua::ArenaFreeMemory& memory;
  };

  void __cdecl GatherFreed(
    void* const block,
    const int /*bytes*/,
    void* const gathering
  )
  {
    static_cast<Gathering*>(gathering)->list.Add(block, static_cast<Gathering*>(gathering)->memory);
  }

  constexpr std::size_t kBlocksAhead = 8u;

  /// `luaE_freethread` for what goes from one part, but for what other coroutines share: `FinishThreads` does that.
  void FreeThreads(
    const Vector<Bits>& dead,
    SweepPart& part,
    lua_State* const state
  )
  {
    for (std::size_t index = 0; index < dead.size(); ++index) {
      if (index + 2u * kBlocksAhead < dead.size()) {
        const char* const ahead = reinterpret_cast<const char*>(ObjectOf(dead[index + 2u * kBlocksAhead]));
        __builtin_prefetch(ahead, 1);
        __builtin_prefetch(ahead + sizeof(lua_State) - 1u);
      }
      if (index + kBlocksAhead < dead.size()) {
        const lua_State& ahead = ObjectOf(dead[index + kBlocksAhead])->th;
        __builtin_prefetch(ahead.stack, 1);
        __builtin_prefetch(ahead.base_ci, 1);
      }
      lua_State* const thread = &ObjectOf(dead[index])->th;
      LuaPlus::LuaState* const wrapper = thread->stateUserData;
      if (wrapper != nullptr && wrapper->m_luaTask == nullptr) {
        part.wrappers.push_back(wrapper);
        wrapper->m_state = nullptr; // it outlives the coroutine by a moment
      }
      while (GCObject* const object = thread->openupval) {
        part.closed.push_back(lua::PointerBits(object));
        thread->openupval = object->gch.next;
        object->uv.value = *object->uv.v;
        object->uv.v = &object->uv.value;
      }
      FreeThreadBlocks(state, thread);
    }
  }

  /// `freeobj` for what goes from one part, with an allocator that only gathers: these objects' freeing touches nothing
  /// but their own blocks. `JoinFreed` gives the blocks back.
  void FreePart(
    Participant& p,
    const std::size_t at,
    const bool threads
  )
  {
    global_State gathering{};
    gathering.freeFunc = &GatherFreed;
    Gathering into{sGathered[at], p.gather};
    gathering.memData = &into;
    lua_State state{};
    state.l_G = &gathering;
    Vector<Bits>& dead = p.dying;
    if (threads) {
      FreeThreads(dead, sSweepParts[at], &state);
      dead.clear();
    }
    for (std::size_t index = 0; index < dead.size(); ++index) {
      if (index + 2u * kBlocksAhead < dead.size()) {
        __builtin_prefetch(ObjectOf(dead[index + 2u * kBlocksAhead]));
      }
      if (index + kBlocksAhead < dead.size()) {
        if (const GCObject* const ahead = ObjectOf(dead[index + kBlocksAhead]); ahead->gch.tt == LUA_TTABLE) {
          __builtin_prefetch(ahead->h.array, 1);
          __builtin_prefetch(ahead->h.node, 1);
        }
      }
      freeobj(ObjectOf(dead[index]), &state);
    }
    dead.clear();
    sSweepParts[at].refund = gathering.nblocks; // counted down from 0
  }

  /// The blocks of the parts [0, parts) go back in the lists' order.
  void JoinFreed(
    const Collection& now,
    const std::size_t parts
  )
  {
    for (std::size_t at = 0; at < parts; ++at) {
      now.g->nblocks += sSweepParts[at].refund;
    }
    lua::ArenaFreeGathered(sGathered.data(), parts);
    for (Participant& p : sParticipants) {
      p.gather.next = p.gather.end = nullptr;
    }
    sNeeds.NotePieces(sGatherNext.exchange(0u, std::memory_order_relaxed));
    sGatherMore.clear();
  }

  /// The rest of `FreeThreads` for the parts [0, parts), in the list's order.
  void FinishThreads(
    lua_State* const state,
    const std::size_t parts
  )
  {
    for (std::size_t at = 0; at < parts; ++at) {
      SweepPart& part = sSweepParts[at];
      for (const Bits bits : part.closed) {
        luaC_link(state, ObjectOf(bits), LUA_TUPVALUE);
      }
      part.closed.clear();
      for (LuaPlus::LuaState* const wrapper : part.wrappers) {
        delete wrapper;
      }
      part.wrappers.clear();
    }
  }

  /// Splits one part of the new objects of a list: what goes, and what stays, linked to each other.
  template <class Goes>
  void SplitFresh(
    const Vector<Bits>& fresh,
    const std::size_t at,
    const std::size_t perPart,
    Vector<Bits>& dead,
    Goes&& goes
  )
  {
    SweepPart& part = sSweepParts[at];
    const std::size_t start = at * perPart;
    const std::size_t stop = std::min(fresh.size(), start + perPart);
    Bits* out = sStays + start;
    Bits before = 0; // the last that stayed
    bool gap = false;
    for (std::size_t index = start; index < stop; ++index) {
      if (index + 16u < stop && !Marked(fresh[index + 16u])) {
        __builtin_prefetch(ObjectOf(fresh[index + 16u])); // its header decides
      }
      const Bits bits = fresh[index];
      if (goes(bits)) {
        dead.push_back(bits);
        gap = true;
        continue;
      }
      *out++ = bits;
      if (gap && before != 0u) {
        LinkTo(before, bits);
      }
      before = bits;
      gap = false;
    }
    part.live = static_cast<std::size_t>(out - sStays) - start;
  }

  /// What `SplitList` is asked to do besides splitting.
  struct SplitPlan
  {
    bool last = false;    // the collection's last question to this list: note what stays without a mark
    bool freeing = false; // free what goes at once (`FreePart`)
  };

  /// Splits a list into what stays and what `goes`. Returns how many of `sSweepParts` hold, in list order, what goes.
  /// `also(p)` runs in the first round.
  template <class Goes, class Also>
  std::size_t SplitList(
    Collection& now,
    const sweep_boundaries::EList list,
    GCObject*& head,
    const SplitPlan plan,
    Goes&& goes,
    const std::size_t alsoWork,
    Also&& also
  )
  {
    KeptList& kept = sKept[list];
    Vector<Bits>& slots = kept.slots;
    Vector<Bits>& fresh = sViews[list].fresh;
    const bool threads = list == sweep_boundaries::kListThreads;
    const std::size_t perPart = threads ? kThreadsPerPart : kPerSweepPart;
    const std::size_t wordsPerPart = perPart / 64u; // of `KeptList::going`
    const std::size_t size = slots.size();
    const std::size_t words = size / 64u + 1u;
    const std::size_t freshParts = (fresh.size() + perPart - 1u) / perPart;
    const std::size_t mostParts = freshParts + (words + wordsPerPart - 1u) / wordsPerPart;
    if (sSweepParts.size() < mostParts) {
      sSweepParts.resize(mostParts + mostParts / 2u);
      sGathered.resize(sSweepParts.size());
    }
    for (std::size_t at = 0; at < mostParts; ++at) {
      sSweepParts[at].dead.clear();
      sSweepParts[at].closed.clear(); // empty, unless the sweep before threw
      sSweepParts[at].wrappers.clear();
      sSweepParts[at].live = 0;
      sSweepParts[at].refund = 0;
    }
    if (sStaysSize < fresh.size()) {
      GiveBack(sStays, std::exchange(sStaysSize, 0u) * sizeof(Bits));
      const std::size_t most = fresh.size() + fresh.size() / 2u;
      sStays = TakeMemory<Bits>(most * sizeof(Bits)); // each part touches its own
      if (sStays == nullptr) {
        throw std::bad_alloc();
      }
      sStaysSize = most;
    }
    if (kept.going.size() < words) {
      kept.going.resize(words);
    }

    Vector<Bits> byHeader;
    if (plan.last) {
      byHeader.swap(kept.byHeader);
    }
    const Vector<Bits>& oldByHeader = plan.last ? byHeader : kept.byHeader;
    const Vector<Bits>& suspects = sSuspects[list];
    Counter freshNext{freshParts, 1u, {}};
    Counter suspectNext{suspects.size(), 128u, {}};
    Counter headerNext{oldByHeader.size(), 128u, {}};
    Counter slotNext{size - kept.asked, 1024u, {}};
    std::atomic<std::size_t> found{0};
    const std::size_t work =
      fresh.size() * 3u + suspects.size() * 2u + oldByHeader.size() * 2u + (size - kept.asked) + alsoWork;
    ForAll(now, work, [&](Participant& p) {
      freshNext.Run([&](const std::size_t at) {
        SplitFresh(fresh, at, perPart, plan.freeing ? p.dying : sSweepParts[at].dead, goes);
        if (plan.freeing) {
          FreePart(p, at, threads);
        }
      });
      std::size_t count = 0;
      const auto ask = [&](const Bits bits, const std::size_t place) {
        if (goes(bits)) {
          count += SetBit(kept.going.data(), place) ? 1u : 0u;
        } else if (plan.last && !Marked(bits)) {
          p.byHeader.push_back(bits);
        }
      };
      const auto askObject = [&](const Bits bits) {
        // Another object's slot: this one is new on the list again, or was set aside.
        if (const std::size_t place = EntryOf(bits).place; place < kept.asked && slots[place] == bits) {
          ask(bits, place);
        }
      };
      suspectNext.Run([&](const std::size_t index) {
        if (index + 8u < suspects.size()) {
          __builtin_prefetch(ObjectOf(suspects[index + 8u]));
        }
        askObject(suspects[index]);
      });
      headerNext.Run([&](const std::size_t index) {
        askObject(oldByHeader[index]);
      });
      slotNext.Run([&](const std::size_t index) {
        const std::size_t place = kept.asked + index;
        if (place + 16u < size && slots[place + 16u] != 0u && !Marked(slots[place + 16u])) {
          __builtin_prefetch(ObjectOf(slots[place + 16u]));
        }
        if (slots[place] != 0u) {
          ask(slots[place], place);
        }
      });
      (void)found.fetch_add(count, std::memory_order_relaxed);
      also(p);
    });

    const std::size_t going = found.load(std::memory_order_relaxed);
    const std::size_t parts = going != 0u ? mostParts : freshParts;
    Vector<std::size_t> ends(freshParts); // one past the slot of the part's first survivor
    std::size_t live = 0;
    for (std::size_t at = freshParts; at-- != 0u;) {
      live += sSweepParts[at].live;
      ends[at] = size + live;
    }
    if (plan.last) {
      now.fresh += fresh.size();
      now.freed += fresh.size() - live + going;
      now.freedThreads += threads ? fresh.size() - live + going : 0u;
    }
    slots.resize(size + live);
    const auto isHole = [&](const std::size_t place) {
      return slots[place] == 0u || (kept.going[place >> 6] >> (place & 63u) & 1u) != 0u;
    };
    Counter placeNext{freshParts, 1u, {}};
    Counter partNext{parts - freshParts, 1u, {}};
    ForAll(now, live + going * 3u, [&](Participant& p) {
      partNext.Run([&](const std::size_t at) {
        Vector<Bits>& dead = plan.freeing ? p.dying : sSweepParts[freshParts + at].dead;
        const std::size_t stop = words - at * wordsPerPart;
        const std::size_t start = stop > wordsPerPart ? stop - wordsPerPart : 0u;
        std::size_t done = size; // everything from here on is linked
        for (std::size_t word = stop; word-- > start;) {
          for (std::uint64_t bits = kept.going[word]; bits != 0u;) {
            const unsigned bit = 63u - static_cast<unsigned>(std::countl_zero(bits));
            bits &= ~(std::uint64_t{1} << bit);
            const std::size_t place = word * 64u + bit;
            dead.push_back(slots[place]);
            if (place >= done) {
              continue;
            }
            // Across the holes around it the one above now comes before the one below. Holes that reach into another
            // part are linked by both, the same way.
            std::size_t above = place + 1u;
            while (above < size && isHole(above)) {
              ++above;
            }
            done = place;
            while (done != 0u && isHole(done - 1u)) {
              --done;
            }
            if (above < size) {
              LinkTo(slots[above], done != 0u ? slots[done - 1u] : 0u);
            }
          }
        }
        if (plan.freeing) {
          FreePart(p, freshParts + at, threads);
        }
      });
      placeNext.Run([&](const std::size_t at) {
        std::size_t place = ends[at];
        for (std::size_t index = 0; index < sSweepParts[at].live; ++index) {
          const Bits bits = sStays[at * perPart + index];
          --place;
          slots[place] = bits;
          EntryOf(bits).place = static_cast<std::uint32_t>(place);
          if (plan.last && !Marked(bits)) {
            p.byHeader.push_back(bits);
          }
        }
      });
    });
    if (plan.last) {
      Gather(kept.byHeader, &Participant::byHeader);
    }
    if (going != 0u) {
      for (std::size_t word = 0; word < words; ++word) {
        for (std::uint64_t bits = std::exchange(kept.going[word], 0u); bits != 0u; bits &= bits - 1u) {
          slots[word * 64u + static_cast<unsigned>(std::countr_zero(bits))] = 0u;
        }
      }
      kept.holes += going;
    }

    // The new survivors in front of the highest old one that stays.
    std::size_t top = size;
    while (top != 0u && slots[top - 1u] == 0u) {
      --top;
    }
    const Bits below = top != 0u ? slots[top - 1u] : 0u;
    Bits first = 0;
    Bits before = 0; // across the parts, the empty ones left out
    for (std::size_t at = 0; at < freshParts; ++at) {
      const std::size_t count = sSweepParts[at].live;
      if (count == 0u) {
        continue;
      }
      const Bits* const stays = sStays + at * perPart;
      if (before != 0u) {
        LinkTo(before, stays[0]);
      } else {
        first = stays[0];
      }
      before = stays[count - 1u];
    }
    if (before != 0u) {
      LinkTo(before, below);
    } else {
      first = below;
      slots.resize(top);
      kept.holes -= size - top;
    }
    head = first != 0u ? ObjectOf(first) : nullptr;
    kept.asked = plan.last ? slots.size() : std::min(kept.asked, std::min(size, slots.size()));
    fresh.clear();
    return parts;
  }

  // ---- step 4

  constexpr std::uint32_t kClearKeys = 1u;
  constexpr std::uint32_t kClearValues = 2u;

  struct ClearJob
  {
    Bits table;
    std::uint32_t mode;
    std::uint32_t clear;
    int begin;
    int end;
  };

  /// Marks a string a weak table names, and says whether `edge` (not 0) has a mark now.
  [[nodiscard]] inline bool KeptInWeak(
    Participant& p,
    const Bits edge
  )
  {
    if (Marked(edge)) {
      return true;
    }
    if ((edge & kEdgeString) == 0u) {
      return false;
    }
    if (Claim(p, edge, kParentHeld)) {
      p.held.push_back(edge);
    }
    return true;
  }

  /// `cleartablekeys` and `cleartablevalues` for a range of one table's slots.
  void ClearRange(
    Participant& p,
    const ClearJob& job
  )
  {
    Table* const h = &ObjectOf(job.table)->h;
    bool cleared = false;
    if ((job.clear & kClearValues) != 0u) {
      for (int index = job.begin; index < std::min(job.end, h->sizearray); ++index) {
        TObject& slot = h->array[index];
        if (const Bits edge = EdgeOf(slot); edge != 0u && !KeptInWeak(p, edge)) {
          slot.tt = LUA_TNIL;
          cleared = true;
        }
      }
    }
    for (int index = std::max(job.begin - h->sizearray, 0); index < job.end - h->sizearray; ++index) {
      Node& node = h->node[index];
      if ((job.clear & kClearKeys) != 0u) {
        if (const Bits edge = EdgeOf(node.Key()); edge != 0u && !KeptInWeak(p, edge)) {
          node.i_val.tt = LUA_TNIL;
          node.SetKeyTag(LUA_TNONE);
          cleared = true;
        }
      }
      if ((job.clear & kClearValues) != 0u) {
        if (const Bits edge = EdgeOf(node.i_val); edge != 0u && !KeptInWeak(p, edge)) {
          const bool objectKey = node.KeyTag() >= LUA_TSTRING;
          node.i_val.tt = LUA_TNIL;
          if (objectKey) {
            node.SetKeyTag(LUA_TNONE);
          }
          cleared = true;
        }
      }
    }
    if (cleared && job.mode != (kWeakKey | kWeakValue)) {
      p.weakWritten.push_back(job.table); // its strong side lost an edge
    }
  }

  /// Whether the write hooks reported `bits` since the last collection (its slots may be gone).
  [[nodiscard]] inline bool WasWritten(
    const Bits bits
  ) noexcept
  {
    return TestBit(sWritten, IndexOf(bits));
  }

  /// Tables of many slots to clear, in ranges for whoever has time.
  class WeakRanges
  {
  public:
    /// Clears a small table whole; the caller runs `Drain` later in the same round.
    void Clear(
      Participant& p,
      const WeakTable& weak,
      const std::uint32_t clear
    )
    {
      const int slots = SlotCount(&ObjectOf(weak.table)->h);
      if (slots <= kSlotsPerRange) {
        ClearRange(p, ClearJob{weak.table, weak.mode, clear, 0, slots});
        return;
      }
      const std::lock_guard guard(mLock);
      for (int begin = 0; begin < slots; begin += kSlotsPerRange) {
        mRanges.push_back(ClearJob{weak.table, weak.mode, clear, begin, std::min(begin + kSlotsPerRange, slots)});
      }
    }

    void Drain(
      Participant& p
    )
    {
      for (;;) {
        ClearJob job{};
        {
          const std::lock_guard guard(mLock);
          if (mRanges.empty()) {
            return;
          }
          job = mRanges.back();
          mRanges.pop_back();
        }
        ClearRange(p, job);
      }
    }

  private:
    std::mutex mLock;
    Vector<ClearJob> mRanges;
  };

  /// The first weak clear (the values of weak-value tables marked so far); what lost its mark and hasn't got it back is
  /// sorted by the list it is on in the same round.
  void ClearWeakValues(
    Collection& now
  )
  {
    // A weak table written since the last collection was read again, and is in the participants' lists.
    Vector<WeakTable> old;
    old.swap(sWeak);
    Vector<WeakTable> fresh;
    Gather(fresh, &Participant::weak);
    WeakRanges ranges;
    Counter oldNext{old.size(), 64u, {}};
    Counter freshNext{fresh.size(), 64u, {}};
    Counter suspectNext{sUndecided.size(), 256u, {}};
    ForAll(now, (old.size() + fresh.size()) * 4u + sUndecided.size(), [&](Participant& p) {
      const auto visit = [&](const Vector<WeakTable>& tables, const std::size_t index) {
        if (index + 8u < tables.size()) {
          __builtin_prefetch(ObjectOf(tables[index + 8u].table));
        }
        const WeakTable& weak = tables[index];
        if (!Marked(weak.table)) {
          p.weakLater.push_back(weak);
          return;
        }
        p.weakKept.push_back(weak);
        if ((weak.mode & kWeakValue) != 0u) {
          ranges.Clear(p, weak, kClearValues);
        }
        if ((weak.mode & kWeakKey) != 0u) {
          p.weakKeys.push_back(weak);
        }
      };
      oldNext.Run([&](const std::size_t index) {
        if (!WasWritten(old[index].table)) {
          visit(old, index);
        }
      });
      freshNext.Run([&](const std::size_t index) {
        visit(fresh, index);
      });
      suspectNext.Run([&](const std::size_t index) {
        if (index + 16u < sUndecided.size() && !Marked(sUndecided[index + 16u])) {
          __builtin_prefetch(ObjectOf(sUndecided[index + 16u]));
        }
        const Bits edge = sUndecided[index];
        if (Marked(edge)) {
          return;
        }
        if ((edge & kEdgeString) != 0u) {
          p.strings.push_back(edge & kAddress);
          return;
        }
        const lu_byte type = ObjectOf(edge)->gch.tt;
        p.suspects
          [type == LUA_TUSERDATA   ? sweep_boundaries::kListUserdata
             : type == LUA_TTHREAD ? sweep_boundaries::kListThreads
                                   : sweep_boundaries::kListObjects]
            .push_back(edge & kAddress);
      });
      ranges.Drain(p);
    });
    sUndecided.clear();
    sStringSuspects.clear();
    Gather(sStringSuspects, &Participant::strings);
    for (int list = 0; list < sweep_boundaries::kListCount; ++list) {
      sSuspects[list].clear();
      for (Participant& p : sParticipants) {
        sSuspects[list].insert(sSuspects[list].end(), p.suspects[list].begin(), p.suspects[list].end());
        p.suspects[list].clear();
      }
    }
  }

  /// The second one: the keys of weak-key tables, and all of what was marked through the userdata set aside.
  void ClearWeakRest(
    Collection& now
  )
  {
    Vector<WeakTable> keys;
    Gather(keys, &Participant::weakKeys);
    Vector<WeakTable> later;
    Gather(later, &Participant::weakLater);
    Gather(later, &Participant::weak);
    WeakRanges ranges;
    Counter keyNext{keys.size(), 64u, {}};
    Counter laterNext{later.size(), 64u, {}};
    std::size_t work = (keys.size() + later.size()) * 4u;
    for (std::size_t index = 0; index < keys.size() && work < kSmallWork; ++index) {
      work += static_cast<std::size_t>(SlotCount(&ObjectOf(keys[index].table)->h)); // few tables, but perhaps big ones
    }
    ForAll(now, work, [&](Participant& p) {
      keyNext.Run([&](const std::size_t index) {
        if (index + 8u < keys.size()) {
          __builtin_prefetch(ObjectOf(keys[index + 8u].table));
        }
        ranges.Clear(p, keys[index], kClearKeys);
      });
      laterNext.Run([&](const std::size_t index) {
        if (const WeakTable& weak = later[index]; Marked(weak.table)) {
          p.weakKept.push_back(weak);
          ranges.Clear(
            p,
            weak,
            ((weak.mode & kWeakKey) != 0u ? kClearKeys : 0u) | ((weak.mode & kWeakValue) != 0u ? kClearValues : 0u)
          );
        }
      });
      ranges.Drain(p);
    });
    Gather(sWeak, &Participant::weakKept);
  }

  /// `luaC_separateudata` over the arrays, and the marks of what it set aside. Returns the dead bytes it counts.
  [[nodiscard]] std::size_t SetAside(
    Collection& now
  )
  {
    global_State* const g = now.g;
    const std::size_t parts =
      SplitList(now, sweep_boundaries::kListUserdata, g->rootudata, SplitPlan{}, [](const Bits bits) {
      return !Marked(bits) && (ObjectOf(bits)->gch.marked & 0x13u) == 0x02u;
    }, 0u, [](Participant&) {});

    Vector<Bits>& aside = sAside;
    aside.clear();
    for (std::size_t at = 0; at < parts; ++at) {
      aside.insert(aside.end(), sSweepParts[at].dead.begin(), sSweepParts[at].dead.end());
    }
    const std::size_t count = aside.size();
    if (count != 0u) {
      g->tmudata = ObjectOf(aside.front()); // `Mark` found it empty
    }
    now.Lap("separate");

    std::atomic<std::size_t> bytes{0};
    Counter next{aside.size(), 64u, {}};
    MarkRound(now, aside.size() * 3u, [&](Participant& p) {
      std::size_t begin = 0;
      std::size_t end = 0;
      if (!next.Take(begin, end)) {
        return false;
      }
      std::size_t sum = 0;
      for (std::size_t index = begin; index < end; ++index) {
        if (index + 8u < aside.size()) {
          __builtin_prefetch(ObjectOf(aside[index + 8u]), 1);
        }
        GCObject* const object = ObjectOf(aside[index]);
        // The payload's x86 size: deadmem is charged against nblocks (LuaMemAccounting.h).
        sum += static_cast<std::size_t>(LuaX86PayloadSize(object->u.type));
        object->gch.next = index + 1u < count ? ObjectOf(aside[index + 1u]) : nullptr;
        object->gch.marked |= 1u; // the header's mark, until its finalizer runs: one of the others may collect
        if (Claim(p, aside[index], kParentHeld)) {
          p.held.push_back(aside[index]);
        }
      }
      (void)bytes.fetch_add(sum, std::memory_order_relaxed);
      return true;
    });
    return bytes.load(std::memory_order_relaxed);
  }

  /// Step 4, and what the marks being final settles: removed keys, dropped lists, the kept lists for next time.
  [[nodiscard]] std::size_t FinishMarks(
    Collection& now
  )
  {
    ClearWeakValues(now);
    now.Lap("weak 1");
    const std::size_t deadBytes = SetAside(now);
    KeepDroppedValues(now, false);
    CloseDropped(now);
    now.Lap("set aside");
    ClearWeakRest(now);
    now.Lap("weak 2");

    // ForgetDeadRemovedKeys, and the lists of what this collection frees.
    Vector<RemovedKey> freshRemoved;
    Gather(freshRemoved, &Participant::removed);
    Counter oldKeys{sRemoved.size(), 1024u, {}};
    Counter freshKeys{freshRemoved.size(), 1024u, {}};
    std::array<Counter, sweep_boundaries::kListCount> suspectNext{
      Counter{sSuspects[0].size(), 256u, {}},
      Counter{sSuspects[1].size(), 256u, {}},
      Counter{sSuspects[2].size(), 256u, {}}
    };
    ForAll(
      now,
      sRemoved.size() + freshRemoved.size() + sSuspects[0].size() + sSuspects[1].size() + sSuspects[2].size(),
      [&](Participant& p) {
      const auto forget = [&p](const RemovedKey& key) {
        if (!Marked(key.owner)) {
          return;
        }
        Node* const node = static_cast<Node*>(lua::PointerFromBits(key.node));
        const Bits edge = EdgeOf(node->Key());
        if (edge == 0u) {
          return; // a weak clear took it
        }
        if (!Marked(edge) && (ObjectOf(edge)->gch.marked & 0x11u) == 0u) {
          node->SetKeyTag(LUA_TNONE);
          return;
        }
        p.removedKept.push_back(key);
      };
      oldKeys.Run([&](const std::size_t index) {
        if (index + 8u < sRemoved.size()) {
          __builtin_prefetch(lua::PointerFromBits(sRemoved[index + 8u].node));
        }
        if (!WasWritten(sRemoved[index].owner)) { // else read again, and the slot may be gone
          forget(sRemoved[index]);
        }
      });
      freshKeys.Run([&](const std::size_t index) {
        forget(freshRemoved[index]);
      });
      for (int list = 0; list < sweep_boundaries::kListCount; ++list) {
        suspectNext[list].Run([&](const std::size_t index) {
          const Bits bits = sSuspects[list][index];
          if (Marked(bits)) {
            return;
          }
          Entry& entry = EntryOf(bits);
          DropList(entry.list);
          entry.list = kNoList;
          ClearBit(sMode, IndexOf(bits));
        });
      }
    }
    );
    sRemoved.clear();
    Gather(sRemoved, &Participant::removedKept);

    const Bits mainBits = lua::PointerBits(now.g->mainthread);
    Gather(sFunctions, &Participant::functions);
    std::erase_if(sFunctions, [](const Bits bits) {
      return !Marked(bits);
    });
    Gather(sModes, &Participant::modes);
    std::erase_if(sModes, [](const WeakTable& mode) {
      return !Marked(mode.table);
    });
    Gather(sObjectChildren, &Participant::objectChildren);
    Gather(sStaticChildren, &Participant::staticChildren);
    Gather(sHeld, &Participant::held);
    Gather(sUnknown, &Participant::unknown);
    if (now.full == nullptr || !sUnknown.empty()) {
      Gather(sRecent, &Participant::recent);
    } else {
      for (Participant& p : sParticipants) {
        p.recent.clear(); // nothing was marked by count
      }
    }

    // The stacks to trim, in list order; the main thread's first, as the root it is.
    Vector<Bits> shrink;
    Gather(shrink, &Participant::shrink);
    std::erase_if(shrink, [mainBits](const Bits bits) {
      return bits != mainBits && !Marked(bits);
    });
    if (!shrink.empty()) {
      std::sort(shrink.begin(), shrink.end()); // only searched below; the trims go in list order
      if (std::binary_search(shrink.begin(), shrink.end(), mainBits)) {
        parallel_mark::FinishThreadStack(now.g->mainthread);
      }
      const auto trim = [&shrink, mainBits](const Bits bits) {
        if (bits != 0u && bits != mainBits && std::binary_search(shrink.begin(), shrink.end(), bits)) {
          parallel_mark::FinishThreadStack(&ObjectOf(bits)->th);
        }
      };
      for (const Bits bits : sViews[sweep_boundaries::kListThreads].fresh) {
        trim(bits);
      }
      const Vector<Bits>& threads = sKept[sweep_boundaries::kListThreads].slots;
      std::for_each(threads.rbegin(), threads.rend(), trim);
    }

    now.Lap("settle");
    return deadBytes;
  }

  /// What the thread between two collections does once a collection that was left to the shipped mark is over: next to
  /// that mark it would only take a CPU and the memory's bandwidth from it.
  enum class EAfterShipped
  {
    Nothing,
    Rest,          // the memory stays as it is
    PrepareTables, // for the next collection of the same heap
    GiveMemoryBack
  };
  EAfterShipped sAfterShipped = EAfterShipped::Nothing;

  /// The shipped mark and sweep of a collection `Mark` declined are through.
  void AfterShipped()
  {
    if (!moho::IsSimThread()) {
      return;
    }
    switch (std::exchange(sAfterShipped, EAfterShipped::Nothing)) {
    case EAfterShipped::Nothing:
      break;
    case EAfterShipped::Rest:
      sBackground.Rest();
      break;
    case EAfterShipped::PrepareTables: {
      std::uintptr_t base = 0;
      std::size_t bytes = 0;
      lua::ArenaUsedRange(base, bytes);
      NoteGrowth(bytes);
      sBackground.Start(false);
      break;
    }
    case EAfterShipped::GiveMemoryBack:
      sBackground.RestWithoutHeap();
      break;
    }
  }

  /// `mark` by updating the last collection's; false when this one cannot, with nothing changed.
  [[nodiscard]] bool Mark(
    lua_State* const state,
    std::size_t& deadBytes
  )
  {
    sActive = false;
    global_State* const g = state->l_G;
    if (!moho::IsSimThread()) {
      return false;
    }
    Collection& now = sNow;
    now = Collection{};
    now.last = lua::GcTimer::Current() != nullptr ? lua::GcTimer::Now() : 0;
    sBackground.TakeForCollection();
    now.Lap("wait");
    const GcWorkerPoolInfo pool = parallel_mark::GetActiveGcPool();
    const bool wanted = moho::lua_GcUpdate && pool.IsParallel() && HasRoom(g);
    const bool possible = wanted && sKeepWeakTablesOf.load(std::memory_order_relaxed) != g &&
      g->tmudata == nullptr && // else inside a finalizer, with others waiting: the shipped mark's
      (g->userGCFunction == nullptr || g->userGCFunction == &LuaPlusGCFunction) &&
      g->reallocFunc == &luaHelper_ReallocFunction && // else a host's own allocator: blocks outside the range
      AllocateTables();
    sFollows.store(possible, std::memory_order_relaxed);
    sSegmentLimit =
      std::min({kMaxSegments, std::size_t{moho::gLuaGcUpdateListSegments}, MaxSideBytes() / kSegmentBytes});
    // Two of one heap in a row: a state's first is often its only one (the states of a game's start), and with another
    // heap's in between every one would mark everything.
    const global_State* const kept = sHeap.load(std::memory_order_relaxed);
    sInARow = std::exchange(sLast, g) == g ? sInARow + 1u : 1u;
    const bool again = sInARow > 1u;
    const bool first = possible && (kept != g || !again);
    const bool covered = possible && !first && CoverRange();
    if (!covered) {
      Invalidate();
      if (lua::gc_log::Current().g != nullptr) {
        DropLog();
      }
      if (first && sInARow < kTakesOverAfter && kept != nullptr && kept != g && g->nblocks < sHeapBlocks) {
        sAfterShipped = EAfterShipped::Rest; // the memory stays the larger heap's
      } else if (first) {
        sHeap.store(g, std::memory_order_relaxed);
        sHeapBlocks = g->nblocks;
        sAfterShipped = EAfterShipped::PrepareTables;
      } else if (possible || !wanted) {
        if (possible) {
          NoteNoRoom(g);
        }
        sAfterShipped = EAfterShipped::GiveMemoryBack;
      } else { // only this time
        sAfterShipped = EAfterShipped::Rest;
      }
      return false;
    }

    now.g = g;
    now.state = state;
    now.pool = pool;
    ++sCollections;
    if (sParticipants.size() < pool.workerCount + 1u) {
      Vector<Participant> grown(pool.workerCount + 1u);
      std::move(sParticipants.begin(), sParticipants.end(), grown.begin());
      sParticipants = std::move(grown);
    }

    // Until this collection is through, the kept data is unknown: whatever throws leaves it so.
    const std::uint64_t epoch = sweep_shadow::sRootListEpoch.load(std::memory_order_relaxed);
    const bool valid = sValid.exchange(false, std::memory_order_relaxed);
    const char* unknown = nullptr;
    if (!valid) {
      unknown = "invalidated";
    } else if (sEpoch != epoch) {
      unknown = "lists changed";
    } else if (lua::gc_log::gLog.load(std::memory_order_relaxed) != &lua::gc_log::Current()) {
      unknown = "the sim's thread changed";
    } else if (sSweeping) {
      unknown = "a sweep that threw";
    } else if (sWrittenCount.load(std::memory_order_relaxed) > kMaxWritten) {
      unknown = "too many writes";
    } else if (
      sDefaultMetatables[0] != DefaultTableMetatable(g) || sDefaultMetatables[1] != DefaultUserdataMetatable(g)
    ) {
      unknown = "default metatable";
    }
    sSweeping = false;
    sLinkedElsewhere = lua::gc_log::gLinkedElsewhere.exchange(false, std::memory_order_relaxed);
    sHeapBlocks = g->nblocks;
    sMainBits = lua::PointerBits(g->mainthread);
    sEpoch = epoch;
    // Up to the weak clears only the side data and the nil tails of stacks have changed, so whatever fails here (memory
    // for a list, an object outside the range) leaves this collection to the shipped mark, the next one to a full one.
    try {
      if (unknown == nullptr) {
        sChunksWritten = std::max(sChunksWritten, sChunksUsed);
      }
      if (unknown == nullptr && !TakeBack(now)) {
        unknown = "a changed mode";
      }
      if (unknown != nullptr) {
        Reset(now, unknown);
        now.Lap("reset");
      }
      sViews[sweep_boundaries::kListUserdata].Plan(g, sweep_boundaries::kListUserdata, g->rootudata);
      sViews[sweep_boundaries::kListThreads].Plan(g, sweep_boundaries::kListThreads, g->rootgc1);
      sViews[sweep_boundaries::kListUserdata].Repair(pool, g, sweep_boundaries::kListUserdata);
      sViews[sweep_boundaries::kListThreads].Repair(pool, g, sweep_boundaries::kListThreads);
      MarkFromRoots(now);
      KeepDroppedValues(now, true);
    } catch (const std::exception& error) {
      ++sFailures;
      if (sFailures <= 10) {
        scfa::Warnf("lua_GcUpdate: %s, this collection marks the shipped way", error.what());
      }
      if (dynamic_cast<const std::bad_alloc*>(&error) != nullptr) {
        NoteNoRoom(g);
        DropLog();
        sAfterShipped = EAfterShipped::GiveMemoryBack;
      } else {
        sAfterShipped = EAfterShipped::Rest;
      }
      return false;
    }
    sNoRoomFrom = 0;
    sValid.store(true, std::memory_order_release); // FinishMarks reports tables for the next collection
    sClearing = true;
    try {
      deadBytes = FinishMarks(now);
      sClearing = false;
    } catch (...) {
      sClearing = false;
      Invalidate();
      sBackground.Rest();
      throw;
    }
    sActive = true;
    return true;
  }

  /// The finalizers' loop is at the `index`-th userdata of `g`: asks for one a little ahead.
  [[gnu::noinline]] void AskAhead(
    const global_State* const g,
    const std::size_t index
  ) noexcept
  {
    constexpr std::size_t kAhead = 6u;
    if (lua::gc_log::Current().g == g && index + kAhead < sAside.size()) {
      const char* const object = reinterpret_cast<const char*>(ObjectOf(sAside[index + kAhead]));
      __builtin_prefetch(object, 1);
      __builtin_prefetch(object + 64, 1);
    }
  }

  void FreeParts(
    lua_State* const state,
    const std::size_t parts
  )
  {
    for (std::size_t at = 0; at < parts; ++at) {
      const Vector<Bits>& dead = sSweepParts[at].dead;
      for (std::size_t index = 0; index < dead.size(); ++index) {
        if (index + 12u < dead.size()) {
          __builtin_prefetch(ObjectOf(dead[index + 12u]));
        }
        freeobj(ObjectOf(dead[index]), state);
      }
    }
  }

  void SweepStrings(
    lua_State* const state
  )
  {
    global_State* const g = state->l_G;
    std::vector<Bits>& fresh = lua::gc_log::Current().made[lua::gc_log::kStrings];
    if (sStringCount + fresh.size() == static_cast<std::size_t>(g->strt.nuse)) {
      sStringSuspects.insert(sStringSuspects.end(), sStringsByHeader.begin(), sStringsByHeader.end());
      sStringSuspects.insert(sStringSuspects.end(), fresh.begin(), fresh.end());
    } else {
      sRereads += sStringCount != static_cast<std::size_t>(-1) ? 1 : 0;
      ReadStrings(sNow.pool, g);
    }
    fresh.clear();
    sStringsByHeader.clear();
    Vector<std::uint32_t> buckets;
    for (std::size_t index = 0; index < sStringSuspects.size(); ++index) {
      if (index + 16u < sStringSuspects.size() && !Marked(sStringSuspects[index + 16u])) {
        __builtin_prefetch(ObjectOf(sStringSuspects[index + 16u]));
      }
      const Bits bits = sStringSuspects[index];
      if (Marked(bits)) {
        continue;
      }
      const TString* const string = &ObjectOf(bits)->ts;
      if ((string->marked & 0xF9u) != 0u) {
        sStringsByHeader.push_back(bits);
        continue;
      }
      buckets.push_back(string->hash & static_cast<lu_hash>(g->strt.size - 1));
    }
    std::sort(buckets.begin(), buckets.end()); // bucket numbers, equal ones dropped: one order on every host
    buckets.erase(std::unique(buckets.begin(), buckets.end()), buckets.end());
    for (const std::uint32_t bucket : buckets) {
      GCObject** link = &g->strt.hash[bucket];
      while (GCObject* const object = *link) {
        if (KeptBySweep(object)) {
          link = &object->gch.next;
        } else {
          *link = object->gch.next;
          --g->strt.nuse;
          freeobj(object, state);
        }
      }
    }
    sStringCount = static_cast<std::size_t>(g->strt.nuse);
  }

  /// SCFA_LUAGC_TIMING: this collection's laps, its longest shares (what a lap has beyond them is waiting), its sizes.
  void LogTimes(
    const Collection& now
  )
  {
    std::string walls;
    std::string shares;
    std::string means;
    char piece[64];
    for (const auto& [name, wall, busy, mean] : now.laps) {
      std::snprintf(piece, sizeof(piece), " %s=%.3f", name, lua::GcTimer::TicksToMs(wall));
      walls += piece;
      std::snprintf(piece, sizeof(piece), " %s=%.3f", name, lua::GcTimer::TicksToMs(busy));
      shares += piece;
      std::snprintf(piece, sizeof(piece), " %s=%.3f", name, lua::GcTimer::TicksToMs(mean));
      means += piece;
    }
    std::size_t listWords = 0;
    std::size_t droppedWords = 0;
    for (std::uint32_t index = 1; index < sSegmentCount; ++index) {
      listWords += sSegments[index]->used;
      droppedWords += sSegments[index]->dropped.load(std::memory_order_relaxed);
    }
    std::size_t entries = 0;
    for (const Entry* const chunk : sEntries) {
      entries += chunk != nullptr ? kChunkBytes : 0u;
    }
    std::size_t arrays = sGatherReady.load(std::memory_order_relaxed) * kGatherBlock;
    for (const KeptList& kept : sKept) {
      arrays += kept.slots.capacity() * sizeof(Bits);
    }
    const long n = sCollections.load();
    scfa::Logf("[LUAGC-U] n=%ld full=%d%s", n, now.full != nullptr ? 1 : 0, walls.c_str());
    scfa::Logf("[LUAGC-W] n=%ld rounds=%d alone=%d%s", n, now.rounds, now.alone, shares.c_str());
    scfa::Logf("[LUAGC-X] n=%ld%s", n, means.c_str());
    if (now.full != nullptr) {
      scfa::Logf("[LUAGC-F] n=%ld marks everything: %s", n, now.full);
    }
    using namespace sweep_boundaries;
    scfa::Logf(
      "[LUAGC-V] n=%ld fresh=%zu freed=%zu coroutines=%zu written=%zu undecided=%zu rescued=%zu searched=%zu "
      "walked=%zu functions=%zu "
      "weak=%zu removed=%zu segments=%u free=%zu words=%zu dropped=%zu entriesMB=%zu listsMB=%zu arraysMB=%zu "
      "bitsMB=%zu vectorsMB=%zu givebacks=%zu "
      "udata=%zu threads=%zu objects=%zu holes=%zu strings=%zu",
      n,
      now.fresh,
      now.freed,
      now.freedThreads,
      now.written,
      now.undecided,
      now.rescued,
      sUnknown.size(),
      now.walked,
      sFunctions.size(),
      sWeak.size(),
      sRemoved.size(),
      sSegmentCount,
      sFreeSegments.size(),
      listWords,
      droppedWords,
      entries >> 20,
      sSegmentCount * kSegmentBytes >> 20,
      arrays >> 20,
      4u * sWordsUsed * sizeof(std::uint64_t) >> 20,
      sVectorBytes.load() >> 20,
      sGiveBacks.load(),
      sKept[kListUserdata].slots.size(),
      sKept[kListThreads].slots.size(),
      sKept[kListObjects].slots.size(),
      sKept[kListObjects].holes,
      sStringCount
    );
  }

  /// The four sweeps of a collection `Mark` marked: the same frees in the same order as `sweeplist`'s.
  void Sweep(
    lua_State* const state
  )
  {
    using namespace sweep_boundaries;
    Collection& now = sNow;
    global_State* const g = state->l_G;
    sSweeping = true; // until the arrays are the lists again
    side_marks::Invalidate();
    ForgetWhatSerialCollectionsKeep(g); // the survivors' copy of a thread that was the sim's

    const auto goes = [](const Bits bits) {
      return !Marked(bits) && (ObjectOf(bits)->gch.marked & 0xF9u) == 0u;
    };
    // A host's own free function sees every block, and the event log counts every call: both one by one.
    const bool together = g->freeFunc == &luaHelper_FreeFunction && !lua::GcEventLogEnabled();
    const SplitPlan plan{true, together};
    const auto giveBack = [&](const std::size_t parts) {
      if (together) {
        JoinFreed(now, parts);
      } else {
        FreeParts(state, parts);
      }
    };
    const std::size_t written = std::min<std::size_t>(sWrittenCount.load(std::memory_order_relaxed), kMaxWritten);
    Counter writtenNext{written, 1024u, {}};
    std::size_t parts = SplitList(now, kListUserdata, g->rootudata, plan, goes, written, [&](Participant&) {
      writtenNext.Run([](const std::size_t index) {
        ClearBit(sWritten, IndexOf(sWrittenList[index]));
      });
    });
    now.Lap("split udata");
    giveBack(parts);
    // From here on the hooks report for the next collection.
    sWrittenCount.store(0u, std::memory_order_relaxed);
    Vector<Bits> weakWritten;
    Gather(weakWritten, &Participant::weakWritten);
    for (const Bits bits : weakWritten) {
      ObjectOf(bits)->h.gcFlags |= 1u;
      NoteWritten(ObjectOf(bits));
    }
    now.Lap("sweep udata");
    SweepStrings(state);
    now.Lap("sweep strings");

    // Freed threads close their upvalues, which puts them in front of rootgc: those go by sweeplist's rule.
    ListView& objects = sViews[kListObjects];
    objects.Plan(g, kListObjects, g->rootgc);
    GCObject* const classified = g->rootgc;
    objects.Repair(now.pool, g, kListObjects);
    now.Lap("read objects");
    if (g->lstate != nullptr && g->lstate != g->mainthread && goes(lua::PointerBits(g->lstate))) {
      g->lstate = g->mainthread;
    }
    parts = SplitList(now, kListThreads, g->rootgc1, plan, goes, 0u, [](Participant&) {});
    now.Lap("split threads");
    giveBack(parts);
    if (together) {
      FinishThreads(state, parts);
    }
    now.Lap("free threads");

    Vector<Bits> closed; // newest first
    GCObject* object = g->rootgc;
    while (object != classified) {
      GCObject* const next = object->gch.next;
      if (KeptBySweep(object)) {
        closed.push_back(lua::PointerBits(object));
      } else {
        freeobj(object, state);
      }
      object = next;
    }
    g->rootgc = classified;
    parts = SplitList(now, kListObjects, g->rootgc, plan, goes, 0u, [](Participant&) {});
    KeptList& kept = sKept[kListObjects];
    for (; !closed.empty(); closed.pop_back()) {
      const Bits bits = closed.back();
      LinkTo(bits, kept.Top());
      EntryOf(bits).place = static_cast<std::uint32_t>(kept.slots.size());
      kept.slots.push_back(bits);
      kept.asked = kept.slots.size();
      if (!Marked(bits)) {
        kept.byHeader.push_back(bits);
      }
      g->rootgc = ObjectOf(bits);
    }
    now.Lap("split objects");
    giveBack(parts);
    now.Lap("free");

    // The parallel sweep, should it run next, finds its boundaries.
    HeapBoundaries* const boundaries = ClaimBoundaries(g);
    for (int list = 0; boundaries != nullptr && list < kListCount; ++list) {
      const Vector<Bits>& slots = sKept[list].slots;
      for (std::size_t at = slots.size(); at > kObjectsPerBoundary;) {
        at -= kObjectsPerBoundary;
        while (at != 0u && slots[at] == 0u) {
          --at;
        }
        if (slots[at] != 0u) {
          boundaries->survivors[list].push_back(ObjectOf(slots[at]));
        }
      }
    }
    for (const lua::gc_log::EKind kind : {lua::gc_log::kUserdata, lua::gc_log::kThreads}) {
      lua::gc_log::Current().made[kind].clear();
    }
    sweep_shadow::Forget(g);
    link_log::tLog.g = g; // from here on, this thread logs what is linked into rootgc
    link_log::tLog.objects.clear();
    sActive = false;
    sSweeping = false;
    for (Participant& p : sParticipants) {
      now.walked += std::exchange(p.walked, 0u);
    }
    sNeeds.Note(std::max({now.fresh, now.freed, now.walked}));
    if (now.last != 0) {
      now.Lap("rest");
      LogTimes(now);
    }
    sBackground.Start(true);
  }

  /// lua_GcCheck: the arrays are the lists, object for object, and the counts are what the lists of what is marked add
  /// up to. Data given up since the sweep may be half changed (a tidying without room): nobody reads them again.
  void CheckArrays(
    const global_State* const g
  )
  {
    bool searched = sBackground.Take();
    if (!searched && (sCollections.load() & 1) != 0) {
      sBetween.RunAll();
      searched = true;
    } else if (!searched) {
      sBetween.GiveUp(); // both ways are compared
    }
    const bool valid = sValid.load(std::memory_order_acquire);
    const long number = valid ? ++sChecked : ++sUnchecked;
    if (!valid || number % 50 == 1) {
      scfa::Logf(
        "[GCCHECK-U] collection %ld: kept data %s, %ld compared and %ld given up so far",
        sCollections.load(),
        valid ? "compared" : "given up",
        sChecked.load(),
        sUnchecked.load()
      );
    }
    if (!valid) {
      sBackground.Rest();
      return;
    }
    GCObject* const heads[] = {g->rootudata, g->rootgc1, g->rootgc};
    for (int list = 0; list < sweep_boundaries::kListCount; ++list) {
      const Vector<Bits>& slots = sKept[list].slots;
      std::size_t place = slots.size();
      std::size_t objects = 0;
      bool same = true;
      for (GCObject* object = heads[list]; object != nullptr; object = object->gch.next, ++objects) {
        do {
          same = same && place != 0u;
          place -= place != 0u ? 1u : 0u;
        } while (same && slots[place] == 0u);
        same = same && slots[place] == lua::PointerBits(object) && EntryOf(slots[place]).place == place;
      }
      if (!same || objects + sKept[list].holes != slots.size()) {
        scfa::Warnf(
          "[GCCHECK] lua_GcUpdate: list %d holds %zu objects, the array %zu and %zu holes, %s",
          list,
          objects,
          slots.size(),
          sKept[list].holes,
          same ? "same prefix" : "different"
        );
      }
    }

    Vector<std::uint32_t> counts(sWordsUsed * 64u);
    std::size_t strangers = 0; // lists of what isn't marked
    for (std::uint32_t segment = 1; segment < sSegmentCount; ++segment) {
      const std::uint32_t* words = sSegments[segment]->words;
      for (const std::uint32_t* const stop = words + sSegments[segment]->used; words < stop;) {
        const Bits owner = words[0] & kAddress;
        const std::uint32_t* const list = words + kListHeader;
        words = list + words[1];
        if (owner == 0u) {
          continue;
        }
        strangers += owner == sMainBits || Marked(owner) ? 0u : 1u;
        for (const std::uint32_t* edge = list; edge < words; ++edge) {
          ++counts[IndexOf(*edge)];
        }
      }
    }
    std::size_t wrong = 0;
    std::size_t orphans = 0;
    std::size_t firstWrong = 0;
    for (std::size_t index = 0; index < counts.size(); ++index) {
      const Entry* const chunk = sEntries[index >> kChunkShift];
      const Entry entry = chunk != nullptr ? chunk[index & (kChunkEntries - 1u)] : Entry{};
      if (entry.count != counts[index]) {
        firstWrong = wrong++ == 0u ? index : firstWrong;
      }
      const bool marked = TestBit(sMarks, index);
      // The search takes containers of K alone. What a dropped coroutine's function named may have none there: then it
      // loses its mark at the next collection's start, and gets it back.
      const bool parentless = entry.parent == kParentNone ||
        (entry.parent == kParentUnknown &&
         (!marked || (searched && !std::ranges::contains(sKeptOfDropped, index, IndexOf))));
      orphans += marked == parentless ? 1u : 0u;
    }
    if (wrong != 0u || orphans != 0u || strangers != 0u) {
      scfa::Warnf(
        "[GCCHECK] lua_GcUpdate: %zu counts differ from the lists (first: %u, the lists have %u), %zu objects' parents "
        "don't fit their marks, %zu lists belong to nothing marked",
        wrong,
        wrong != 0u ? sEntries[firstWrong >> kChunkShift][firstWrong & (kChunkEntries - 1u)].count : 0u,
        wrong != 0u ? counts[firstWrong] : 0u,
        orphans,
        strangers
      );
    }
    sBackground.Rest();
  }
#else
  constexpr bool sActive = false;
  inline void NoteWritten(
    const void*
  ) noexcept
  {}
  inline void NoteUserdataWritten(
    const global_State*,
    const GCObject*
  ) noexcept
  {}
  inline void Invalidate() noexcept {}
  inline void ObjectsGoUnseen(
    const global_State*
  ) noexcept
  {}
  inline void Forget(
    const global_State*
  ) noexcept
  {}
  [[nodiscard]] inline bool KeptBySweep(
    const GCObject*
  ) noexcept
  {
    return false;
  }
  [[nodiscard]] inline bool Mark(
    lua_State*,
    std::size_t&
  ) noexcept
  {
    return false;
  }
  inline void AfterShipped() noexcept {}
  inline void Sweep(
    lua_State*
  ) noexcept
  {}
  inline void AskAhead(
    const global_State*,
    std::size_t
  ) noexcept
  {}
  inline void CheckArrays(
    const global_State*
  ) noexcept
  {}
#endif
} // namespace gc_update

moho::SLuaGcUpdateStats moho::LuaGcUpdateGetStats() noexcept
{
#if INTPTR_MAX != INT32_MAX
  return {
    gc_update::sCollections.load(),
    gc_update::sFullMarks.load(),
    gc_update::sFailures.load(),
    gc_update::sSpreads.load(),
    gc_update::sRereads.load(),
    gc_update::sChecked.load(),
    gc_update::sUnchecked.load(),
    gc_update::sMemory.load(),
    gc_update::ScratchBytes(),
    gc_update::sGatherReady.load() * gc_update::kGatherBlock,
    static_cast<long>(gc_update::sGiveBacks.load())
  };
#else
  return {};
#endif
}
} // extern "C++"
