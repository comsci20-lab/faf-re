// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "PathTables.h"
#include "gpg/core/utils/Logging.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <climits>
#include <limits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <optional>
#include <type_traits>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

#include "gpg/core/algorithms/AStarSearch.h"
#include "legacy/containers/Vector.h"
#include "gpg/core/containers/DList.h"
#include "gpg/core/containers/ReadArchive.h"
#include "gpg/core/containers/WriteArchive.h"
#include "gpg/core/reflection/Reflection.h"
#include "gpg/core/utils/Global.h"
#include "moho/containers/TDatList.h"
#include "moho/path/ClusterMap.h"
#include "moho/path/FlowField.h"
#include "moho/sim/FafGameVersion.h"
#include <chrono>
#include <unordered_set>
#include "gpg/core/containers/FastVector.h"
#include "gpg/core/containers/FlatGenerationMap.h"
#include "moho/ai/CAiPathFinder.h"
#include "moho/unit/core/Unit.h"
#include <atomic>
#include <memory>
#include "lua/LuaCallGate.h"
#include "moho/path/PathAhead.h"
#include "moho/sim/CArmyImpl.h"
#include "moho/sim/Sim.h"
#include "moho/sim/SimConVarAccess.h"
#include "moho/sim/SimThreadRole.h"
#include "moho/sim/SimJobStream.h"
#include "moho/sim/SimWorkerPool.h"
#include "platform/SpinPause.h"
#include "moho/ai/CAiPathFinderSearch.h"
#include "moho/console/CConCommand.h"
#include "moho/ai/IAiNavigator.h"
#include "moho/path/IPathTraveler.h"
#include "moho/path/SNamedFootprint.h"
#include "moho/sim/SimArchiveMode.h"
#include "moho/sim/COGrid.h"
#include "moho/sim/SOCellPos.h"
#include "moho/sim/SRuleFootprintsBlueprint.h"
#include "moho/sim/STIMap.h"

#if SCFA_PLATFORM_WINDOWS
#include <Windows.h>
#endif
#include "gpg/core/reflection/StaticInitPhase.h"

namespace
{
  constexpr const char* kSerializationHeaderPath =
    "c:\\work\\rts\\main\\code\\src\\libs\\gpgcore\\reflection\\serialization.h";

  /**
   * Orders cell keys by their packed 32-bit representation, which is how the
   * binary compares them (`cmp` on the whole dword at node+8, unsigned).
   */
  struct PathQueueCellLess
  {
    [[nodiscard]] static bool operator()(
      const moho::SOCellPos& lhs,
      const moho::SOCellPos& rhs
    ) noexcept
    {
      return PackCellKey(lhs) < PackCellKey(rhs);
    }
  };

  using PathQueueCellTraits = fa::hash_compare<moho::SOCellPos, PathQueueCellLess>;

  /**
   * Address: 0x00E35E84 / 0x00E35E8C / 0x00E35E94 / 0x00E35E9C
   *
   * The 8-way step table, read out of the binary. Cardinals come first so the
   * diagonals can gate on them: `kStepGate[i]` is a mask of the cardinal
   * indices that must already have succeeded before diagonal `i` is allowed,
   * which is what stops a unit cutting the corner between two blocked cells.
   */
  constexpr std::int8_t kStepOffsetX[8] = {0, -1, 0, 1, -1, -1, 1, 1};
  constexpr std::int8_t kStepOffsetZ[8] = {-1, 0, 1, 0, -1, 1, 1, -1};
  constexpr std::uint8_t kStepGate[8] = {0u, 0u, 0u, 0u, 3u, 6u, 12u, 9u};
  constexpr float kStepCost[8] = {1.0f, 1.0f, 1.0f, 1.0f, 1.414f, 1.414f, 1.414f, 1.414f};

  /**
   * Engine addition (`sim_PathTraverseCache`): the traveler's `CanTraverseCell`
   * answers within one A* pass (`WorkOnce`). A cell is a neighbour of up to
   * eight expanded cells, and each expansion asked the traveler about it again,
   * which for a unit is an occupation-grid gather (`COGrid::UnitIsBlocked`)
   * every time. Nothing moves during a pass and the traveler is the same one
   * throughout, so a remembered answer is the answer it would give again.
   *
   * The cache is emptied when a pass starts and when it ends (a generation
   * bump), so no answer outlives the pass it was given in, and it is only
   * consulted inside a pass.
   */
  struct TraverseCache
  {
    /// 4096 slots: room for 2048 cells before the first growth; the map keeps what it grew to.
    static constexpr unsigned kCapacityLog2 = 12;

    gpg::core::FlatGenerationMap<bool> answers{kCapacityLog2};
    int mPassDepth = 0; // > 0 while a WorkOnce pass runs

    /**
     * Engine addition: the pass's traveler when it is a unit's `CAiPathFinder`, else null. The search then calls its
     * edge tests directly (CAiPathFinderSearch.h) instead of through the vtable: the same functions, so the same
     * answers. The traveler can't change within a pass, as above.
     */
    const moho::CAiPathFinder* mFinder = nullptr;
  };

  // Path queues run on the sim thread; thread_local keeps any other caller apart.
  thread_local TraverseCache tTraverseCache;

  /** Brackets one WorkOnce pass for the traverse cache and the direct path-finder calls. */
  class TraversePassScope
  {
  public:
    explicit TraversePassScope(
      const moho::IPathTraveler* const traveler
    ) noexcept
      : mOuterFinder(tTraverseCache.mFinder)
    {
      tTraverseCache.answers.Clear();
      ++tTraverseCache.mPassDepth;
      tTraverseCache.mFinder = gpg::gAStarFastSearch ? dynamic_cast<const moho::CAiPathFinder*>(traveler) : nullptr;
    }

    ~TraversePassScope()
    {
      tTraverseCache.mFinder = mOuterFinder;
      --tTraverseCache.mPassDepth;
      tTraverseCache.answers.Clear();
    }

    TraversePassScope(const TraversePassScope&) = delete;
    TraversePassScope& operator=(const TraversePassScope&) = delete;

  private:
    const moho::CAiPathFinder* mOuterFinder;
  };

  /**
   * The cell `(x, z)` with each coordinate cut to 16 bits, as `SOCellPos{int16(x), int16(z)}` gives it, but built from
   * one 32-bit word (`PackCellKey`'s packing: x low, z high). The search hands each candidate cell on by reference, so
   * it lives in memory; written as two 16-bit halves and then read whole, the read waits for both writes.
   */
  [[nodiscard]] moho::SOCellPos MakeCell(
    const int x,
    const int z
  ) noexcept
  {
    static_assert(std::endian::native == std::endian::little, "x is the low half of the packed cell");
    const std::uint32_t packed = static_cast<std::uint32_t>(static_cast<std::uint16_t>(x)) |
      (static_cast<std::uint32_t>(static_cast<std::uint16_t>(z)) << 16);
    return std::bit_cast<moho::SOCellPos>(packed);
  }

#if SCFA_ARCH_64BIT
  // Engine addition (sim_PathReplay, PathQueueReplay below): while a recorded search's pass runs, where its
  // traversability answers and cluster reads are noted; and where FinishQuery copies the cells it hands over.
  thread_local std::vector<std::uint64_t>* tReplayProbes = nullptr;
  thread_local std::vector<std::uint32_t>* tReplayClusters = nullptr;
  thread_local std::vector<moho::SOCellPos>* tReplayCellsOut = nullptr;
#endif

  /** The running pass's `CAiPathFinder`, or null outside a pass or for any other traveler. */
  [[nodiscard]] const moho::CAiPathFinder* PassFinder() noexcept
  {
    return tTraverseCache.mFinder;
  }

  // Engine addition (sim_ParallelPath, PathAhead.h): on a sim worker running a search ahead, the traveler it serves
  // (the queue's in-flight list is not touched) and where every traversability answer the search asks for is kept.
  thread_local moho::IPathTraveler* tAheadTraveler = nullptr;
  thread_local std::vector<std::pair<std::uint32_t, bool>>* tAheadProbes = nullptr;
  // sim_ParallelPathCancel: on a sim worker, the running job's cancel flag (its result will never be taken).
  thread_local const std::atomic<bool>* tAheadCancel = nullptr;
} // namespace

namespace moho
{
  TConVar<bool> gTConVar_sim_PathFastSearch(
    "sim_PathFastSearch",
    "Unit pathfinding calls the unit's edge tests directly and moves open-list entries once instead of swapping them "
    "(same paths). 0 runs the search the original way.",
    &gpg::gAStarFastSearch
  );

  bool sim_PathTraverseCache = true;
  TConVar<bool> gTConVar_sim_PathTraverseCache(
    "sim_PathTraverseCache",
    "Remember a cell's traversability for the rest of one pathfinding pass instead of asking the unit again (same "
    "paths).",
    &sim_PathTraverseCache
  );

  /**
   * `Moho::PathQueue::ImplBase` - one in-flight path query.
   *
   * The first 0x4C bytes are the generic A* search state (node table + open
   * heap); everything from +0x4C onward is this class's own per-query state.
   * The derivation is what makes the binary pass the same pointer as both the
   * search and the traits argument (`push edi; push edi` at 0x00765F36).
   *
   * Layout:
   *   +0x00 : gpg::AStarSearch base   (node hash_map 0x28 + open heap 0x24)
   *   +0x4C : mTraveler       in-flight traveler (a list; at most one entry).
   *                           `PathQueue::Work` tests it with `cmp [ecx+4], ecx`
   *                           (0x00765EE5) and reads the traveler through the
   *                           +0x04 slot (0x00766141)
   *   +0x54 : mClosestCell    best cell seen so far, by heuristic
   *   +0x58 : mClosestDistance
   *   +0x5C : mClusterMap     cluster map selected for this traveler's footprint
   *   +0x60 : mBudget         remaining CPU budget, decremented per expansion
   *   +0x64 : mResultCells    the path handed back to the traveler
   *   +0x74 : mExpandCount    expansions performed for this traveler
   *   +0x78 : mPathCap        traveler-supplied expansion cap
   */
  struct PathQueue::ImplBase : gpg::AStarSearch<SOCellPos, PathQueue::ImplBase, PathQueueCellTraits, true>
  {
    /** How one expansion ends: `ExpandNode`'s answer, which `WorkOnce` returns. */
    enum class Step : std::int32_t
    {
      Continue = 0,
      GoalReached = 1,
      BudgetExhausted = 2,
      PathCapExceeded = 3,
    };

    /**
     * Address: 0x00765B90 (FUN_00765B90, ??0ImplBase@PathQueue@Moho@@QAE@@Z)
     *          0x00766CE0 (FUN_00766CE0) - open-heap freelist arming
     *          0x00767600 (FUN_00767600) - node-table arming
     *
     * What it does:
     * Empty traveler list, zero closest cell, empty result path; the search
     * structures arm themselves in the base constructor.
     */
    ImplBase()
      : mClosestCell()
      , mClosestDistance(0.0f)
      , mClusterMap(nullptr)
      , mBudget(0)
      , mExpandCount(0)
      , mPathCap(0)
    {}

    /**
     * Address: 0x00765BE0 (FUN_00765BE0, ~ImplBase, `this` in ESI)
     * Address: 0x00765C30 (FUN_00765C30, the `AStarSearch` base's part)
     *          0x007672E0 (FUN_007672E0) - open-heap release
     *          0x007676A0 (FUN_007676A0) - node-table element release
     *          0x00767C70 (FUN_00767C70) - bucket-window release
     *
     * What it does:
     * Nothing of its own: `mResultCells` is freed, then the traveler list
     * unlinks, then the search base releases its tables -- reverse member
     * order, as 0x00765BE0 runs it.
     */
    ~ImplBase() = default;

    /** The traveler currently being served, or null when the ring is empty. */
    [[nodiscard]] IPathTraveler* CurrentTraveler() const noexcept;

    /** A* traits hook: distance estimate from `cell` to this traveler's goal. */
    [[nodiscard]] float GetHeuristicCost(const SOCellPos& cell) const;

    /** A* traits hook: tracks the closest cell reached, for fallback paths. */
    void NoteCandidateCell(const SOCellPos& cell, float estimate) noexcept;

    /** A* traits hook: charges one expansion and offers the edges out of `cell`. */
    [[nodiscard]] Step ExpandNode(const SOCellPos& cell, neighbour_list& outNeighbours);

    /** Starts the query for `traveler` on the cluster map its footprint uses. */
    void BeginQuery(IPathTraveler& traveler, PathTables& owner);

    /**
     * Engine addition (sim_ParallelPath): `BeginQuery` for a search running ahead on a sim worker, which leaves the
     * traveler where it is linked (`CurrentTraveler` answers `tAheadTraveler`).
     */
    void BeginQueryAhead(IPathTraveler& traveler, PathTables& owner);

    /**
     * Engine addition (sim_ParallelPath, sim_PathReplay): the end of `FinishQuery` with the path a search running ahead
     * built or a recorded search holds: the same cells handed to the traveler through the same call.
     */
    void FinishQueryWithCells(bool reachedGoal, const std::vector<SOCellPos>& cells);

    /**
     * Hands the path to the best cell reached back to the traveler. With `joinedField` (flow-field pathing) that
     * cell is one the field settled, and the field's way from it to the goal follows.
     */
    void FinishQuery(bool reachedGoal, const CFlowField* joinedField = nullptr);

    /**
     * Engine addition (replay keyframes): the search as it stands. A saved game restarts the
     * in-flight query (0x00768AA8), which changes when its path arrives; a keyframe continues it.
     */
    void SaveExact(gpg::WriteArchive* archive, const PathTables& owner);
    void LoadExact(gpg::ReadArchive* archive, const PathTables& owner);

    gpg::DList<IPathTraveler> mTraveler;  // +0x4C
    SOCellPos mClosestCell;               // +0x54
    float mClosestDistance;               // +0x58
    gpg::HaStar::ClusterMap* mClusterMap; // +0x5C
    std::int32_t mBudget;                 // +0x60
    fa::vector<SOCellPos> mResultCells;   // +0x64
    std::int32_t mExpandCount;            // +0x74
    std::int32_t mPathCap;                // +0x78

  private:
    void BeginQueryState(IPathTraveler& traveler, PathTables& owner, bool linkTraveler);
    [[nodiscard]] bool CollectNeighbours(const SOCellPos& cell, neighbour_list& outNeighbours);
    [[nodiscard]] bool AddNeighbours(const SOCellPos& cell, int level, neighbour_list& outNeighbours);
    [[nodiscard]] bool AddAdjacentCells(const SOCellPos& cell, neighbour_list& outNeighbours);
    [[nodiscard]] bool AddClusterEdges(const SOCellPos& cell, int level, neighbour_list& outNeighbours);
  };

  SCFA_LAYOUT_ASSERT(sizeof(PathQueue::ImplBase) == 0x7C, "PathQueue::ImplBase size must be 0x7C");
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mTraveler) == 0x4C,
    "PathQueue::ImplBase::mTraveler offset must be 0x4C"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mClosestCell) == 0x54,
    "PathQueue::ImplBase::mClosestCell offset must be 0x54"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mClusterMap) == 0x5C,
    "PathQueue::ImplBase::mClusterMap offset must be 0x5C"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mBudget) == 0x60,
    "PathQueue::ImplBase::mBudget offset must be 0x60"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mResultCells) == 0x64,
    "PathQueue::ImplBase::mResultCells offset must be 0x64"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mExpandCount) == 0x74,
    "PathQueue::ImplBase::mExpandCount offset must be 0x74"
  );
  SCFA_LAYOUT_ASSERT(
    offsetof(PathQueue::ImplBase, mPathCap) == 0x78,
    "PathQueue::ImplBase::mPathCap offset must be 0x78"
  );

  /**
   * Address: 0x00766141 / 0x007684E3 / 0x0076614B (the recurring
   *          `mov eax, [reg+50h]` + `lea .., [eax-4]` pair)
   *
   * What it does:
   * The traveler being served: the list's front, recovered from its node at
   * `IPathTraveler`+0x04 (the `-4` the binary applies); null when empty.
   */
  IPathTraveler* PathQueue::ImplBase::CurrentTraveler() const noexcept
  {
    // Engine addition (sim_ParallelPath): a search running ahead serves its traveler without linking it.
    if (IPathTraveler* const ahead = tAheadTraveler; ahead != nullptr) [[unlikely]] {
      return ahead;
    }
    // The A* traits hooks are const; the traveler they call is not.
    return const_cast<IPathTraveler*>(mTraveler.front());
  }

  /**
   * Address: 0x007684ED (vtable slot 3, `moho::IPathTraveler::GetHeuristicCost`)
   *
   * What it does:
   * A* traits hook - defers the distance estimate to the traveler being served.
   */
  float PathQueue::ImplBase::GetHeuristicCost(
    const SOCellPos& cell
  ) const
  {
    if (const CAiPathFinder* const finder = PassFinder()) {
      return finder->SearchHeuristic(cell);
    }
    const IPathTraveler* const traveler = CurrentTraveler();
    if (traveler == nullptr) {
      return 0.0f;
    }
    // Engine addition (flow-field pathing): a cell the goal's field has settled knows its exact distance.
    const float ownCost = traveler->GetHeuristicCost(cell);
    if (tFlowPassField != nullptr) {
      if (float fieldCost = 0.0f; tFlowPassField->SettledCost(cell, fieldCost)) {
        return fieldCost;
      }
    }
    return ownCost;
  }

  /**
   * Address: 0x007684F9 (FUN_007684C0) and 0x00768502 (FUN_007685A0)
   *
   * What it does:
   * A* traits hook - remembers the cell with the smallest heuristic seen during
   * this query, so a search that runs out of budget can still hand back the
   * closest approach instead of failing outright.
   */
  void PathQueue::ImplBase::NoteCandidateCell(
    const SOCellPos& cell,
    const float estimate
  ) noexcept
  {
    if (mClosestDistance > estimate) {
      mClosestCell = cell;
      mClosestDistance = estimate;
    }
  }

  /**
   * `traveler.CanTraverseCell(cell)`, through the pass cache when
   * `sim_PathTraverseCache` is on and a pass is running.
   */
  [[nodiscard]] bool CanTraverseCellCached(
    IPathTraveler& traveler,
    const SOCellPos& cell
  )
  {
    TraverseCache& cache = tTraverseCache;
    static_assert(sizeof(SOCellPos) == sizeof(std::uint32_t), "the cell is its own 32-bit key");
    if (!sim_PathTraverseCache || cache.mPassDepth <= 0) {
      const bool traversable = traveler.CanTraverseCell(cell);
#if SCFA_ARCH_64BIT
      if (tReplayProbes != nullptr) [[unlikely]] { // sim_PathReplay: the answer this search was given
        std::uint32_t key;
        std::memcpy(&key, &cell, sizeof(key));
        tReplayProbes->push_back(static_cast<std::uint64_t>(key) | (traversable ? (1ull << 32) : 0ull));
      }
#endif
      if (tAheadProbes != nullptr) [[unlikely]] { // sim_ParallelPath: kept to be asked again on the search's turn
        std::uint32_t key;
        std::memcpy(&key, &cell, sizeof(key));
        tAheadProbes->emplace_back(key, traversable);
      }
      return traversable;
    }
    std::uint32_t key;
    std::memcpy(&key, &cell, sizeof(key));
    if (const bool* const known = cache.answers.Find(key)) {
      return *known;
    }
    const bool traversable = traveler.CanTraverseCell(cell);
    (void)cache.answers.Insert(key, traversable);
#if SCFA_ARCH_64BIT
    if (tReplayProbes != nullptr) [[unlikely]] { // sim_PathReplay: the answer this search was given
      tReplayProbes->push_back(static_cast<std::uint64_t>(key) | (traversable ? (1ull << 32) : 0ull));
    }
#endif
    if (tAheadProbes != nullptr) [[unlikely]] {
      tAheadProbes->emplace_back(key, traversable);
    }
    return traversable;
  }

  /**
   * What it does:
   * The level-0 arm of `AddNeighbours` (0x00766350): the walkable subset of
   * the eight cells adjacent to `cell`.
   *
   * Each candidate must clear three gates in order: the traveler must want to
   * search the cluster the candidate falls in, the candidate cell must be
   * traversable, and the traveler must accept the edge (which may also revise
   * its cost). Only a candidate that clears all three sets its bit in
   * `acceptedMask`, so a diagonal is offered only once both of its adjacent
   * cardinals have been accepted.
   */
  bool PathQueue::ImplBase::AddAdjacentCells(
    const SOCellPos& cell,
    neighbour_list& outNeighbours
  )
  {
    IPathTraveler* const traveler = CurrentTraveler();
    if (traveler == nullptr) {
      return true;
    }

    const CAiPathFinder* const finder = PassFinder();
    const CAiPathFinder::SSearchBounds bounds =
      finder != nullptr ? finder->SearchBounds() : CAiPathFinder::SSearchBounds{};
    std::uint32_t acceptedMask = 0u;
    for (std::size_t step = 0; step < 8; ++step) {
      if ((acceptedMask & kStepGate[step]) != kStepGate[step]) {
        continue;
      }

      const int candidateX = static_cast<std::uint16_t>(cell.x) + kStepOffsetX[step];
      const int candidateZ = static_cast<std::uint16_t>(cell.z) + kStepOffsetZ[step];

      const gpg::Rect2i candidateRect = mClusterMap->ClusterRect(candidateX, candidateZ, 1u);
      if (!(finder != nullptr ? finder->SearchWantsRect(candidateRect) : traveler->ShouldSearchRect(candidateRect))) {
        continue;
      }

      const SOCellPos candidate = MakeCell(candidateX, candidateZ);

      if (!CanTraverseCellCached(*traveler, candidate)) {
        continue;
      }

      float cost = kStepCost[step];
      if (!(finder != nullptr ? bounds.Admits(candidate) : traveler->IsInBounds(cell, candidate, &cost))) {
        continue;
      }

      outNeighbours.emplace_back(candidate, cost);
      acceptedMask |= 1u << step;
    }
    return true;
  }

  /**
   * What it does:
   * The level>0 arm of `AddNeighbours` (0x00766350): the cluster-graph edges
   * leaving `cell` at `level`.
   *
   * At a coarse level the map is precomputed into clusters, each holding a
   * handful of boundary nodes and a triangular matrix of costs between them.
   * If `cell` is one of those nodes, every other node in the same cluster that
   * has a recorded edge becomes a candidate - which is how the search covers
   * open ground in a few steps instead of one cell at a time.
   *
   * Returns false only when the cluster build ran out of budget, which aborts
   * the whole query rather than yielding a partial neighbour set.
   */
  bool PathQueue::ImplBase::AddClusterEdges(
    const SOCellPos& cell,
    const int level,
    neighbour_list& outNeighbours
  )
  {
    IPathTraveler* const traveler = CurrentTraveler();
    if (traveler == nullptr) {
      return true;
    }

    const CAiPathFinder* const finder = PassFinder();
    const CAiPathFinder::SSearchBounds bounds =
      finder != nullptr ? finder->SearchBounds() : CAiPathFinder::SSearchBounds{};
    gpg::HaStar::ClusterMap& clusterMap = *mClusterMap;
    const std::uint32_t topLevel = clusterMap.mNumLevels;
    const int originShift = gpg::HaStar::sClusterSizeLog2[level];
    const int cellX = static_cast<std::uint16_t>(cell.x);
    const int cellZ = static_cast<std::uint16_t>(cell.z);

    const gpg::Rect2i clusterBounds = clusterMap.ClusterIndexRect(cellX, cellZ, static_cast<std::uint8_t>(level));

    for (int clusterX = clusterBounds.x0; clusterX < clusterBounds.x1; ++clusterX) {
      const int originX = clusterX << originShift;

      for (int clusterZ = clusterBounds.z0; clusterZ < clusterBounds.z1; ++clusterZ) {
        const int originZ = clusterZ << originShift;

        if (!clusterMap.WorkOnCluster(clusterX, clusterZ, level, mBudget)) {
          return false;
        }

        const gpg::HaStar::Subcluster& subcluster = clusterMap.mLevels[level];
#if SCFA_ARCH_64BIT
        if (tReplayClusters != nullptr) [[unlikely]] { // sim_PathReplay: a cluster this search read
          const std::uint32_t read = (static_cast<std::uint32_t>(level) << 24) |
            static_cast<std::uint32_t>(clusterX + clusterZ * subcluster.mWidth);
          // Neighbouring expansions read the same clusters: a repeat of the last few is not noted again.
          const std::size_t size = tReplayClusters->size();
          const std::uint32_t* const last = tReplayClusters->data() + size;
          if (
            (size < 1 || last[-1] != read) && (size < 2 || last[-2] != read) && (size < 3 || last[-3] != read) &&
            (size < 4 || last[-4] != read)
          ) {
            tReplayClusters->push_back(read);
          }
        }
#endif

        // The binary holds the payload across the walk with a counted handle, as WorkOnCluster on a neighbouring
        // cluster can evict it. That call only comes on the next turn of this loop, and nothing in the walk below
        // builds, fetches or releases a cluster, so the slot's own reference keeps it alive until then; the handle's
        // add and release leave the count as it was before every WorkOnCluster either way. `sim_PathFastSearch 0`
        // takes the handle as the binary does.
        const gpg::HaStar::Cluster& slot = subcluster.mArray[clusterX + clusterZ * subcluster.mWidth];
        const std::optional<gpg::HaStar::Cluster> heldHandle =
          gpg::gAStarFastSearch ? std::nullopt : std::optional<gpg::HaStar::Cluster>(slot);
        gpg::HaStar::Cluster::Data* const data = heldHandle.has_value() ? heldHandle->mData : slot.mData;

        const std::uint32_t nodeCount = (data != nullptr) ? data->mNodeCount : 0u;
        const gpg::HaStar::Cluster::Node* const nodes = (data != nullptr) ? data->mNodes : nullptr;
        const auto* const edges = (data != nullptr) ? reinterpret_cast<const std::int8_t*>(nodes + nodeCount) : nullptr;

        std::uint32_t fromIndex = 0u;
        for (; fromIndex < nodeCount; ++fromIndex) {
          if (
            nodes[fromIndex].x == static_cast<std::uint8_t>(cellX - originX) &&
            nodes[fromIndex].z == static_cast<std::uint8_t>(cellZ - originZ)
          ) {
            break;
          }
        }
        if (fromIndex < nodeCount) {
          for (std::uint32_t toIndex = 0u; toIndex < nodeCount; ++toIndex) {
            if (toIndex == fromIndex) {
              continue;
            }

            const std::uint32_t edgeIndex = (fromIndex >= toIndex) ? toIndex + ((fromIndex * (fromIndex - 1u)) >> 1)
                                                                   : fromIndex + ((toIndex * (toIndex - 1u)) >> 1);

            // A negative bucket means the pair is unreachable inside the cluster.
            if (edges[edgeIndex] < 0) {
              continue;
            }

            const SOCellPos candidate = MakeCell(originX + nodes[toIndex].x, originZ + nodes[toIndex].z);

            // At the coarsest level there is no parent cluster left to consult.
            if (static_cast<std::uint32_t>(level) != topLevel) {
              const gpg::Rect2i parentRect =
                clusterMap.ClusterRect(candidate.x, candidate.z, static_cast<std::uint8_t>(level + 1));
              if (!(finder != nullptr ? finder->SearchWantsRect(parentRect) : traveler->ShouldSearchRect(parentRect))) {
                continue;
              }
            }

            if (finder != nullptr) {
              // A path finder's bounds test reads neither the cost nor the source cell, so it can go first and the
              // cost is only worked out for an edge that is kept.
              if (!bounds.Admits(candidate)) {
                continue;
              }
              const float cost = gpg::HaStar::Cluster::DequantizeEdgeCost(
                edges[edgeIndex], gpg::HaStar::Cluster::NodeOctileDistance(*data, fromIndex, toIndex)
              );
              outNeighbours.emplace_back(candidate, cost);
              continue;
            }

            float cost = gpg::HaStar::Cluster::DequantizeEdgeCost(
              edges[edgeIndex], gpg::HaStar::Cluster::NodeOctileDistance(*data, fromIndex, toIndex)
            );

            if (!traveler->IsInBounds(cell, candidate, &cost)) {
              continue;
            }

            outNeighbours.emplace_back(candidate, cost);
          }
        }
      }
    }
    return true;
  }

  /**
   * Address: 0x00766350 (FUN_00766350)
   *
   * What it does:
   * Offers the edges leaving `cell` at one level of the hierarchy: the
   * walkable neighbour cells at level 0, the cluster-graph edges above it.
   * False when a cluster build ran out of budget.
   */
  bool PathQueue::ImplBase::AddNeighbours(
    const SOCellPos& cell,
    const int level,
    neighbour_list& outNeighbours
  )
  {
    return (level == 0) ? AddAdjacentCells(cell, outNeighbours) : AddClusterEdges(cell, level, outNeighbours);
  }

  /**
   * Address: 0x00766280 (FUN_00766280)
   *
   * IDA signature:
   * bool __userpurge sub_766280@<al>(Moho::PathQueue::ImplBase *a1@<ebx>, Moho::SOCellPos *a2@<esi>, int a3);
   *
   * What it does:
   * Produces the candidate steps out of `cell`, coarse levels first.
   *
   * The traveler decides how coarse to start: if it still wants to search the
   * immediate neighbourhood the walk begins at level 0, otherwise it begins at
   * the top of the hierarchy. Descending stops early once the traveler loses
   * interest in the cluster around `cell`. A level only contributes when `cell`
   * sits on that level's cluster grid, since only grid-aligned cells carry
   * cluster nodes.
   */
  bool PathQueue::ImplBase::CollectNeighbours(
    const SOCellPos& cell,
    neighbour_list& outNeighbours
  )
  {
    IPathTraveler* const traveler = CurrentTraveler();
    if (traveler == nullptr) {
      return true;
    }

    const CAiPathFinder* const finder = PassFinder();
    const auto wantsRect = [finder, traveler](const gpg::Rect2i& rect) {
      return finder != nullptr ? finder->SearchWantsRect(rect) : traveler->ShouldSearchRect(rect);
    };
    gpg::HaStar::ClusterMap& clusterMap = *mClusterMap;
    const int cellX = static_cast<std::uint16_t>(cell.x);
    const int cellZ = static_cast<std::uint16_t>(cell.z);

    int level = wantsRect(clusterMap.ClusterRect(cellX, cellZ, 0u)) ? 0 : static_cast<int>(clusterMap.mNumLevels);

    for (; level >= 0; --level) {
      const int clusterMask = gpg::HaStar::sClusterSize[level] - 1;
      if ((cellX & clusterMask) != 0 && (cellZ & clusterMask) != 0) {
        continue;
      }

      if (!AddNeighbours(cell, level, outNeighbours)) {
        return false;
      }

      if (level > 0 && !wantsRect(clusterMap.ClusterRect(cellX, cellZ, static_cast<std::uint8_t>(level)))) {
        return true;
      }
    }
    return true;
  }

  /**
   * Address: 0x007661C0 (FUN_007661C0)
   *
   * IDA signature:
   * int __userpurge sub_7661C0@<eax>(Moho::SOCellPos *a1@<eax>, Moho::PathQueue::ImplBase *a2@<ecx>, int a3);
   *
   * What it does:
   * Charges one expansion against the query's budgets and decides whether the
   * search should continue, stop at the goal, or give up.
   *
   * Note the budget is spent before the goal test, so reaching the goal on the
   * final unit of budget still costs it.
   */
  PathQueue::ImplBase::Step PathQueue::ImplBase::ExpandNode(
    const SOCellPos& cell,
    neighbour_list& outNeighbours
  )
  {
    // Engine addition (sim_ParallelPathCancel): a search run ahead whose result will never be taken stops here,
    // before anything is charged (only on a sim worker; the sim thread's searches never see a flag).
    if (const std::atomic<bool>* const cancel = tAheadCancel; cancel != nullptr) [[unlikely]] {
      if (cancel->load(std::memory_order_relaxed)) {
        return Step::BudgetExhausted;
      }
    }
    --mBudget;
    ++mExpandCount;
    if (tPathStatsOn) {
      ++FLOW_Stats().searchExpansions;
    }

    if (mBudget <= 0) {
      return Step::BudgetExhausted;
    }

    const CAiPathFinder* const finder = PassFinder();
    IPathTraveler* const traveler = CurrentTraveler();
    if (
      finder != nullptr ? finder->SearchIsGoalCell(cell) : (traveler != nullptr && traveler->IsGoalCandidateCell(cell))
    ) {
      mClosestCell = cell;
      return Step::GoalReached;
    }

    // Engine addition (flow-field pathing): the cheapest open cell is one the goal's field has settled, so the rest
    // of the way is the field's; `FinishQuery` appends it.
    if (float fieldCost = 0.0f; tFlowPassField != nullptr && tFlowPassField->SettledCost(cell, fieldCost)) {
      mClosestCell = cell;
      tFlowPassJoined = true;
      return Step::GoalReached;
    }

    if (mExpandCount > mPathCap) {
      return Step::PathCapExceeded;
    }

    return CollectNeighbours(cell, outNeighbours) ? Step::Continue : Step::BudgetExhausted;
  }

  struct PathQueue::Impl
  {
    /**
     * Address: 0x00765B20 (FUN_00765B20, ??0Impl@PathQueue@Moho@@QAE@@Z_0)
     * Mangled: ??0Impl@PathQueue@Moho@@QAE@@Z_0
     *
     * What it does:
     * Null owner, empty pending list (self-linked at +0x04), then the
     * `ImplBase` at +0x0C.
     */
    Impl();

    /**
     * Address: 0x00768A10 (FUN_00768A10)
     *
     * What it does:
     * Loads the owner, the pending travelers and the in-flight one, then puts
     * the in-flight traveler back at the front of the pending list.
     */
    void MemberDeserialize(gpg::ReadArchive* archive);

    /**
     * Address: 0x00768AD0 (FUN_00768AD0)
     *
     * What it does:
     * Saves the owner as an unowned pointer, then both traveler lists.
     */
    void MemberSerialize(gpg::WriteArchive* archive) const;

    // The `PathTables` this queue searches: `BeginQuery` picks each
    // traveler's cluster map out of it (`[[owner] + 0x1C][footprintIndex]`).
    PathTables* mOwner;                          // +0x00
    gpg::DList<IPathTraveler> mPendingTravelers; // +0x04
    ImplBase mBase;                              // +0x0C
  };

  SCFA_LAYOUT_ASSERT(sizeof(PathQueue::Impl) == 0x88, "PathQueue::Impl size must be 0x88");
  SCFA_LAYOUT_ASSERT(offsetof(PathQueue::Impl, mOwner) == 0x00, "PathQueue::Impl::mOwner offset must be 0x00");
  SCFA_LAYOUT_ASSERT(offsetof(PathQueue::Impl, mBase) == 0x0C, "PathQueue::Impl::mBase offset must be 0x0C");

  namespace
  {
    /**
     * Address: 0x00766970 (FUN_00766970, Moho::PathQueueSerializer::Deserialize)
     *
     * What it does:
     * Reflection load callback: `PathQueue::MemberDeserialize` (0x0076AD40),
     * the archive handed over in EBX.
     */
    void PathQueueSerializerDeserialize(
      gpg::ReadArchive* const archive,
      void* const objectPtr,
      const int,
      gpg::RRef* const
    )
    {
      static_cast<PathQueue*>(objectPtr)->MemberDeserialize(archive);
    }

    /**
     * Address: 0x00766980 (FUN_00766980, Moho::PathQueueSerializer::Serialize)
     *
     * What it does:
     * Reflection save callback: `PathQueue::MemberSerialize`, inlined.
     */
    void PathQueueSerializerSerialize(
      gpg::WriteArchive* const archive,
      void* const objectPtr,
      const int,
      gpg::RRef* const
    )
    {
      static_cast<const PathQueue*>(objectPtr)->MemberSerialize(archive);
    }

    /**
     * VFTABLE: 0x00E35FC0 (`??_7PathQueueSerializer@Moho@@6B@`)
     * Also installed as: 0x00E35FC8 (`??_7?$SerSaveLoadHelper@VPathQueue@Moho@@@gpg@@6B@`)
     *
     * Demangled: gpg::SerSaveLoadHelper<class Moho::PathQueue>
     *
     * Binary layout: vtable@0x00 (`gpg::SerHelperBase`), intrusive link pair
     * @0x04-0x0B (`moho::TDatListItem`, inherited via `SerHelperBase`),
     * load/save callback lanes@0x0C-0x13. Total 0x14 bytes, matching every
     * sibling `SerHelperBase`-derived serializer in this codebase
     * (`CUnitCarrierRetrieveSerializerHelper`, `SPathNeighborSerializer`, ...).
     *
     * Investigation note (2026-08-25): this class replaces a prior hand-rolled
     * `PathQueueSerializerHelper` POD whose `register_PathQueueSerializer`
     * manually self-linked an intrusive node instead of deriving
     * `gpg::SerHelperBase` (so it never spliced into the real
     * `sNewHelpers` pending list), and which bound `serLoadFunc_`/
     * `serSaveFunc_` at *construction* time. The raw disassembly proves
     * 0x00BDC920 (construction) and 0x00767080 (the vtable-slot-0 `Init()`
     * body, dispatched later by `gpg::SerHelperBase::InitNewHelpers`) are two
     * distinct functions -- see
     * decomp/recovery/reports/by-source/src/gpg/core/containers/ArchiveSerialization.cpp.reconstruction.md.
     */
    class PathQueueSerializerHelper : public gpg::SerHelperBase
    {
    public:
      /**
       * Address: 0x00BDC920 (FUN_00BDC920, register_PathQueueSerializer,
       * dynamic initializer for the global `PathQueueSerializer` singleton)
       *
       * What it does:
       * Default-constructs the `gpg::SerHelperBase` base (self-links `this`
       * and splices it into the process-global `sNewHelpers` pending list),
       * then binds the deserialize/serialize callback fields and installs
       * process-exit cleanup.
       */
      PathQueueSerializerHelper();

      /**
       * Address: 0x00C01AB0 (FUN_00C01AB0, dynamic atexit destructor for `gPathQueueSerializerHelper`)
       *
       * What it does:
       * Unlinks this helper node from the serializer-helper list (the
       * `TDatListItem` base destructor). The compiler registers it with
       * `atexit` from the global's dynamic initializer (0x00BDC920).
       * `FUN_007669F0` and `FUN_00766A20` are
       * unreferenced out-of-line copies of the same body.
       */
      ~PathQueueSerializerHelper() = default;

      /**
       * Address: 0x00767080 (FUN_00767080, gpg::SerSaveLoadHelper<Moho::PathQueue>::Init)
       *
       * What it does:
       * Resolves `PathQueue` RTTI and installs this helper's load/save
       * callbacks into the reflected type descriptor.
       */
      void Init() override;

    public:
      gpg::RType::load_func_t mLoadCallback;
      gpg::RType::save_func_t mSaveCallback;
    };
    SCFA_LAYOUT_ASSERT(
      offsetof(PathQueueSerializerHelper, mLoadCallback) == 0x0C,
      "PathQueueSerializerHelper::mLoadCallback offset must be 0x0C"
    );
    SCFA_LAYOUT_ASSERT(
      offsetof(PathQueueSerializerHelper, mSaveCallback) == 0x10,
      "PathQueueSerializerHelper::mSaveCallback offset must be 0x10"
    );
    SCFA_LAYOUT_ASSERT(sizeof(PathQueueSerializerHelper) == 0x14, "PathQueueSerializerHelper size must be 0x14");

    PathQueueSerializerHelper gPathQueueSerializerHelper;

    PathQueueSerializerHelper::PathQueueSerializerHelper()
      : mLoadCallback(&PathQueueSerializerDeserialize)
      , mSaveCallback(&PathQueueSerializerSerialize)
    {}

    /**
     * Address: 0x00767080 (FUN_00767080, gpg::SerSaveLoadHelper<Moho::PathQueue>::Init)
     *
     * What it does:
     * Resolves `PathQueue` RTTI (via the cached `PathQueue::sType`, falling
     * back to `gpg::LookupRType(typeid(PathQueue))` on a cache miss) and
     * binds this helper's load/save callbacks into the reflected type
     * descriptor. Dispatched by `gpg::SerHelperBase::InitNewHelpers` when
     * this helper is drained from the pending list (vtable slot 0).
     */
    void PathQueueSerializerHelper::Init()
    {
      gpg::RType* type = moho::PathQueue::sType;
      if (type == nullptr) {
        type = gpg::LookupRType(typeid(moho::PathQueue));
        moho::PathQueue::sType = type;
      }

      GPG_ASSERT(type->serLoadFunc_ == nullptr);
      type->serLoadFunc_ = mLoadCallback;
      GPG_ASSERT(type->serSaveFunc_ == nullptr);
      type->serSaveFunc_ = mSaveCallback;
    }

    /**
     * Address: 0x00767900 (FUN_00767900, Moho::PathQueueTypeInfo::Delete)
     *
     * What it does:
     * `delete` of a reflected `PathQueue`, its destructor inlined.
     */
    void DeletePathQueueRefCallback(
      void* const objectStorage
    )
    {
      delete static_cast<PathQueue*>(objectStorage);
    }

    /**
     * Address: 0x00767990 (FUN_00767990, Moho::PathQueueTypeInfo::Destruct)
     *
     * What it does:
     * Destroys a `PathQueue` in place: its `Impl` is deleted and the pointer
     * left as it was.
     */
    void DestructPathQueueRefCallback(
      void* const objectStorage
    )
    {
      static_cast<PathQueue*>(objectStorage)->~PathQueue();
    }

    /**
     * Address: 0x007678C0 (FUN_007678C0, Moho::PathQueueTypeInfo::NewRef)
     *
     * What it does:
     * `new PathQueue` - empty, no `Impl` - as a reflected reference.
     */
    [[nodiscard]] gpg::RRef NewPathQueueRefCallback()
    {
      gpg::RRef objectRef{};
      objectRef = gpg::MakeRRef<moho::PathQueue>(new PathQueue());
      return objectRef;
    }

    /**
     * Address: 0x00767950 (FUN_00767950, Moho::PathQueueTypeInfo::CtrRef)
     *
     * What it does:
     * Constructs an empty `PathQueue` in caller storage, as a reflected
     * reference.
     */
    [[nodiscard]] gpg::RRef ConstructPathQueueRefCallback(
      void* const objectStorage
    )
    {
      gpg::RRef objectRef{};
      objectRef = gpg::MakeRRef<moho::PathQueue>(::new (objectStorage) PathQueue());
      return objectRef;
    }

    /**
     * Address: 0x00767A50 (FUN_00767A50, Moho::PathQueueImplTypeInfo::Delete)
     *
     * What it does:
     * `delete` of a reflected `PathQueue::Impl`.
     */
    void DeletePathQueueImplRefCallback(
      void* const objectStorage
    )
    {
      delete static_cast<PathQueue::Impl*>(objectStorage);
    }

    /**
     * Address: 0x00767B00 (FUN_00767B00, Moho::PathQueueImplTypeInfo::Destruct)
     *
     * What it does:
     * Destroys a `PathQueue::Impl` in place, leaving its storage.
     */
    void DestructPathQueueImplRefCallback(
      void* const objectStorage
    )
    {
      static_cast<PathQueue::Impl*>(objectStorage)->~Impl();
    }

    /**
     * Address: 0x007679D0 (FUN_007679D0, Moho::PathQueueImplTypeInfo::NewRef)
     *
     * What it does:
     * `new PathQueue::Impl` as a reflected reference.
     */
    [[nodiscard]] gpg::RRef NewPathQueueImplRefCallback()
    {
      return gpg::MakeRRef(new PathQueue::Impl());
    }

    /**
     * Address: 0x00767A90 (FUN_00767A90, Moho::PathQueueImplTypeInfo::CtrRef)
     *
     * What it does:
     * Constructs a `PathQueue::Impl` in caller storage, as a reflected
     * reference.
     */
    [[nodiscard]] gpg::RRef ConstructPathQueueImplRefCallback(
      void* const objectStorage
    )
    {
      return gpg::MakeRRef(::new (objectStorage) PathQueue::Impl());
    }

    /**
     * Address: 0x00767030 (FUN_00767030)
     *
     * What it does:
     * Binds `PathQueue` reflection lifecycle callbacks (`new/ctor/delete/dtr`)
     * into one destination `gpg::RType` lane.
     */
    [[nodiscard]] gpg::RType* BindPathQueueTypeInfoLifecycleCallbacks(
      gpg::RType* const typeInfo
    ) noexcept
    {
      return gpg::BindRTypeLifecycleCallbacks(
        typeInfo,
        &NewPathQueueRefCallback,
        &ConstructPathQueueRefCallback,
        &DeletePathQueueRefCallback,
        &DestructPathQueueRefCallback
      );
    }

    /**
     * Address: 0x007670F0 (FUN_007670F0)
     *
     * What it does:
     * Binds `PathQueue::Impl` reflection lifecycle callbacks
     * (`new/ctor/delete/dtr`) into one destination `gpg::RType` lane.
     */
    [[nodiscard]] gpg::RType* BindPathQueueImplTypeInfoLifecycleCallbacks(
      gpg::RType* const typeInfo
    ) noexcept
    {
      return gpg::BindRTypeLifecycleCallbacks(
        typeInfo,
        &NewPathQueueImplRefCallback,
        &ConstructPathQueueImplRefCallback,
        &DeletePathQueueImplRefCallback,
        &DestructPathQueueImplRefCallback
      );
    }

    /**
     * Address: 0x00766BB0 (FUN_00766BB0, Moho::PathQueueImplSerializer::Deserialize)
     *
     * What it does:
     * Reflection load callback: `PathQueue::Impl::MemberDeserialize`
     * (0x00768A10), the object in EAX and the archive in ECX.
     */
    void PathQueueImplSerializerDeserialize(
      gpg::ReadArchive* const archive,
      void* const objectPtr,
      const int,
      gpg::RRef* const
    )
    {
      static_cast<PathQueue::Impl*>(objectPtr)->MemberDeserialize(archive);
    }

    /**
     * Address: 0x00766BC0 (FUN_00766BC0, Moho::PathQueueImplSerializer::Serialize)
     *
     * What it does:
     * Reflection save callback: `PathQueue::Impl::MemberSerialize`
     * (0x00768AD0), the object in EAX and the archive in EBX.
     */
    void PathQueueImplSerializerSerialize(
      gpg::WriteArchive* const archive,
      void* const objectPtr,
      const int,
      gpg::RRef* const
    )
    {
      static_cast<const PathQueue::Impl*>(objectPtr)->MemberSerialize(archive);
    }

    /**
     * VFTABLE: 0x00E36000 (`??_7PathQueueImplSerializer@Moho@@6B@`)
     *
     * Demangled: gpg::SerSaveLoadHelper<struct Moho::PathQueue::Impl>
     * (IDA symbol: `gpg::SerSaveLoadHelper_PathQueue_Impl::Init`)
     *
     * Binary layout: vtable@0x00 (`gpg::SerHelperBase`), intrusive link pair
     * @0x04-0x0B (`moho::TDatListItem`, inherited via `SerHelperBase`),
     * load/save callback lanes@0x0C-0x13. Total 0x14 bytes, matching every
     * sibling `SerHelperBase`-derived serializer in this codebase.
     *
     * The binary stores the address of the save callback (via the 0x00766BC0
     * calling-convention thunk over 0x00768AD0) and the load callback (via
     * the 0x00766BB0 trampoline over 0x00768A10) into this helper's
     * save/load lanes; `Init()` (0x00767140) then copies them into the
     * reflected `Moho::PathQueue::Impl` type's `serSaveFunc_` /
     * `serLoadFunc_` slots. Taking the address of both callbacks in the
     * constructor below is the source-level invocation (evidence class 2,
     * function-pointer table) that keeps them linked into the engine binary.
     *
     * Investigation note (2026-08-25): this class replaces a prior
     * `InstallPathQueueImplSerializerCallbacks` free function operating on a
     * raw a deleted overlay POD (never a real
     * `gpg::SerHelperBase`, so never spliced into `sNewHelpers`, so never
     * actually dispatched -- the free function that would have invoked it
     * directly, `InstallPathQueueImplSerializerLifecycleCallbacks`, was
     * itself `[[maybe_unused]]` and uncalled). The `Init()` body below is
     * unchanged from that free function's logic, which already matched the
     * raw disassembly at 0x00767140 (typeid-cached `gpg::LookupRType`
     * lookup, not `REF_FindTypeNamed`) -- only the wiring mechanism was
     * wrong. See
     * decomp/recovery/reports/by-source/src/gpg/core/containers/ArchiveSerialization.cpp.reconstruction.md.
     */
    class PathQueueImplSerializerHelper : public gpg::SerHelperBase
    {
    public:
      /**
       * Address: 0x00BDC980 (FUN_00BDC980, register_PathQueueImplSerializer,
       * dynamic initializer for the global `PathQueueImplSerializer` singleton)
       *
       * What it does:
       * Default-constructs the `gpg::SerHelperBase` base (self-links `this`
       * and splices it into the process-global `sNewHelpers` pending list),
       * then binds the deserialize/serialize callback fields and installs
       * process-exit cleanup.
       */
      PathQueueImplSerializerHelper();

      /**
       * Address: 0x00C01B40 (FUN_00C01B40, dynamic atexit destructor for `gPathQueueImplSerializerHelper`)
       *
       * What it does:
       * Unlinks this helper node from the serializer-helper list (the
       * `TDatListItem` base destructor). The compiler registers it with
       * `atexit` from the global's dynamic initializer (0x00BDC980).
       * `FUN_00766C00` and `FUN_00766C30` are
       * unreferenced out-of-line copies of the same body.
       */
      ~PathQueueImplSerializerHelper() = default;

      /**
       * Address: 0x00767140 (FUN_00767140, gpg::SerSaveLoadHelper<Moho::PathQueue::Impl>::Init)
       *
       * What it does:
       * Resolves `PathQueue::Impl` RTTI and installs this helper's load/save
       * callbacks into the reflected type descriptor.
       */
      void Init() override;

    public:
      gpg::RType::load_func_t mLoadCallback;
      gpg::RType::save_func_t mSaveCallback;
    };
    SCFA_LAYOUT_ASSERT(
      offsetof(PathQueueImplSerializerHelper, mLoadCallback) == 0x0C,
      "PathQueueImplSerializerHelper::mLoadCallback offset must be 0x0C"
    );
    SCFA_LAYOUT_ASSERT(
      offsetof(PathQueueImplSerializerHelper, mSaveCallback) == 0x10,
      "PathQueueImplSerializerHelper::mSaveCallback offset must be 0x10"
    );
    SCFA_LAYOUT_ASSERT(
      sizeof(PathQueueImplSerializerHelper) == 0x14,
      "PathQueueImplSerializerHelper size must be 0x14"
    );

    PathQueueImplSerializerHelper gPathQueueImplSerializerHelper;

    PathQueueImplSerializerHelper::PathQueueImplSerializerHelper()
      : mLoadCallback(&PathQueueImplSerializerDeserialize)
      , mSaveCallback(&PathQueueImplSerializerSerialize)
    {}

    /**
     * Address: 0x00767140 (FUN_00767140, gpg::SerSaveLoadHelper<Moho::PathQueue::Impl>::Init)
     *
     * What it does:
     * Resolves reflected type metadata for `PathQueue::Impl` (via a cached
     * `sType` singleton, lazy `gpg::LookupRType(typeid(PathQueue::Impl))`)
     * and installs this helper's load/save callbacks into it. Dispatched by
     * `gpg::SerHelperBase::InitNewHelpers` when this helper is drained from
     * the pending list (vtable slot 0).
     */
    void PathQueueImplSerializerHelper::Init()
    {
      static gpg::RType* type = nullptr;
      if (type == nullptr) {
        type = gpg::LookupRType(typeid(PathQueue::Impl));
      }

      if (type->serLoadFunc_ != nullptr) {
        gpg::HandleAssertFailure("!type->mSerLoadFunc", 84, kSerializationHeaderPath);
      }

      const bool saveWasNull = type->serSaveFunc_ == nullptr;
      type->serLoadFunc_ = mLoadCallback;

      if (!saveWasNull) {
        gpg::HandleAssertFailure("!type->mSerSaveFunc", 87, kSerializationHeaderPath);
      }

      type->serSaveFunc_ = mSaveCallback;
    }

    class PathQueueTypeInfo final : public gpg::RType
    {
    public:
      /**
       * Address: 0x007668B0 (FUN_007668B0, Moho::PathQueueTypeInfo::GetName)
       */
      [[nodiscard]] const char* GetName() const override
      {
        return "PathQueue";
      }

      /**
       * Address: 0x00766870 (FUN_00766870, Moho::PathQueueTypeInfo::Init)
       */
      void Init() override
      {
        size_ = sizeof(PathQueue);
        (void)BindPathQueueTypeInfoLifecycleCallbacks(this);
        gpg::RType::Init();
        Finish();
      }
    };

    class PathQueueImplTypeInfo final : public gpg::RType
    {
    public:
      /**
       * Address: 0x00766AF0 (FUN_00766AF0, Moho::PathQueueImplTypeInfo::GetName)
       */
      [[nodiscard]] const char* GetName() const override
      {
        return "PathQueueImpl";
      }

      /**
       * Address: 0x00766AB0 (FUN_00766AB0, Moho::PathQueueImplTypeInfo::Init)
       */
      void Init() override
      {
        size_ = sizeof(PathQueue::Impl);
        (void)BindPathQueueImplTypeInfoLifecycleCallbacks(this);
        gpg::RType::Init();
        Finish();
      }
    };
  } // namespace

  /**
   * Address: 0x00768A10 (FUN_00768A10)
   *
   * IDA signature:
   * int *__usercall sub_768A10@<eax>(gpg::ReadArchive *this@<ecx>, int a2@<eax>);
   *
   * What it does:
   * The inverse of `MemberSerialize`:
   *   1) the tracked `PathTables*` owner (+0x00);
   *   2) the pending travelers (`mPendingTravelers`, +0x04) as a
   *      `gpg::DList<Moho::IPathTraveler,void>`;
   *   3) the in-flight traveler (`mBase.mTraveler`, +0x58), the same type;
   *   4) the in-flight traveler back to the front of the pending list, so the
   *      interrupted query restarts first.
   *
   * The list type is resolved once into a function-local cache, and every read
   * gets a fresh zeroed owner reference, as in the binary. The spliced ring's
   * first node that the binary leaves in EAX is discarded by its caller.
   */
  void PathQueue::Impl::MemberDeserialize(
    gpg::ReadArchive* const archive
  )
  {
    gpg::RRef ownerRef{};
    archive->ReadPointer(&mOwner, &ownerRef);

    static gpg::RType* dlistType = nullptr;
    if (dlistType == nullptr) {
      dlistType = gpg::LookupRType(typeid(gpg::DList<IPathTraveler, void>));
    }

    gpg::RRef pendingOwner{};
    archive->Read(dlistType, &mPendingTravelers, pendingOwner);

    if (dlistType == nullptr) {
      dlistType = gpg::LookupRType(typeid(gpg::DList<IPathTraveler, void>));
    }

    gpg::RRef travelerOwner{};
    archive->Read(dlistType, &mBase.mTraveler, travelerOwner);

    if (moho::gSimExactArchive.load(std::memory_order_relaxed)) {
      mBase.LoadExact(archive, *mOwner);
      return;
    }

    // The in-flight traveler goes back to the front of the pending list
    // (0x00768AA8), so the query restarts first.
    mPendingTravelers.splice_front(mBase.mTraveler);
  }

  /**
   * Address: 0x00768AD0 (FUN_00768AD0)
   *
   * IDA signature:
   * void __usercall sub_768AD0(Moho::PathQueue::Impl *a1@<eax>, BinaryWriteArchive *a2@<ebx>);
   *
   * What it does:
   * Saves the owning `PathTables*` as an unowned tracked pointer, then the
   * pending travelers (+0x04) and the in-flight traveler (`mBase.mTraveler`,
   * +0x58) as `gpg::DList<Moho::IPathTraveler,void>` values. The list type is
   * resolved once into a function-local cache and every write gets a fresh
   * zeroed owner reference, as in the binary.
   */
  void PathQueue::Impl::MemberSerialize(
    gpg::WriteArchive* const archive
  ) const
  {
    gpg::RRef ownerRef{};
    archive->WritePointer<moho::PathTables>(mOwner, gpg::TrackedPointerState::Unowned, ownerRef);

    static gpg::RType* dlistType = nullptr;
    if (dlistType == nullptr) {
      dlistType = gpg::LookupRType(typeid(gpg::DList<IPathTraveler, void>));
    }

    gpg::RRef pendingOwner{};
    archive->Write(dlistType, &mPendingTravelers, pendingOwner);

    if (dlistType == nullptr) {
      dlistType = gpg::LookupRType(typeid(gpg::DList<IPathTraveler, void>));
    }

    gpg::RRef travelerOwner{};
    archive->Write(dlistType, &mBase.mTraveler, travelerOwner);

    if (moho::gSimExactArchive.load(std::memory_order_relaxed)) {
      const_cast<ImplBase&>(mBase).SaveExact(archive, *mOwner);
    }
  }

  void PathQueue::ImplBase::SaveExact(
    gpg::WriteArchive* const archive,
    const PathTables& owner
  )
  {
    archive->WriteInt(owner.FootprintOfClusterMap(mClusterMap));
    archive->WriteShort(mClosestCell.x);
    archive->WriteShort(mClosestCell.z);
    archive->WriteFloat(mClosestDistance);
    archive->WriteInt(mBudget);
    archive->WriteInt(mExpandCount);
    archive->WriteInt(mPathCap);

    // Nothing is in flight between queries, and BeginQuery starts the next one clean.
    const bool inFlight = !mTraveler.empty();
    archive->WriteBool(inFlight);
    if (!inFlight) {
      return;
    }

    std::uint32_t nodeCount = 0;
    mNodes.ForEach([&nodeCount](const node_type&) {
      ++nodeCount;
    });
    archive->WriteUInt(nodeCount);
    mNodes.ForEach([archive](const node_type& node) {
      archive->WriteShort(node.mCell.x);
      archive->WriteShort(node.mCell.z);
      archive->WriteInt(std::to_underlying(node.mState));
      archive->WriteBool(node.mParent != nullptr);
      if (node.mParent != nullptr) {
        archive->WriteShort(node.mParent->mCell.x);
        archive->WriteShort(node.mParent->mCell.z);
      }
      archive->WriteFloat(node.mCost);
      archive->WriteFloat(node.mEstimate);
      archive->WriteInt(node.mHandle);
    });

    const auto& entries = mOpen.Entries();
    archive->WriteUInt(static_cast<std::uint32_t>(entries.size()));
    for (const auto& entry : entries) {
      archive->WriteFloat(entry.mPriority);
      archive->WriteShort(entry.mNode->mCell.x);
      archive->WriteShort(entry.mNode->mCell.z);
      archive->WriteInt(entry.mHandle);
    }

    const auto& indexByHandle = mOpen.IndexByHandle();
    archive->WriteUInt(static_cast<std::uint32_t>(indexByHandle.size()));
    for (const std::int32_t index : indexByHandle) {
      archive->WriteInt(index);
    }
    archive->WriteInt(mOpen.FreeHandle());
  }

  void PathQueue::ImplBase::LoadExact(
    gpg::ReadArchive* const archive,
    const PathTables& owner
  )
  {
    std::int32_t footprint = -1;
    archive->ReadInt(&footprint);
    mClusterMap = footprint >= 0 ? owner.ClusterMapForFootprint(footprint) : nullptr;
    archive->ReadShort(&mClosestCell.x);
    archive->ReadShort(&mClosestCell.z);
    archive->ReadFloat(&mClosestDistance);
    archive->ReadInt(&mBudget);
    archive->ReadInt(&mExpandCount);
    archive->ReadInt(&mPathCap);

    bool inFlight = false;
    archive->ReadBool(&inFlight);
    if (!inFlight) {
      return;
    }

    struct SParentLink
    {
      node_type* mNode;
      SOCellPos mParent;
    };
    std::vector<SParentLink> parents;

    std::uint32_t nodeCount = 0;
    archive->ReadUInt(&nodeCount);
    for (std::uint32_t index = 0; index < nodeCount; ++index) {
      SOCellPos cell{};
      archive->ReadShort(&cell.x);
      archive->ReadShort(&cell.z);

      node_type& node = FindOrCreateNode(cell);
      std::int32_t state = 0;
      archive->ReadInt(&state);
      node.mState = static_cast<gpg::AStarNodeState>(state);

      bool hasParent = false;
      archive->ReadBool(&hasParent);
      if (hasParent) {
        SParentLink link{&node, SOCellPos{}};
        archive->ReadShort(&link.mParent.x);
        archive->ReadShort(&link.mParent.z);
        parents.push_back(link);
      }
      archive->ReadFloat(&node.mCost);
      archive->ReadFloat(&node.mEstimate);
      archive->ReadInt(&node.mHandle);
    }
    for (const SParentLink& link : parents) {
      link.mNode->mParent = &FindOrCreateNode(link.mParent);
    }

    std::uint32_t entryCount = 0;
    archive->ReadUInt(&entryCount);
    for (std::uint32_t index = 0; index < entryCount; ++index) {
      heap_type::Entry entry{};
      archive->ReadFloat(&entry.mPriority);
      SOCellPos cell{};
      archive->ReadShort(&cell.x);
      archive->ReadShort(&cell.z);
      entry.mNode = &FindOrCreateNode(cell);
      archive->ReadInt(&entry.mHandle);
      mOpen.AppendRestored(entry);
    }

    std::uint32_t indexCount = 0;
    archive->ReadUInt(&indexCount);
    for (std::uint32_t index = 0; index < indexCount; ++index) {
      std::int32_t value = 0;
      archive->ReadInt(&value);
      mOpen.AppendRestoredIndex(value);
    }
    std::int32_t freeHandle = -1;
    archive->ReadInt(&freeHandle);
    mOpen.SetFreeHandle(freeHandle);
  }

  /**
   * Address: 0x00766810 (FUN_00766810)
   *
   * What it does:
   * Constructs and preregisters the reflected type-info object for
   * `moho::PathQueue`.
   */
  [[nodiscard]] gpg::RType* RegisterPathQueueTypeInfo()
  {
    static PathQueueTypeInfo typeInfo;
    gpg::PreRegisterRType(typeid(PathQueue), &typeInfo);
    return &typeInfo;
  }

  /**
   * Address: 0x00766A50 (FUN_00766A50)
   *
   * What it does:
   * Constructs and preregisters the reflected type-info object for
   * `moho::PathQueue::Impl`.
   */
  [[nodiscard]] gpg::RType* RegisterPathQueueImplTypeInfo()
  {
    static PathQueueImplTypeInfo typeInfo;
    gpg::PreRegisterRType(typeid(PathQueue::Impl), &typeInfo);
    return &typeInfo;
  }

  namespace
  {
    struct PathQueueTypeInfoBootstrap
    {
      PathQueueTypeInfoBootstrap()
      {
        (void)RegisterPathQueueTypeInfo();
        (void)RegisterPathQueueImplTypeInfo();
      }
    };

    [[maybe_unused]] PathQueueTypeInfoBootstrap gPathQueueTypeInfoBootstrap;
  } // namespace

  struct OccupySourceBinding final : public gpg::HaStar::IOccupationSource
  {
    COGrid* mGrid;               // +0x04
    SNamedFootprint* mFootprint; // +0x08

    /**
     * Address: 0x0076B750 (FUN_0076B750, ??0OccupySourceBinding@Moho@@QAE@@Z_0)
     *
     * What it does:
     * Initializes one path occupation-source binding with null grid and
     * null footprint owners.
     */
    OccupySourceBinding();

    /**
     * Address: 0x0076B760 (FUN_0076B760, ??0OccupySourceBinding@Moho@@QAE@@Z_1)
     *
     * What it does:
     * Initializes one path occupation-source binding with explicit grid and
     * footprint owners.
     */
    OccupySourceBinding(COGrid* grid, SNamedFootprint* footprint);

    /**
     * Address: 0x0076CB50 (FUN_0076CB50, ??0OccupySourceBinding@Moho@@QAE@@Z)
     *
     * What it does:
     * Copy-constructs one path occupation-source binding owner pair.
     */
    OccupySourceBinding(const OccupySourceBinding& other);
    OccupySourceBinding& operator=(const OccupySourceBinding&) = default;

    /**
     * Address: 0x0076B770 (FUN_0076B770, Moho::OccupySourceBinding::GetOccupyData)
     *
     * What it does:
     * Builds one 9-lane HaStar occupation mask neighborhood for the supplied
     * world cell using footprint occupancy filtering.
     */
    void GetOccupationData(int worldX, int worldY, gpg::HaStar::OccupationData& outData) override;
  };

  SCFA_LAYOUT_ASSERT(sizeof(OccupySourceBinding) == 0x0C, "OccupySourceBinding size must be 0x0C");
  SCFA_LAYOUT_ASSERT(offsetof(OccupySourceBinding, mGrid) == 0x04, "OccupySourceBinding::mGrid offset must be 0x04");
  SCFA_LAYOUT_ASSERT(
    offsetof(OccupySourceBinding, mFootprint) == 0x08,
    "OccupySourceBinding::mFootprint offset must be 0x08"
  );

  /**
   * `Moho::PathTables::Impl`: one occupancy source and one cluster map per
   * footprint, every map sharing one cluster cache.
   */
  struct PathTables::Impl
  {
    /**
     * Address: 0x0076BA40 (FUN_0076BA40, ??0Impl@PathTables@Moho@@QAE@@Z)
     *
     * What it does:
     * Empty source and map vectors, then a fresh cluster cache.
     */
    Impl();

    /**
     * Address: 0x0076CF30 (FUN_0076CF30, ??1Impl@PathTables@Moho@@QAE@@Z)
     *
     * What it does:
     * Releases the cluster cache, then the map and source vectors' storage.
     */
    ~Impl();

    std::int32_t mWidth;                      // +0x00
    std::int32_t mHeight;                     // +0x04
    fa::vector<OccupySourceBinding> mSources; // +0x08
    fa::vector<ClusterMap*> mMaps;            // +0x18
    gpg::HaStar::ClusterCache mClusterCache;  // +0x28
  };

  SCFA_LAYOUT_ASSERT(sizeof(PathTables::Impl) == 0x30, "PathTables::Impl size must be 0x30");
  SCFA_LAYOUT_ASSERT(offsetof(PathTables::Impl, mSources) == 0x08, "PathTables::Impl::mSources offset must be 0x08");
  SCFA_LAYOUT_ASSERT(offsetof(PathTables::Impl, mMaps) == 0x18, "PathTables::Impl::mMaps offset must be 0x18");
  SCFA_LAYOUT_ASSERT(
    offsetof(PathTables::Impl, mClusterCache) == 0x28,
    "PathTables::Impl::mClusterCache offset must be 0x28"
  );
} // namespace moho

namespace
{
  bool gGenPathWarmupPending = true;

  [[nodiscard]] bool IsGenPathEnabled()
  {
#if SCFA_PLATFORM_WINDOWS
    const char* const commandLine = ::GetCommandLineA();
    return commandLine && std::strstr(commandLine, "/genpath");
#else
    return false;
#endif
  }
} // namespace

namespace moho
{
  /**
   * Address: 0x00765B20 (FUN_00765B20, ??0Impl@PathQueue@Moho@@QAE@@Z_0)
   * Mangled: ??0Impl@PathQueue@Moho@@QAE@@Z_0
   *
   * What it does:
   * Null owner, empty pending list (self-linked at +0x04), then the
   * `ImplBase` at +0x0C.
   */
  PathQueue::Impl::Impl()
    : mOwner(nullptr)
  {}

#if SCFA_ARCH_64BIT
  /// Engine addition (sim_PathReplay): a queue's search state goes away; what was recorded of its search in flight too.
  void PATH_ReplayForgetQueue(const void* impl);
#endif

  /**
   * Address: 0x00765D30 (FUN_00765D30, ??0PathQueue@Moho@@QA@Z)
   *
   * What it does:
   * Allocates the `Impl`, then records the `PathTables` it searches.
   */
  PathQueue::PathQueue(
    PathTables* const owner
  )
    : mImpl(new Impl())
  {
    mImpl->mOwner = owner;
  }

  PathQueue::~PathQueue()
  {
#if SCFA_ARCH_64BIT
    PATH_ReplayForgetQueue(mImpl.get()); // engine addition (sim_PathReplay)
#endif
    FLOW_ReleaseCache(this);
    // The first queue to go (its army's, as the session ends) reports every queue's totals; the rest have none.
    FLOW_LogStats("session end");
  }

  /**
   * Address: 0x0076AD40 (FUN_0076AD40)
   *
   * IDA signature:
   * void __usercall sub_76AD40(int* slot@<eax>, gpg::ReadArchive* archive@<ebx>);
   *
   * What it does:
   * Reads the owned `Impl` and installs it; the `Impl` it replaces is deleted
   * after the store, which is `scoped_ptr::reset`.
   */
  void PathQueue::MemberDeserialize(
    gpg::ReadArchive* const archive
  )
  {
    Impl* loaded = nullptr;
    const gpg::RRef owner{};
    (void)archive->ReadPointerOwned(&loaded, &owner);
#if SCFA_ARCH_64BIT
    PATH_ReplayForgetQueue(mImpl.get()); // engine addition (sim_PathReplay)
#endif
    mImpl.reset(loaded);
    // Engine addition (flow-field pathing): the fields belonged to the queue as it was.
    FLOW_ReleaseCache(this);
  }

  /**
   * What it does:
   * Writes the `Impl` as an owned tracked pointer. Inlined into
   * `PathQueueSerializer::Serialize` (0x00766980), which builds the
   * reference through `gpg::MakeRRef<Impl>` (0x0076A5F0).
   */
  void PathQueue::MemberSerialize(
    gpg::WriteArchive* const archive
  ) const
  {
    const gpg::RRef owner{};
    archive->WritePointer(mImpl.get(), gpg::TrackedPointerState::Owned, owner);
  }

  /**
   * Address: 0x00765FE0 (FUN_00765FE0)
   *
   * IDA signature:
   * void __userpurge sub_765FE0(Moho::PathQueue::ImplBase *a1@<eax>, Moho::CAiPathFinder *a2@<edi>, int a3);
   *
   * What it does:
   * Starts a query for `traveler`: clears the previous search, picks the
   * cluster map matching the traveler's footprint, moves the traveler out of
   * the pending ring into the active slot, and seeds the search at its anchor
   * cell.
   */
  namespace
  {
    // Engine addition, flow-field pathing: the near-goal search cap, 200 + 32 * distance^2 expansions.
    constexpr std::int32_t kNearGoalCapBase = 200;
    constexpr std::int32_t kNearGoalCapPerCellSq = 32;
  } // namespace

  void PathQueue::ImplBase::BeginQuery(
    IPathTraveler& traveler,
    PathTables& owner
  )
  {
    BeginQueryState(traveler, owner, true);
  }

  void PathQueue::ImplBase::BeginQueryAhead(
    IPathTraveler& traveler,
    PathTables& owner
  )
  {
    BeginQueryState(traveler, owner, false);
  }

  void PathQueue::ImplBase::BeginQueryState(
    IPathTraveler& traveler,
    PathTables& owner,
    const bool linkTraveler
  )
  {
    // "mTraveler.empty()", PathQueue.cpp:148
    assert(!linkTraveler || mTraveler.empty());

    const SFootprint* const footprint = traveler.GetFootprint();

    mExpandCount = 0;
    mPathCap = traveler.GetPathcap();

    HPathCell anchor{};
    traveler.GetAnchorCell(&anchor);
    mClosestCell.x = static_cast<std::int16_t>(anchor.x);
    mClosestCell.z = static_cast<std::int16_t>(anchor.z);

    // Engine addition, flow-field pathing: a search for a goal a few cells away whose every cell another unit stands
    // on gets a cap that grows with the distance. In a crowd the goal cell next to a unit is often taken, and the
    // search then floods the army's whole cap (2000 expansions) to learn it. A free goal keeps the full cap: it may be
    // near in a straight line and far by path (across a cliff or a wall).
    if (SCFA_IsSimFixActive(EScfaSimFix::FlowFieldPathing) && !tShadowSearch) {
      const auto* const finder = dynamic_cast<const CAiPathFinder*>(&traveler);
      const gpg::Rect2i goalRect = finder != nullptr
        ? gpg::Rect2i{finder->mGoal.minX, finder->mGoal.minZ, finder->mGoal.maxX, finder->mGoal.maxZ}
        : gpg::Rect2i{};
      const auto goalTaken = [finder, &goalRect]() {
        constexpr int kMaxGoalCells = 16;
        if ((goalRect.x1 - goalRect.x0) * (goalRect.z1 - goalRect.z0) > kMaxGoalCells) {
          return false;
        }
        bool anyGoalCell = false;
        for (int z = goalRect.z0; z < goalRect.z1; ++z) {
          for (int x = goalRect.x0; x < goalRect.x1; ++x) {
            const SOCellPos cell{static_cast<std::int16_t>(x), static_cast<std::int16_t>(z)};
            if (!finder->SearchIsGoalCell(cell)) {
              continue;
            }
            anyGoalCell = true;
            if (finder->CanTraverseCell(cell)) {
              return false;
            }
          }
        }
        return anyGoalCell;
      };
      if (finder != nullptr && goalTaken()) {
        const gpg::Rect2i goal = goalRect;
        const int dx = std::max({goal.x0 - anchor.x, anchor.x - (goal.x1 - 1), 0});
        const int dz = std::max({goal.z0 - anchor.z, anchor.z - (goal.z1 - 1), 0});
        const int distance = std::min(std::max(dx, dz), 64);
        mPathCap = std::min(mPathCap, kNearGoalCapBase + kNearGoalCapPerCellSq * distance * distance);
      }
    }
    mClosestDistance = std::numeric_limits<float>::max();

    // The traveller hands back its named footprint; the binary reads the index
    // at +0x2C, which only exists on SNamedFootprint. The declared return type
    // is the base, so the concrete type has to be recovered here.
    const auto* const namedFootprint = static_cast<const SNamedFootprint*>(footprint);
    mClusterMap = owner.ClusterMapForFootprint(namedFootprint->mIndex);

    ResetSearch();
    mResultCells.clear();

    // Move the traveler from the pending list to the in-flight one.
    if (linkTraveler) {
      mTraveler.push_back(&traveler);
    }

    AddStartNode(mClosestCell, *this);
  }

  /**
   * Address: 0x00766140 (FUN_00766140)
   *
   * IDA signature:
   * int __userpurge sub_766140@<eax>(Moho::PathQueue::ImplBase *a1@<edi>, char a2);
   *
   * What it does:
   * Ends the current query: materialises the path to the best cell reached,
   * detaches the traveler, and notifies it of the outcome.
   *
   * The path is built even on failure - the traveler still gets the closest
   * approach through `OnPathRejected` and can decide what to do with it.
   */
  void PathQueue::ImplBase::FinishQuery(
    const bool reachedGoal,
    const CFlowField* const joinedField
  )
  {
    IPathTraveler* const traveler = CurrentTraveler();

    mResultCells.clear();
    (void)BuildPath(mClosestCell, mResultCells);
    if (joinedField != nullptr) {
      joinedField->AppendPathFrom(mClosestCell, mResultCells);
    }
#if SCFA_ARCH_64BIT
    if (tReplayCellsOut != nullptr) { // sim_PathReplay: the cells this search hands over, before the traveler sees them
      tReplayCellsOut->assign(mResultCells.begin(), mResultCells.end());
    }
#endif

    // 0x00766186: the traveler's own node leaves the in-flight list.
    if (traveler == nullptr) {
      return;
    }
    traveler->ListUnlink();

    // The traveler reads the cells through an `SNavPath`, without owning them.
    SNavPath path{};
    path.start = mResultCells.begin();
    path.finish = mResultCells.end();
    path.capacity = mResultCells.begin() + mResultCells.capacity();
    if (reachedGoal) {
      traveler->OnPathAccepted(path);
    } else {
      traveler->OnPathRejected(path);
    }
  }

  void PathQueue::ImplBase::FinishQueryWithCells(
    const bool reachedGoal,
    const std::vector<SOCellPos>& cells
  )
  {
    IPathTraveler* const traveler = CurrentTraveler();

    // BuildPath's result: cleared, then resized and written, as FinishQuery leaves it.
    mResultCells.clear();
    mResultCells.resize(cells.size(), SOCellPos());
    for (std::size_t index = 0; index < cells.size(); ++index) {
      mResultCells[index] = cells[index];
    }

    if (traveler == nullptr) {
      return;
    }
    traveler->ListUnlink();

    SNavPath path{};
    path.start = mResultCells.begin();
    path.finish = mResultCells.end();
    path.capacity = mResultCells.begin() + mResultCells.capacity();
    if (reachedGoal) {
      traveler->OnPathAccepted(path);
    } else {
      traveler->OnPathRejected(path);
    }
  }

  /**
   * Address: 0x00766047 (inlined into the query-setup lane at 0x00765FE0)
   */
  gpg::HaStar::ClusterMap* PathTables::ClusterMapForFootprint(
    const std::int32_t footprintIndex
  ) const
  {
    return mImpl->mMaps[footprintIndex];
  }

  std::int32_t PathTables::FootprintOfClusterMap(
    const gpg::HaStar::ClusterMap* const map
  ) const
  {
    for (std::size_t index = 0; index < mImpl->mMaps.size(); ++index) {
      if (mImpl->mMaps[index] == map) {
        return static_cast<std::int32_t>(index);
      }
    }
    return -1;
  }

  void PathTables::SaveExact(
    gpg::WriteArchive* const archive
  ) const
  {
    for (const ClusterMap* const map : mImpl->mMaps) {
      if (map != nullptr) {
        map->SaveExact(archive);
      }
    }
  }

  void PathTables::LoadExact(
    gpg::ReadArchive* const archive
  )
  {
    std::unordered_map<std::string, gpg::HaStar::Cluster> shared;
    for (ClusterMap* const map : mImpl->mMaps) {
      if (map != nullptr) {
        map->LoadExact(archive, shared);
      }
    }
  }

  /**
   * Address: 0x00765ED0 (FUN_00765ED0, Moho::PathQueue::Work)
   *
   * IDA signature:
   * void __usercall Moho::PathQueue::Work(Moho::PathQueue *this@<ebx>, int *budget@<esi>);
   *
   * What it does:
   * Drains the traveller queue while budget remains.
   *
   * Each turn of the loop either continues the query already in flight or, if
   * none is, promotes the next traveller off the pending ring. `WorkOnce` then
   * runs until it either finishes the query or reports the budget spent - the
   * one outcome that leaves the query in flight, to be resumed on a later tick.
   * That is what makes pathfinding here incremental across frames rather than a
   * single blocking search.
   */
  namespace
  {
    /**
     * Engine addition (flow-field pathing): picks the field of the query that just began. A goal that already has
     * one uses it; otherwise one is made only when at least `kMinGroup` queued travelers share the goal, since a
     * field costs more than one search and pays only when several units read it.
     */
    void BeginFlowQuery(
      CFlowFieldCache& cache,
      IPathTraveler& traveler,
      const gpg::DList<IPathTraveler>& pending,
      const PathTables& owner
    )
    {
      cache.mActive = nullptr;
      const EFlowFieldMode mode = FLOW_Mode();
      if (mode == EFlowFieldMode::None) {
        return;
      }
      // Only what this mode shares on stays in the key.
      const auto keyFor = [mode, &owner](const IPathTraveler& who, SFlowFieldKey& out) {
        if (!who.GetFlowFieldKey(out)) {
          return false;
        }
        out.mode = static_cast<std::uint8_t>(mode);
        if (mode == EFlowFieldMode::Block) {
          out.goalOuter = {};
          out.goalInner = {};
        } else {
          out.block = {};
        }
        out.map = owner.ClusterMapForFootprint(out.footprintIndex);
        if (out.map != nullptr) {
          out.mapWidth = out.map->mWidth;
          out.mapHeight = out.map->mHeight;
        }
        return true;
      };
      SFlowFieldKey key{};
      if (!keyFor(traveler, key)) {
        return;
      }
      if (key.map == nullptr) {
        return;
      }
      CFlowField* field = cache.Acquire(key, false);
      if (field == nullptr) {
        // The window reaches the farthest start of the travelers that share the goal, a few cells past it.
        const auto distanceToGoal = [&key](const IPathTraveler& who) {
          HPathCell anchor{};
          who.GetAnchorCell(&anchor);
          const int dx = std::max({key.goalOuter.x0 - anchor.x, anchor.x - (key.goalOuter.x1 - 1), 0});
          const int dz = std::max({key.goalOuter.z0 - anchor.z, anchor.z - (key.goalOuter.z1 - 1), 0});
          return std::max(dx, dz);
        };
        constexpr int kScanLimit = 16; // a crowd queues together: 16 waiting units find a group of 3
        constexpr int kWindowSlack = 6;
        // Only travelers starting within the largest window count: the field is for a crowd near its goal.
        const int own = distanceToGoal(traveler);
        int sharing = own <= CFlowField::kWindowMargin ? 1 : 0;
        int farthest = sharing != 0 ? own : 0;
        int scanned = 0;
        for (const IPathTraveler* const other : pending) {
          if (++scanned > kScanLimit) {
            break;
          }
          SFlowFieldKey otherKey{};
          if (!keyFor(*other, otherKey)) {
            continue;
          }
          if (otherKey == key) {
            const int distance = distanceToGoal(*other);
            if (distance <= CFlowField::kWindowMargin) {
              ++sharing;
              farthest = std::max(farthest, distance);
            }
          }
        }
        if (sharing >= CFlowFieldCache::MinGroup()) {
          field = cache.Acquire(key, true, farthest + kWindowSlack);
        }
      }
      cache.mActive = field;
    }

    /**
     * Engine addition, for measuring (`path_ShadowAStar`): answers the request `base` just finished once more with
     * the original search, in a scratch search with an unlimited budget, and hands the traveler back. Nothing reads
     * the answer. Returns the nanoseconds it took.
     */
    std::uint64_t RunShadowSearch(
      PathQueue::ImplBase& base,
      PathTables& owner,
      SPathQueueStats& stats
    )
    {
      IPathTraveler* const traveler = base.CurrentTraveler();
      if (traveler == nullptr) {
        return 0;
      }
      const auto started = std::chrono::steady_clock::now();
      tShadowSearch = true;
      {
        PathQueue::ImplBase scratch;
        scratch.BeginQuery(*traveler, owner);
        scratch.mBudget = 1 << 30;
        {
          const TraversePassScope traversePass(scratch.CurrentTraveler());
          (void)scratch.WorkOnce(scratch);
        }
        stats.shadowExpansions += static_cast<std::uint64_t>(scratch.mExpandCount);
        ++stats.shadowPaths;
        base.mTraveler.push_back(traveler); // back to the real query, which delivers its own answer
      }
      tShadowSearch = false;
      return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started).count()
      );
    }

    /// path_ShadowAStar: the in-flight requests whose shadow ran before their own search (looked up only).
    std::unordered_set<const IPathTraveler*>& ShadowedFirst()
    {
      static std::unordered_set<const IPathTraveler*> travelers;
      return travelers;
    }

    /** Brackets one A* pass with the field it may join. */
    class FlowPassScope
    {
    public:
      explicit FlowPassScope(
        CFlowField* const field
      ) noexcept
      {
        tFlowPassField = field;
        tFlowPassJoined = false;
      }

      ~FlowPassScope()
      {
        tFlowPassField = nullptr;
        tFlowPassJoined = false;
      }

      FlowPassScope(const FlowPassScope&) = delete;
      FlowPassScope& operator=(const FlowPassScope&) = delete;
    };
  } // namespace

#if SCFA_ARCH_64BIT
  bool sim_PathReplay = true;
  TConVar<bool> gTConVar_sim_PathReplay(
    "sim_PathReplay",
    "64-bit: an army's path search that repeats a recorded one (same finder inputs, every cluster it read unchanged, "
    "every traversability answer the same when asked again now, and the budget left covers it) hands over the "
    "recorded path instead of searching again: same paths, same budget, same tick.",
    &sim_PathReplay
  );

  bool sim_PathReplayCheck = false;
  TConVar<bool> gTConVar_sim_PathReplayCheck(
    "sim_PathReplayCheck",
    "With sim_PathReplay: a search that would be handed over runs anyway and is compared with the recording "
    "(PATHREPLAY mismatch lines).",
    &sim_PathReplayCheck
  );

  bool sim_PathReplayStats = false;
  TConVar<bool> gTConVar_sim_PathReplayStats(
    "sim_PathReplayStats",
    "With sim_PathReplay: a PATHREPLAY line with the counts every 1024 finished searches.",
    &sim_PathReplayStats
  );

  /**
   * Engine addition (`sim_PathReplay`, 64-bit), not in the binary: path searches of the armies' queues that repeat an
   * earlier one hand over its recorded result.
   *
   * Units ask for the same path again and again (a navigator re-plans to a goal it can't reach, a unit stuck behind
   * others asks every few ticks, the units of a group start from the same cell): on the 12-player 26885749 and the AI
   * 26943656 replays, searches that repeat an earlier one with the same outcome carry 41 % and 53 % of all A*
   * expansions.
   *
   * A search reads (1) its `CAiPathFinder`'s inputs (goal, anchor, search type, rect history, bounds flags,
   * footprints, path cap, playable rect), (2) the cluster data of the clusters its coarse levels visit, and (3) the
   * traveler's answer for each cell it asks about (`CanTraverseCell`: terrain occupancy and unit blocking, specific to
   * the unit). Nothing else: the heuristic, the goal test and the edge filters are functions of (1). So two searches
   * with equal reads take the same steps and end with the same expansions, closest cell, distance and path.
   *
   * Recording: every search of a queue (one or several passes) keeps its inputs, the clusters it read and every
   * answer it was given; when it ends, the record keeps them with its result. A search that ran out of budget in a
   * pass expanded its top node twice (once in each pass), so its single-pass count is the total less the number of
   * passes it was cut in; one that hit its path cap after being cut is not kept (the cut counts reached the cap
   * early). A record is only kept while the finder's inputs stayed the same through all its passes.
   *
   * Handing over, where `Work` would begin the front traveler's search with nothing in flight: the finder's inputs
   * equal a record's, the record's map epoch is current, every cluster it read is clean and was not covered by a dirty
   * rect since the record's search began (`ClusterDirtyStamps`), every answer it was given is the answer the traveler
   * gives when asked again now, and the budget left is larger than its expansions, so the search on its turn would
   * end in this pass (each expansion charges one, and a clean cluster charges nothing). Then `Work` does what it does
   * around a search that ends: the query begins (same links, resets and start node), the budget and counters end as
   * the search would leave them, and the recorded cells go to the traveler through the same call. Anything else runs
   * the search. The answers asked again change nothing (`CanTraverseCell` only reads).
   *
   * Records are a cache: never saved; a refused or missing record only means the search runs.
   */
  namespace
  {
    constexpr std::size_t kReplayMaxRects = 4;
    constexpr std::size_t kReplaySlots = 4096;
    /// The records' read lists and paths together stay under this many bytes (oldest records go first).
    constexpr std::size_t kReplayMaxBytes = std::size_t{8} << 20;

    /// Everything a search reads from its finder besides the traversability answers (see above), compared as bytes.
    struct SReplayInputs
    {
      const void* mClusterMap;
      const void* mFootprint;
      const void* mAltFootprint;
      const void* mTravelerFootprint;
      const void* mGrid;
      const void* mSim;
      SNavGoal mGoal;
      HPathCell mAnchor;
      HPathCell mTravelerAnchor;
      gpg::Rect2i mPlayable;
      gpg::Rect2i mRects[kReplayMaxRects];
      std::int32_t mSearchType;
      std::int32_t mPathLayerSelector;
      std::int32_t mPathCap;
      std::int32_t mLayer;
      std::uint32_t mMaxFootprintSpan;
      std::uint32_t mRectCount;
      std::uint8_t mGoalBoundaryFits;
      std::uint8_t mUseGoalBoundaryProbe;
      std::uint8_t mHasOccupancyMask;
      std::uint8_t mUseWholeMap;
      std::uint8_t mInsidePlayableRect;
      std::uint8_t mFastSearch;
      std::uint8_t mTraverseCache;
      std::uint8_t mPad;
    };
    static_assert(std::is_trivially_copyable_v<SReplayInputs>);

    /// Fills `out` (zeroed first, so equal inputs are equal bytes); false when the search can't be recorded.
    [[nodiscard]] bool CaptureReplayInputs(
      const CAiPathFinder& finder,
      PathTables& owner,
      SReplayInputs& out
    )
    {
      std::memset(&out, 0, sizeof(out));
      const SFootprint* const footprint = finder.GetFootprint();
      if (footprint == nullptr || finder.mUnit == nullptr) {
        return false;
      }
      std::size_t rects = 0;
      for (const gpg::Rect2i& rect : finder.mRecentSearchRects) {
        if (rects == kReplayMaxRects) {
          return false;
        }
        out.mRects[rects++] = rect;
      }
      out.mRectCount = static_cast<std::uint32_t>(rects);
      out.mClusterMap = owner.ClusterMapForFootprint(static_cast<const SNamedFootprint*>(footprint)->mIndex);
      out.mFootprint = finder.mFootprint;
      out.mAltFootprint = finder.mAltFootprint;
      out.mTravelerFootprint = footprint;
      out.mGrid = finder.mOGrid;
      out.mSim = finder.mSim;
      out.mGoal = finder.mGoal;
      std::memcpy(&out.mAnchor, &finder.mAnchorCell, sizeof(HPathCell));
      finder.GetAnchorCell(&out.mTravelerAnchor);
      if (finder.mSim != nullptr && finder.mSim->mMapData != nullptr) {
        out.mPlayable = finder.mSim->mMapData->mPlayableRect;
      }
      out.mSearchType = static_cast<std::int32_t>(finder.mSearchType);
      out.mPathLayerSelector = finder.mPathLayerSelector;
      out.mPathCap = finder.GetPathcap();
      out.mLayer = static_cast<std::int32_t>(finder.mUnit->mVarDat.mLayerMask);
      out.mMaxFootprintSpan = finder.mMaxFootprintSpan;
      out.mGoalBoundaryFits = finder.mGoalBoundaryFits;
      out.mUseGoalBoundaryProbe = finder.mUseGoalBoundaryProbe;
      out.mHasOccupancyMask = finder.mHasOccupancyMask;
      out.mUseWholeMap = finder.mUseWholeMap;
      out.mInsidePlayableRect = finder.mInsidePlayableRect;
      out.mFastSearch = gpg::gAStarFastSearch ? 1u : 0u;
      out.mTraverseCache = sim_PathTraverseCache ? 1u : 0u;
      return out.mClusterMap != nullptr;
    }

    [[nodiscard]] std::uint64_t HashReplayInputs(
      const SReplayInputs& inputs
    ) noexcept
    {
      std::uint64_t hash = 0xcbf29ce484222325ull;
      const auto* const bytes = reinterpret_cast<const std::uint8_t*>(&inputs);
      for (std::size_t i = 0; i < sizeof(inputs); ++i) {
        hash = (hash ^ bytes[i]) * 0x100000001b3ull;
      }
      return hash;
    }

    /// A traversability answer: the packed cell (PackCellKey order: x low, z high) and the answer in bit 32.
    [[nodiscard]] constexpr std::uint64_t PackProbe(
      const std::uint32_t cellKey,
      const bool traversable
    ) noexcept
    {
      return static_cast<std::uint64_t>(cellKey) | (traversable ? (1ull << 32) : 0ull);
    }

    /// A cluster read: its level in the top byte, `x + z * width` below.
    [[nodiscard]] constexpr std::uint32_t PackClusterRead(
      const int level,
      const int index
    ) noexcept
    {
      return (static_cast<std::uint32_t>(level) << 24) | static_cast<std::uint32_t>(index);
    }

    struct SReplayRecord
    {
      SReplayInputs mInputs{};
      std::uint64_t mHash = 0;
      std::uint32_t mEpoch = 0;
      std::uint32_t mStartSerial = 0;
      std::int32_t mExpansions = 0;
      SOCellPos mClosestCell{};
      float mClosestDistance = 0.0f;
      bool mReachedGoal = false;
      bool mUsed = false;
      std::vector<std::uint64_t> mProbes;   // sorted by cell, one per cell
      std::vector<std::uint32_t> mClusters; // sorted, unique
      std::vector<SOCellPos> mCells;        // BuildPath's result
      // The data of each read cluster, held (one handle each, in mClusters' order) so it can't be freed: a cluster
      // dirtied since and rebuilt to the very same data (the cluster cache hands out the one it holds) still verifies.
      // Empty when a cluster was dirtied while the search ran.
      std::vector<gpg::HaStar::Cluster> mHeld;
    };

    /// The search in flight on one queue, while it is recorded.
    struct SReplayRecorder
    {
      bool mActive = false;
      bool mValid = false;
      bool mFound = false; // a record with these inputs was there when the search began (stats)
      const CAiPathFinder* mFinder = nullptr;
      SReplayInputs mInputs{};
      std::uint32_t mEpoch = 0;
      std::uint32_t mStartSerial = 0;
      std::int32_t mCuts = 0; // passes it ran out of budget in
      std::vector<std::uint64_t> mProbes;
      std::vector<std::uint32_t> mClusters;
      // sim_PathReplayCheck: the record this search would have been handed, to compare when it ends.
      bool mExpect = false;
      SReplayRecord mExpected;
    };

    struct SReplayStats
    {
      std::uint64_t mFinished = 0;
      std::uint64_t mFinishedExpansions = 0;
      std::uint64_t mRecorded = 0;
      std::uint64_t mNotRecorded = 0;
      std::uint64_t mLookups = 0;
      std::uint64_t mHits = 0;
      std::uint64_t mTaken = 0;
      std::uint64_t mTakenExpansions = 0;
      std::uint64_t mRefusedEpoch = 0;
      std::uint64_t mRefusedCluster = 0;
      std::uint64_t mRefusedProbe = 0;
      std::uint64_t mRefusedBudget = 0;
      std::uint64_t mRefusedBudgetExp = 0;
      std::uint64_t mRefusedClusterExp = 0;
      std::uint64_t mRefusedProbeExp = 0;
      std::uint64_t mNoRecordExp = 0;
      std::uint64_t mNotRecordedCapCutExp = 0;
      std::uint64_t mNotRecordedOtherExp = 0;
      std::uint64_t mEvicted = 0;
      std::uint64_t mFirstSeen = 0;
      std::uint64_t mHeldMatched = 0;
      std::uint64_t mProbesAsked = 0;
      std::uint64_t mChecked = 0;
      std::uint64_t mCheckedExpansions = 0;
      std::uint64_t mMismatches = 0;
    };

    struct SReplayTable
    {
      std::vector<SReplayRecord> mSlots;
      std::unordered_map<std::uint64_t, std::uint32_t> mByHash;
      std::uint32_t mNext = 0;
      std::size_t mBytes = 0; // the records' list storage
      // Input hashes of recent searches that found no record: a search is recorded only when its inputs were seen
      // before (most searches never repeat, and recording costs about what a hand-over saves on the 12-player game).
      std::vector<std::uint64_t> mSeen = std::vector<std::uint64_t>(std::size_t{1} << 15, 0u);
      std::unordered_map<const void*, SReplayRecorder> mRecorders; // by PathQueue::Impl
      SReplayStats mStats;
      std::uint64_t mNextReport = 1024;
    };

    SReplayTable& ReplayTable()
    {
      static SReplayTable table = [] {
        // A cluster map goes: the kept cluster handles go first (their cache may go with the map's owner).
        gpg::HaStar::gClusterMapGoneHook = [] {
          SReplayTable& replay = ReplayTable();
          for (SReplayRecord& record : replay.mSlots) {
            replay.mBytes -= record.mHeld.capacity() * sizeof(gpg::HaStar::Cluster);
            std::vector<gpg::HaStar::Cluster>().swap(record.mHeld);
          }
        };
        return SReplayTable{};
      }();
      return table;
    }

    [[nodiscard]] const SReplayRecord* FindReplayRecord(
      const SReplayInputs& inputs,
      const std::uint64_t hash
    )
    {
      SReplayTable& table = ReplayTable();
      const auto found = table.mByHash.find(hash);
      if (found == table.mByHash.end()) {
        return nullptr;
      }
      const SReplayRecord& record = table.mSlots[found->second];
      if (record.mHash != hash || std::memcmp(&record.mInputs, &inputs, sizeof(inputs)) != 0) {
        return nullptr;
      }
      return &record;
    }

    /// Whether everything `record`'s search read is the same now for `finder` (see the block above).
    [[nodiscard]] bool ReplayRecordHolds(
      const SReplayRecord& record,
      const CAiPathFinder& finder,
      SReplayStats& stats
    )
    {
      if (record.mEpoch != gpg::HaStar::gClusterMapEpoch) {
        ++stats.mRefusedEpoch;
        return false;
      }
      const auto& map = *static_cast<const gpg::HaStar::ClusterMap*>(record.mInputs.mClusterMap);
      const gpg::HaStar::ClusterDirtyStamps& stamps = gpg::HaStar::ClusterDirtyStampsFor(map);
      for (std::size_t at = 0; at < record.mClusters.size(); ++at) {
        const std::uint32_t read = record.mClusters[at];
        const int level = static_cast<int>(read >> 24);
        const std::uint32_t index = read & 0x00FFFFFFu;
        const std::vector<std::uint32_t>& row = stamps.mLevels[level];
        const int width = map.mLevels[level].mWidth;
        if (index >= row.size() || width <= 0) {
          ++stats.mRefusedCluster;
          stats.mRefusedClusterExp += static_cast<std::uint64_t>(record.mExpansions);
          return false;
        }
        const int x = static_cast<int>(index % static_cast<std::uint32_t>(width));
        const int z = static_cast<int>(index / static_cast<std::uint32_t>(width));
        if (!gpg::HaStar::ClusterIsClean(map, level, x, z)) {
          ++stats.mRefusedCluster;
          stats.mRefusedClusterExp += static_cast<std::uint64_t>(record.mExpansions);
          return false;
        }
        if (row[index] > record.mStartSerial) {
          // Dirtied since and rebuilt: it holds what the search read only if it holds the very data object kept.
          if (at >= record.mHeld.size() || map.mLevels[level].mArray[index].mData != record.mHeld[at].mData) {
            ++stats.mRefusedCluster;
            stats.mRefusedClusterExp += static_cast<std::uint64_t>(record.mExpansions);
            return false;
          }
          ++stats.mHeldMatched;
        }
      }
      for (const std::uint64_t probe : record.mProbes) {
        const auto key = static_cast<std::uint32_t>(probe);
        SOCellPos cell;
        std::memcpy(&cell, &key, sizeof(cell));
        ++stats.mProbesAsked;
        if (finder.CanTraverseCell(cell) != ((probe >> 32) != 0u)) {
          ++stats.mRefusedProbe;
          stats.mRefusedProbeExp += static_cast<std::uint64_t>(record.mExpansions);
          return false;
        }
      }
      return true;
    }

    void ReportReplayStats(
      const char* const when
    )
    {
      const SReplayStats& s = ReplayTable().mStats;
      gpg::Logf(
        "PATHREPLAY %s finished=%llu finishedExp=%llu recorded=%llu notRecorded=%llu lookups=%llu hits=%llu "
        "taken=%llu takenExp=%llu refusedEpoch=%llu refusedCluster=%llu refusedProbe=%llu refusedBudget=%llu "
        "probesAsked=%llu checked=%llu checkedExp=%llu mismatches=%llu refusedBudgetExp=%llu refusedClusterExp=%llu "
        "refusedProbeExp=%llu noRecordExp=%llu notRecordedCapCutExp=%llu notRecordedOtherExp=%llu evicted=%llu "
        "bytes=%llu firstSeen=%llu heldMatched=%llu",
        when,
        static_cast<unsigned long long>(s.mFinished),
        static_cast<unsigned long long>(s.mFinishedExpansions),
        static_cast<unsigned long long>(s.mRecorded),
        static_cast<unsigned long long>(s.mNotRecorded),
        static_cast<unsigned long long>(s.mLookups),
        static_cast<unsigned long long>(s.mHits),
        static_cast<unsigned long long>(s.mTaken),
        static_cast<unsigned long long>(s.mTakenExpansions),
        static_cast<unsigned long long>(s.mRefusedEpoch),
        static_cast<unsigned long long>(s.mRefusedCluster),
        static_cast<unsigned long long>(s.mRefusedProbe),
        static_cast<unsigned long long>(s.mRefusedBudget),
        static_cast<unsigned long long>(s.mProbesAsked),
        static_cast<unsigned long long>(s.mChecked),
        static_cast<unsigned long long>(s.mCheckedExpansions),
        static_cast<unsigned long long>(s.mMismatches),
        static_cast<unsigned long long>(s.mRefusedBudgetExp),
        static_cast<unsigned long long>(s.mRefusedClusterExp),
        static_cast<unsigned long long>(s.mRefusedProbeExp),
        static_cast<unsigned long long>(s.mNoRecordExp),
        static_cast<unsigned long long>(s.mNotRecordedCapCutExp),
        static_cast<unsigned long long>(s.mNotRecordedOtherExp),
        static_cast<unsigned long long>(s.mEvicted),
        static_cast<unsigned long long>(ReplayTable().mBytes),
        static_cast<unsigned long long>(s.mFirstSeen),
        static_cast<unsigned long long>(s.mHeldMatched)
      );
    }

    /// Keeps a finished search's record (`recorder` holds its reads).
    void StoreReplayRecord(
      SReplayRecorder& recorder,
      const PathQueue::ImplBase& base,
      const bool reachedGoal,
      const bool pathCapExceeded,
      std::vector<SOCellPos>& cells
    )
    {
      SReplayTable& table = ReplayTable();
      if (pathCapExceeded && recorder.mCuts > 0) {
        ++table.mStats.mNotRecorded;
        table.mStats.mNotRecordedCapCutExp += static_cast<std::uint64_t>(base.mExpandCount);
        return;
      }
      if (!recorder.mValid || recorder.mEpoch != gpg::HaStar::gClusterMapEpoch) {
        ++table.mStats.mNotRecorded;
        table.mStats.mNotRecordedOtherExp += static_cast<std::uint64_t>(base.mExpandCount);
        return;
      }
      // One answer per cell: a cell asked in several passes must have had the same answer in each.
      std::sort(recorder.mProbes.begin(), recorder.mProbes.end());
      recorder.mProbes.erase(std::unique(recorder.mProbes.begin(), recorder.mProbes.end()), recorder.mProbes.end());
      for (std::size_t i = 1; i < recorder.mProbes.size(); ++i) {
        if (static_cast<std::uint32_t>(recorder.mProbes[i]) == static_cast<std::uint32_t>(recorder.mProbes[i - 1])) {
          ++table.mStats.mNotRecorded;
          table.mStats.mNotRecordedOtherExp += static_cast<std::uint64_t>(base.mExpandCount);
          return;
        }
      }
      std::sort(recorder.mClusters.begin(), recorder.mClusters.end());
      recorder.mClusters.erase(
        std::unique(recorder.mClusters.begin(), recorder.mClusters.end()), recorder.mClusters.end()
      );

      const std::uint64_t hash = HashReplayInputs(recorder.mInputs);
      std::uint32_t slot;
      if (const auto found = table.mByHash.find(hash); found != table.mByHash.end()) {
        slot = found->second; // the same inputs (or a hash twin): the newer search replaces it
      } else {
        if (table.mSlots.size() < kReplaySlots) {
          table.mSlots.emplace_back();
          slot = static_cast<std::uint32_t>(table.mSlots.size() - 1);
        } else {
          slot = table.mNext;
          table.mNext = (table.mNext + 1u) % static_cast<std::uint32_t>(kReplaySlots);
          const auto at = table.mByHash.find(table.mSlots[slot].mHash);
          if (at != table.mByHash.end() && at->second == slot) {
            table.mByHash.erase(at);
          }
        }
        table.mByHash[hash] = slot;
      }
      SReplayRecord& record = table.mSlots[slot];
      const auto listBytes = [](const SReplayRecord& r) {
        return r.mProbes.capacity() * sizeof(std::uint64_t) + r.mClusters.capacity() * sizeof(std::uint32_t) +
          r.mCells.capacity() * sizeof(SOCellPos) + r.mHeld.capacity() * sizeof(gpg::HaStar::Cluster);
      };
      table.mBytes -= listBytes(record);
      record.mInputs = recorder.mInputs;
      record.mHash = hash;
      record.mEpoch = recorder.mEpoch;
      record.mStartSerial = recorder.mStartSerial;
      record.mExpansions = base.mExpandCount - recorder.mCuts;
      record.mClosestCell = base.mClosestCell;
      record.mClosestDistance = base.mClosestDistance;
      record.mReachedGoal = reachedGoal;
      record.mUsed = false;
      // Exact-size copies: the recorder keeps its buffers, so no record holds the largest lists any search needed.
      record.mProbes = std::vector<std::uint64_t>(recorder.mProbes.begin(), recorder.mProbes.end());
      record.mClusters = std::vector<std::uint32_t>(recorder.mClusters.begin(), recorder.mClusters.end());
      record.mCells = std::vector<SOCellPos>(cells.begin(), cells.end());
      // Hold each read cluster's data, unless one was dirtied while the search ran (the slot may then hold data the
      // search never read).
      record.mHeld.clear();
      {
        const auto& map = *static_cast<const gpg::HaStar::ClusterMap*>(record.mInputs.mClusterMap);
        const gpg::HaStar::ClusterDirtyStamps& stamps = gpg::HaStar::ClusterDirtyStampsFor(map);
        bool unchanged = true;
        for (const std::uint32_t read : record.mClusters) {
          const std::vector<std::uint32_t>& row = stamps.mLevels[read >> 24];
          const std::uint32_t index = read & 0x00FFFFFFu;
          if (index >= row.size() || row[index] > record.mStartSerial) {
            unchanged = false;
            break;
          }
        }
        if (unchanged) {
          std::vector<gpg::HaStar::Cluster> held;
          held.reserve(record.mClusters.size());
          for (const std::uint32_t read : record.mClusters) {
            held.push_back(map.mLevels[read >> 24].mArray[read & 0x00FFFFFFu]);
          }
          record.mHeld.swap(held);
        }
      }
      table.mBytes += listBytes(record);
      ++table.mStats.mRecorded;

      // Over the byte budget: the oldest other records give their storage back.
      for (std::size_t tries = 0; table.mBytes > kReplayMaxBytes && tries < table.mSlots.size(); ++tries) {
        const std::uint32_t victim = table.mNext;
        table.mNext = (table.mNext + 1u) % static_cast<std::uint32_t>(table.mSlots.size());
        SReplayRecord& old = table.mSlots[victim];
        if (victim == slot || (old.mProbes.empty() && old.mClusters.empty() && old.mCells.empty())) {
          continue;
        }
        if (const auto at = table.mByHash.find(old.mHash); at != table.mByHash.end() && at->second == victim) {
          table.mByHash.erase(at);
        }
        table.mBytes -= listBytes(old);
        old = SReplayRecord{};
        ++table.mStats.mEvicted;
      }
    }

    [[nodiscard]] bool ReplayUsable(
      const CFlowFieldCache* const flowCache
    ) noexcept
    {
      return sim_PathReplay && flowCache == nullptr && FLOW_LogLongSearches() <= 0;
    }
  } // namespace

  /**
   * `Work`'s replay hooks (sim_PathReplay); `PathQueue::Impl` is only complete here, so they are members of a struct
   * the queue's code names.
   */
  struct PathQueueReplay
  {
    /// Before `Work` begins the front traveler's search with nothing in flight: hands over a record when one holds.
    /// Whether the last TryTake found a record (for the counts of the search that begins next).
    static inline thread_local bool tReplayLookupFound = false;
    /// Whether the search that begins next is worth recording: a record was found, or its inputs were seen before.
    static inline thread_local bool tReplayRecordIt = false;

    [[nodiscard]] static bool TryTake(
      PathQueue::Impl& impl,
      int& budget,
      const SReplayRecord*& expected
    )
    {
      expected = nullptr;
      tReplayLookupFound = false;
      tReplayRecordIt = false;
      IPathTraveler* const traveler = impl.mPendingTravelers.front();
      const auto* const finder = dynamic_cast<const CAiPathFinder*>(traveler);
      if (finder == nullptr) {
        return false;
      }
      SReplayTable& table = ReplayTable();
      SReplayStats& stats = table.mStats;
      SReplayInputs inputs;
      if (!CaptureReplayInputs(*finder, *impl.mOwner, inputs)) {
        return false;
      }
      ++stats.mLookups;
      const std::uint64_t hash = HashReplayInputs(inputs);
      const SReplayRecord* const record = FindReplayRecord(inputs, hash);
      tReplayLookupFound = record != nullptr;
      if (record == nullptr) {
        std::uint64_t& seen = table.mSeen[static_cast<std::size_t>(hash >> 49)];
        tReplayRecordIt = seen == hash;
        if (!tReplayRecordIt) {
          ++stats.mFirstSeen;
          seen = hash;
        }
        return false;
      }
      tReplayRecordIt = true;
      ++stats.mHits;
      if (budget <= record->mExpansions) {
        ++stats.mRefusedBudget;
        stats.mRefusedBudgetExp += static_cast<std::uint64_t>(record->mExpansions);
        return false;
      }
      if (!ReplayRecordHolds(*record, *finder, stats)) {
        return false;
      }

      if (sim_PathReplayCheck) {
        // The search runs; when it ends it is compared with the record.
        expected = record;
        return false;
      }

      PathQueue::ImplBase& base = impl.mBase;
      base.BeginQuery(*traveler, *impl.mOwner);
      base.mBudget = budget - record->mExpansions;
      base.mExpandCount = record->mExpansions;
      base.mClosestCell = record->mClosestCell;
      base.mClosestDistance = record->mClosestDistance;
      budget = base.mBudget;
      ++stats.mTaken;
      stats.mTakenExpansions += static_cast<std::uint64_t>(record->mExpansions);
      const_cast<SReplayRecord*>(record)->mUsed = true;
      // FinishQueryWithCells copies the cells into the queue's result before the traveler's callback runs.
      base.FinishQueryWithCells(record->mReachedGoal, record->mCells);
      return true;
    }

    /// `Work` just began the front traveler's search: start recording it.
    static void Begin(
      PathQueue::Impl& impl,
      const SReplayRecord* const expected
    )
    {
      SReplayTable& table = ReplayTable();
      SReplayRecorder& recorder = table.mRecorders[&impl];
      recorder.mExpect = false;
      recorder.mActive = false;
      recorder.mValid = false;
      recorder.mFound = tReplayLookupFound;
      tReplayLookupFound = false;
      const bool recordIt = tReplayRecordIt;
      tReplayRecordIt = false;
      recorder.mProbes.clear();
      recorder.mClusters.clear();
      recorder.mCuts = 0;
      const auto* const finder = dynamic_cast<const CAiPathFinder*>(impl.mBase.CurrentTraveler());
      if (!recordIt || finder == nullptr || !CaptureReplayInputs(*finder, *impl.mOwner, recorder.mInputs)) {
        return;
      }
      (void)gpg::HaStar::ClusterDirtyStampsFor(
        *static_cast<const gpg::HaStar::ClusterMap*>(recorder.mInputs.mClusterMap)
      );
      recorder.mActive = true;
      recorder.mValid = true;
      recorder.mFinder = finder;
      recorder.mEpoch = gpg::HaStar::gClusterMapEpoch;
      recorder.mStartSerial = gpg::HaStar::gClusterDirtySerial;
      if (expected != nullptr) {
        recorder.mExpect = true;
        recorder.mExpected = *expected;
      }
    }

    /// Before a pass of the search in flight: the recorder (if it records this search) and the read sinks for it.
    [[nodiscard]] static SReplayRecorder* BeginPass(
      PathQueue::Impl& impl,
      const bool usable
    )
    {
      SReplayTable& table = ReplayTable();
      if (table.mRecorders.empty()) {
        return nullptr;
      }
      const auto found = table.mRecorders.find(&impl);
      if (found == table.mRecorders.end() || !found->second.mActive) {
        return nullptr;
      }
      SReplayRecorder& recorder = found->second;
      const auto* const finder = dynamic_cast<const CAiPathFinder*>(impl.mBase.CurrentTraveler());
      SReplayInputs now;
      if (
        !usable || finder != recorder.mFinder || finder == nullptr ||
        !CaptureReplayInputs(*finder, *impl.mOwner, now) || std::memcmp(&now, &recorder.mInputs, sizeof(now)) != 0
      ) {
        recorder.mValid = false;
      }
      if (!recorder.mValid) {
        recorder.mActive = false;
        recorder.mExpect = false;
        return nullptr;
      }
      tReplayProbes = &recorder.mProbes;
      tReplayClusters = &recorder.mClusters;
      return &recorder;
    }

    static void EndPass() noexcept
    {
      tReplayProbes = nullptr;
      tReplayClusters = nullptr;
    }

    /// The pass ran out of budget: the search goes on next tick.
    static void Cut(
      SReplayRecorder* const recorder
    )
    {
      if (recorder == nullptr) {
        return;
      }
      ++recorder->mCuts;
      if (recorder->mExpect) {
        // A record held, so this search should have ended within this pass.
        recorder->mExpect = false;
        ++ReplayTable().mStats.mMismatches;
        gpg::Logf("PATHREPLAY mismatch: the search ran out of budget, the record ended within it");
      }
    }

    /// Around `FinishQuery` of a search that ended: where the handed-over cells are copied.
    struct SFinishScope
    {
      std::vector<SOCellPos> mCells;
      explicit SFinishScope(
        const SReplayRecorder* const recorder
      ) noexcept
      {
        tReplayCellsOut = recorder != nullptr ? &mCells : nullptr;
      }
      ~SFinishScope()
      {
        tReplayCellsOut = nullptr;
      }
      SFinishScope(const SFinishScope&) = delete;
      SFinishScope& operator=(const SFinishScope&) = delete;
    };

    /// The search ended (after `FinishQuery`): compare (check mode) and keep its record.
    static void Finish(
      SReplayRecorder* const recorder,
      const PathQueue::ImplBase& base,
      const PathQueue::ImplBase::Step step,
      std::vector<SOCellPos>& cells
    )
    {
      SReplayTable& table = ReplayTable();
      ++table.mStats.mFinished;
      table.mStats.mFinishedExpansions += static_cast<std::uint64_t>(base.mExpandCount);
      if (recorder != nullptr) {
        if (!recorder->mFound) {
          table.mStats.mNoRecordExp += static_cast<std::uint64_t>(base.mExpandCount);
        }
        const bool reached = step == PathQueue::ImplBase::Step::GoalReached;
        if (recorder->mExpect) {
          recorder->mExpect = false;
          ++table.mStats.mChecked;
          table.mStats.mCheckedExpansions += static_cast<std::uint64_t>(base.mExpandCount);
          const SReplayRecord& expected = recorder->mExpected;
          const bool same = expected.mExpansions == base.mExpandCount - recorder->mCuts && recorder->mCuts == 0 &&
            expected.mReachedGoal == reached &&
            std::memcmp(&expected.mClosestCell, &base.mClosestCell, sizeof(SOCellPos)) == 0 &&
            std::bit_cast<std::uint32_t>(expected.mClosestDistance) ==
              std::bit_cast<std::uint32_t>(base.mClosestDistance) &&
            expected.mCells.size() == cells.size() &&
            (cells.empty() || std::memcmp(expected.mCells.data(), cells.data(), cells.size() * sizeof(SOCellPos)) == 0);
          if (!same) {
            ++table.mStats.mMismatches;
            gpg::Logf(
              "PATHREPLAY mismatch: expansions %d/%d reached %d/%d closest (%d,%d)/(%d,%d) cells %zu/%zu",
              static_cast<int>(expected.mExpansions),
              static_cast<int>(base.mExpandCount),
              expected.mReachedGoal ? 1 : 0,
              reached ? 1 : 0,
              static_cast<int>(expected.mClosestCell.x),
              static_cast<int>(expected.mClosestCell.z),
              static_cast<int>(base.mClosestCell.x),
              static_cast<int>(base.mClosestCell.z),
              expected.mCells.size(),
              cells.size()
            );
          }
        }
        recorder->mActive = false;
        StoreReplayRecord(*recorder, base, reached, step == PathQueue::ImplBase::Step::PathCapExceeded, cells);
      }
      if ((sim_PathReplayStats || sim_PathReplayCheck) && table.mStats.mFinished >= table.mNextReport) {
        table.mNextReport += 1024;
        ReportReplayStats("stats");
      }
    }
  };

  void PATH_ReplayForgetQueue(
    const void* const impl
  )
  {
    if (impl != nullptr) {
      SReplayTable& table = ReplayTable();
      (void)table.mRecorders.erase(impl);
      // The first queue to go (as the session ends) reports the session's counts.
      if ((sim_PathReplayStats || sim_PathReplayCheck) && table.mStats.mFinished + table.mStats.mTaken != 0u) {
        ReportReplayStats("stats session end");
        table.mStats = SReplayStats{};
        table.mNextReport = 1024;
      }
    }
  }
#endif

#if SCFA_ARCH_64BIT
  bool sim_ParallelPath = true;
  TConVar<bool> gTConVar_sim_ParallelPath(
    "sim_ParallelPath",
    "64-bit, with sim workers: the armies' path searches run ahead of their turn on the sim workers, and a search is "
    "taken on its turn only when everything it read is unchanged (same paths, same tick).",
    &sim_ParallelPath
  );

  bool sim_ParallelPathCheck = false;
  TConVar<bool> gTConVar_sim_ParallelPathCheck(
    "sim_ParallelPathCheck",
    "With sim_ParallelPath: every search also runs on its turn, and a search run ahead that would have been taken is "
    "compared with it (PATHAHEAD mismatch lines; counts every 500 armies phases).",
    &sim_ParallelPathCheck
  );

  std::atomic<bool> gPathAheadActive{false};

  bool sim_ParallelPathNoWait = true;
  TConVar<bool> gTConVar_sim_ParallelPathNoWait(
    "sim_ParallelPathNoWait",
    "With sim_ParallelPath: a search not finished by its queue's turn is served by the queue itself, as with the "
    "switch "
    "off, instead of the sim thread waiting for it (same paths).",
    &sim_ParallelPathNoWait
  );

  bool sim_ParallelPathCancel = true;
  TConVar<bool> gTConVar_sim_ParallelPathCancel(
    "sim_ParallelPathCancel",
    "With sim_ParallelPath: a search running ahead whose result will never be taken (its turn passed, its finder was "
    "written, its phase ended) stops at its next expansion instead of running to its end (same paths).",
    &sim_ParallelPathCancel
  );

  bool sim_ParallelPathBarrierCancel = true;
  TConVar<bool> gTConVar_sim_ParallelPathBarrierCancel(
    "sim_ParallelPathBarrierCancel",
    "With sim_ParallelPath and sim_ParallelPathCancel: before the sim thread writes what a search running ahead may "
    "read (a cluster map, the unit grid, an engine call from Lua), the running searches stop at their next expansion "
    "and are never taken, instead of the sim thread waiting for them to end; the queues serve them (same paths).",
    &sim_ParallelPathBarrierCancel
  );

  bool sim_ParallelPathSkipRecorded = true;
  TConVar<bool> gTConVar_sim_ParallelPathSkipRecorded(
    "sim_ParallelPathSkipRecorded",
    "With sim_ParallelPath and sim_PathReplay: a queued search whose inputs equal a recorded search's gets no worker "
    "job; its queue hands over the record when everything it read holds, or runs the search, as with "
    "sim_ParallelPath off (same paths).",
    &sim_ParallelPathSkipRecorded
  );

  bool sim_ParallelPathWarm = true;
  TConVar<bool> gTConVar_sim_ParallelPathWarm(
    "sim_ParallelPathWarm",
    "With sim_ParallelPath: the sim job stream opens when the armies start to tick, so its workers wait for the first "
    "search instead of being woken by it (same paths).",
    &sim_ParallelPathWarm
  );

  /**
   * Engine addition (sim_ParallelPath, PathAhead.h): the searches of the armies' path queues run ahead on the sim
   * workers, kept beside the queues, and taken on each army's turn when nothing they read has changed.
   */
  struct PathQueueAhead
  {
    /// Everything a search reads from its path finder, its unit and the map besides the cluster maps and the
    /// traversability answers (CAiPathFinderSearch.h, BeginQuery, CanTraverseCell's own fields).
    struct SFinderInputs
    {
      std::uint8_t mGoalBoundaryFits = 0;
      std::uint8_t mUseGoalBoundaryProbe = 0;
      std::uint8_t mHasOccupancyMask = 0;
      std::uint8_t mUseWholeMap = 0;
      std::uint8_t mInsidePlayableRect = 0;
      std::int32_t mSearchType = 0;
      std::int32_t mPathLayerSelector = 0;
      std::uint32_t mMaxFootprintSpan = 0;
      std::int32_t mPathCap = 0;
      const void* mUnit = nullptr;
      const void* mFootprint = nullptr;
      const void* mAltFootprint = nullptr;
      const void* mTravelerFootprint = nullptr;
      const void* mGrid = nullptr;
      std::int32_t mLayer = 0;
      std::array<std::uint8_t, sizeof(HPathCell)> mAnchor{};
      std::array<std::uint8_t, sizeof(HPathCell)> mTravelerAnchor{};
      std::array<std::uint8_t, sizeof(SNavGoal)> mGoal{};
      gpg::Rect2i mPlayable{};
      std::vector<gpg::Rect2i> mRecentRects;

      [[nodiscard]] static SFinderInputs Capture(
        const CAiPathFinder& finder
      )
      {
        SFinderInputs out{};
        out.mGoalBoundaryFits = finder.mGoalBoundaryFits;
        out.mUseGoalBoundaryProbe = finder.mUseGoalBoundaryProbe;
        out.mHasOccupancyMask = finder.mHasOccupancyMask;
        out.mUseWholeMap = finder.mUseWholeMap;
        out.mInsidePlayableRect = finder.mInsidePlayableRect;
        out.mSearchType = static_cast<std::int32_t>(finder.mSearchType);
        out.mPathLayerSelector = finder.mPathLayerSelector;
        out.mMaxFootprintSpan = finder.mMaxFootprintSpan;
        out.mPathCap = finder.GetPathcap();
        out.mUnit = finder.mUnit;
        out.mFootprint = finder.mFootprint;
        out.mAltFootprint = finder.mAltFootprint;
        out.mTravelerFootprint = finder.GetFootprint();
        out.mGrid = finder.mOGrid;
        out.mLayer = finder.mUnit != nullptr ? static_cast<std::int32_t>(finder.mUnit->mVarDat.mLayerMask) : -1;
        std::memcpy(out.mAnchor.data(), &finder.mAnchorCell, sizeof(HPathCell));
        HPathCell anchor{};
        finder.GetAnchorCell(&anchor);
        std::memcpy(out.mTravelerAnchor.data(), &anchor, sizeof(HPathCell));
        std::memcpy(out.mGoal.data(), &finder.mGoal, sizeof(SNavGoal));
        if (finder.mSim != nullptr && finder.mSim->mMapData != nullptr) {
          out.mPlayable = finder.mSim->mMapData->mPlayableRect;
        }
        for (const gpg::Rect2i& rect : finder.mRecentSearchRects) {
          out.mRecentRects.push_back(rect);
        }
        return out;
      }

      [[nodiscard]] bool SameAs(
        const SFinderInputs& other
      ) const
      {
        const auto sameRect = [](const gpg::Rect2i& a, const gpg::Rect2i& b) {
          return a.x0 == b.x0 && a.z0 == b.z0 && a.x1 == b.x1 && a.z1 == b.z1;
        };
        if (
          mGoalBoundaryFits != other.mGoalBoundaryFits || mUseGoalBoundaryProbe != other.mUseGoalBoundaryProbe ||
          mHasOccupancyMask != other.mHasOccupancyMask || mUseWholeMap != other.mUseWholeMap ||
          mInsidePlayableRect != other.mInsidePlayableRect || mSearchType != other.mSearchType ||
          mPathLayerSelector != other.mPathLayerSelector || mMaxFootprintSpan != other.mMaxFootprintSpan ||
          mPathCap != other.mPathCap || mUnit != other.mUnit || mFootprint != other.mFootprint ||
          mAltFootprint != other.mAltFootprint || mTravelerFootprint != other.mTravelerFootprint ||
          mGrid != other.mGrid || mLayer != other.mLayer || mAnchor != other.mAnchor ||
          mTravelerAnchor != other.mTravelerAnchor || mGoal != other.mGoal || !sameRect(mPlayable, other.mPlayable) ||
          mRecentRects.size() != other.mRecentRects.size()
        ) {
          return false;
        }
        for (std::size_t i = 0; i < mRecentRects.size(); ++i) {
          if (!sameRect(mRecentRects[i], other.mRecentRects[i])) {
            return false;
          }
        }
        return true;
      }
    };

    /// One search run ahead, to its end.
    struct SQuery
    {
      CAiPathFinder* mFinder = nullptr;
      SFinderInputs mInputs;
      std::vector<std::pair<std::uint32_t, bool>> mProbes; // every traversability answer, in the order asked
      std::vector<SOCellPos> mCells;                       // BuildPath's result
      SOCellPos mClosestCell{};
      float mClosestDistance = 0.0f;
      std::int32_t mExpandCount = 0; // the budget it spends: one per ExpandNode call
      std::int32_t mPathCap = 0;
      gpg::HaStar::ClusterMap* mClusterMap = nullptr;
      bool mReachedGoal = false;
    };

    /// One search run ahead: queued when its finder is queued, run by a sim stream worker.
    struct SJob
    {
      CAiPathFinder* mFinder = nullptr;
      PathQueue* mQueue = nullptr;
      PathTables* mOwner = nullptr;
      SQuery mQuery;
      std::uint32_t mDirtyVersion = 0;
      bool mFastSearch = false;
      bool mTraverseCache = false;
      bool mStopped = false; // a dirty cluster (or an error) stopped it: nothing kept
      bool mStale = false;   // its finder was written after it was queued: refused
      std::int32_t mTicket = CSimJobStream::kRanInline;
      std::atomic<bool> mCancel{false}; // sim_ParallelPathCancel: set by the sim thread, read by the worker's search
    };

    struct SPhase
    {
      bool mActive = false;                     // the armies tick, jobs may be queued
      std::vector<std::unique_ptr<SJob>> mJobs; // stable addresses; reused across phases
      std::size_t mUsed = 0;
      // counts, sim thread
      std::uint64_t mPhases = 0;
      std::uint64_t mQueued = 0;
      std::uint64_t mSkippedRecorded = 0; // sim_ParallelPathSkipRecorded: a record with the same inputs was there
      std::uint64_t mStopped = 0;
      std::uint64_t mStale = 0;
      std::uint64_t mBarriers[3] = {}; // that found searches to finish: cluster write, Lua call, unit grid
      std::uint64_t mTaken = 0;
      std::uint64_t mTakenExpansions = 0;
      std::uint64_t mDroppedAtTurn = 0; // sim_ParallelPathNoWait: not started when its turn came
      std::uint64_t mRunningAtTurn = 0; // sim_ParallelPathNoWait: still running when its turn came
      std::uint64_t mRefusedInputs = 0;
      std::uint64_t mRefusedProbes = 0;
      std::uint64_t mRefusedDirty = 0;
      std::uint64_t mRefusedBudget = 0;
      std::uint64_t mChecked = 0;
      std::uint64_t mMismatches = 0;
    };

    static SPhase& Phase()
    {
      static SPhase phase;
      return phase;
    }

    static void ClusterWriteHook()
    {
      PATH_AheadBarrier(EPathAheadWrite::ClusterMap);
    }

    static void LuaGate(
      const LuaCFunctionPtr function
    )
    {
      if (function == nullptr || !LUA_IsLibraryCFunction(function)) {
        PATH_AheadBarrier(EPathAheadWrite::LuaCall);
      }
    }

    /// Runs one job's search to its end on this thread's own search state (a sim worker, or the sim thread when the
    /// stream runs it inline).
    static void RunJob(
      void* const context
    )
    {
      SJob& job = *static_cast<SJob*>(context);
      if (job.mCancel.load(std::memory_order_relaxed)) {
        job.mStopped = true; // sim_ParallelPathCancel: cancelled before it started (a barrier or the phase end ran it)
        return;
      }
      thread_local std::unique_ptr<PathQueue::ImplBase> tScratch;
      if (!tScratch) {
        tScratch = std::make_unique<PathQueue::ImplBase>();
      }
      PathQueue::ImplBase& search = *tScratch;
      SQuery& query = job.mQuery;
      try {
        query.mInputs = SFinderInputs::Capture(*job.mFinder);
        tAheadTraveler = job.mFinder;
        tAheadProbes = &query.mProbes;
        tAheadCancel = IsSimWorkerThread() ? &job.mCancel : nullptr;
        gpg::HaStar::tClusterAhead = true;
        gpg::HaStar::tClusterAheadStopped = false;
        PathQueue::ImplBase::Step step = PathQueue::ImplBase::Step::Continue;
        search.BeginQueryAhead(*job.mFinder, *job.mOwner);
        search.mBudget = std::numeric_limits<std::int32_t>::max() / 2;
        {
          const TraversePassScope traversePass(job.mFinder);
          step = search.WorkOnce(search);
        }
        const bool stopped = gpg::HaStar::tClusterAheadStopped;
        gpg::HaStar::tClusterAhead = false;
        gpg::HaStar::tClusterAheadStopped = false;
        tAheadProbes = nullptr;
        if (stopped || step == PathQueue::ImplBase::Step::BudgetExhausted) {
          job.mStopped = true;
        } else {
          query.mExpandCount = search.mExpandCount;
          query.mPathCap = search.mPathCap;
          query.mClosestCell = search.mClosestCell;
          query.mClosestDistance = search.mClosestDistance;
          query.mClusterMap = search.mClusterMap;
          query.mReachedGoal = step == PathQueue::ImplBase::Step::GoalReached;
          fa::vector<SOCellPos> cells;
          (void)search.BuildPath(search.mClosestCell, cells);
          query.mCells.assign(cells.begin(), cells.end());
        }
        tAheadTraveler = nullptr;
        tAheadCancel = nullptr;
      } catch (...) {
        tAheadTraveler = nullptr;
        tAheadProbes = nullptr;
        tAheadCancel = nullptr;
        gpg::HaStar::tClusterAhead = false;
        gpg::HaStar::tClusterAheadStopped = false;
        job.mStopped = true;
      }
      search.ResetSearch();
    }

    /// The newest job of `finder` in this phase, or null.
    [[nodiscard]] static SJob* FindJob(
      const CAiPathFinder* const finder
    )
    {
      SPhase& phase = Phase();
      for (std::size_t i = phase.mUsed; i > 0; --i) {
        SJob* const job = phase.mJobs[i - 1].get();
        if (job->mFinder == finder) {
          return job;
        }
      }
      return nullptr;
    }

    static void Begin(
      Sim& sim
    )
    {
      SPhase& phase = Phase();
      phase.mActive = false;
      phase.mUsed = 0;
      if (
        !sim_ParallelPath || !CSimWorkerPool::ParallelEnabled() || IsSimWorkerThread() ||
        SCFA_IsSimFixActive(EScfaSimFix::FlowFieldPathing) || FLOW_PathStatsWanted() || FLOW_ShadowAStar() ||
        !gpg::gAStarFastSearch || sim.mArmiesList.size() < 2u
      ) {
        return;
      }
      gpg::HaStar::gClusterWriteHook = &ClusterWriteHook;
      gPathAheadActive.store(true, std::memory_order_relaxed);
      LUA_SetCallGate(&LuaGate);
      phase.mActive = true;
      ++phase.mPhases;
      if (sim_ParallelPathWarm) {
        CSimJobStream::Get().Warm(); // the workers are awake before the first navigator queues its finder
      }
    }

    /// `finder` was just queued (CAiPathFinder::QueueSearch): its search goes to the workers.
    static void Queued(
      CAiPathFinder& finder
    )
    {
      SPhase& phase = Phase();
      if (!phase.mActive || IsSimWorkerThread()) {
        return;
      }
      PathQueue* const queue = static_cast<PathQueue*>(finder.mPathQueueProxy);
      if (queue == nullptr || !queue->mImpl || queue->mImpl->mOwner == nullptr) {
        return;
      }
      // sim_PathReplay hands a recorded search over on its turn (or runs it there when a read changed): no job.
      if (
        sim_ParallelPathSkipRecorded && sim_PathReplay && !SCFA_IsSimFixActive(EScfaSimFix::FlowFieldPathing) &&
        FLOW_LogLongSearches() <= 0
      ) {
        SReplayInputs inputs;
        if (
          CaptureReplayInputs(finder, *queue->mImpl->mOwner, inputs) &&
          FindReplayRecord(inputs, HashReplayInputs(inputs)) != nullptr
        ) {
          ++phase.mSkippedRecorded;
          return;
        }
      }
      if (phase.mUsed == phase.mJobs.size()) {
        phase.mJobs.push_back(std::make_unique<SJob>());
      }
      SJob& job = *phase.mJobs[phase.mUsed];
      ++phase.mUsed;
      job.mFinder = &finder;
      job.mQueue = queue;
      job.mOwner = queue->mImpl->mOwner;
      job.mQuery = SQuery{};
      job.mQuery.mFinder = &finder;
      job.mDirtyVersion = gpg::HaStar::gClusterDirtyVersion.load(std::memory_order_relaxed);
      job.mFastSearch = gpg::gAStarFastSearch;
      job.mTraverseCache = sim_PathTraverseCache;
      job.mStopped = false;
      job.mStale = false;
      job.mCancel.store(false, std::memory_order_relaxed);
      job.mTicket = CSimJobStream::Get().Enqueue(&RunJob, &job);
      CSimJobStream::Get().Publish(); // one search is a large job: a worker takes it now
      ++phase.mQueued;
    }

    /// The sim thread is about to write `finder`: its job (if any) finishes first and is not taken.
    static void FinderWrite(
      const CAiPathFinder& finder,
      const bool structural
    )
    {
      SPhase& phase = Phase();
      if (!phase.mActive || IsSimWorkerThread()) {
        return;
      }
      SJob* const job = FindJob(&finder);
      if (job == nullptr) {
        return;
      }
      if (structural) {
        // A list a running search walks (the rect history) or the unit it reads is about to change: it finishes first
        // (sim_ParallelPathCancel: at its next expansion; it is never taken now).
        if (sim_ParallelPathCancel) {
          job->mCancel.store(true, std::memory_order_relaxed);
        }
        CSimJobStream::Get().Finish(job->mTicket);
      }
      if (!job->mStale) {
        job->mStale = true; // plain fields: the search may go on reading; it is never taken
        ++phase.mStale;
      }
    }

    /// sim_ParallelPathCancel: jobs whose result will never be taken stop at their next expansion (`all`: the phase
    /// ends, so every job).
    static void CancelStale(
      SPhase& phase,
      const bool all
    )
    {
      if (!sim_ParallelPathCancel) {
        return;
      }
      for (std::size_t i = 0; i < phase.mUsed; ++i) {
        SJob& job = *phase.mJobs[i];
        if (all || job.mStale) {
          job.mCancel.store(true, std::memory_order_relaxed);
        }
      }
    }

    static void Barrier(
      const EPathAheadWrite cause
    ) noexcept
    {
      SPhase& phase = Phase();
      if (!phase.mActive || IsSimWorkerThread()) {
        return;
      }
      CSimJobStream& stream = CSimJobStream::Get();
      if (sim_ParallelPathBarrierCancel && sim_ParallelPathCancel) {
        // Not waited for: every job not yet ended is dropped or stopped, and none is taken afterwards.
        for (std::size_t i = 0; i < phase.mUsed; ++i) {
          SJob& job = *phase.mJobs[i];
          if (!stream.IsDone(job.mTicket)) {
            job.mStale = true;
            job.mCancel.store(true, std::memory_order_relaxed);
          }
        }
      }
      CancelStale(phase, false);
      const std::uint64_t before = stream.Stats().mStolen + stream.Stats().mWaited;
      try {
        stream.FinishAll();
      } catch (...) {}
      if (stream.Stats().mStolen + stream.Stats().mWaited != before) {
        ++phase.mBarriers[static_cast<int>(cause)]; // it had searches to finish
      }
    }

    static void End()
    {
      SPhase& phase = Phase();
      if (!phase.mActive) {
        return;
      }
      CancelStale(phase, true);
      CSimJobStream::Get().Close();
      for (std::size_t i = 0; i < phase.mUsed; ++i) {
        SJob& job = *phase.mJobs[i];
        if (job.mStopped) {
          ++phase.mStopped;
        }
        job.mFinder = nullptr;
        job.mQuery = SQuery{};
      }
      phase.mUsed = 0;
      phase.mActive = false;
      gPathAheadActive.store(false, std::memory_order_relaxed);
      gpg::HaStar::gClusterWriteHook = nullptr;
      LUA_SetCallGate(nullptr);
      if ((phase.mPhases % 500u) == 0u) {
        gpg::Logf(
          "sim_ParallelPath: %llu phases, %llu searches run ahead, %llu left to a record (%llu stopped at a dirty "
          "cluster, %llu finders "
          "written "
          "after), barriers that waited: cluster %llu, Lua %llu, unit grid %llu; %llu taken (%llu expansions), at the "
          "turn not started %llu, still running %llu; "
          "refused: inputs %llu, answers %llu, dirty %llu, budget "
          "%llu; checked %llu, mismatches %llu",
          static_cast<unsigned long long>(phase.mPhases),
          static_cast<unsigned long long>(phase.mQueued),
          static_cast<unsigned long long>(phase.mSkippedRecorded),
          static_cast<unsigned long long>(phase.mStopped),
          static_cast<unsigned long long>(phase.mStale),
          static_cast<unsigned long long>(phase.mBarriers[0]),
          static_cast<unsigned long long>(phase.mBarriers[1]),
          static_cast<unsigned long long>(phase.mBarriers[2]),
          static_cast<unsigned long long>(phase.mTaken),
          static_cast<unsigned long long>(phase.mTakenExpansions),
          static_cast<unsigned long long>(phase.mDroppedAtTurn),
          static_cast<unsigned long long>(phase.mRunningAtTurn),
          static_cast<unsigned long long>(phase.mRefusedInputs),
          static_cast<unsigned long long>(phase.mRefusedProbes),
          static_cast<unsigned long long>(phase.mRefusedDirty),
          static_cast<unsigned long long>(phase.mRefusedBudget),
          static_cast<unsigned long long>(phase.mChecked),
          static_cast<unsigned long long>(phase.mMismatches)
        );
      }
    }

    /// Whether `job`'s search is the one the serial loop would run now, with the same result.
    static bool Valid(
      SPhase& phase,
      const SJob& job
    )
    {
      if (gpg::HaStar::gClusterDirtyVersion.load(std::memory_order_relaxed) != job.mDirtyVersion) {
        ++phase.mRefusedDirty;
        return false;
      }
      if (gpg::gAStarFastSearch != job.mFastSearch || sim_PathTraverseCache != job.mTraverseCache) {
        ++phase.mRefusedInputs;
        return false;
      }
      const SQuery& query = job.mQuery;
      if (!SFinderInputs::Capture(*job.mFinder).SameAs(query.mInputs)) {
        ++phase.mRefusedInputs;
        return false;
      }
      for (const auto& [key, answer] : query.mProbes) {
        const SOCellPos cell = std::bit_cast<SOCellPos>(key);
        if (job.mFinder->CanTraverseCell(cell) != answer) {
          ++phase.mRefusedProbes;
          return false;
        }
      }
      return true;
    }

    /**
     * On the army's turn, before `Work`'s loop: takes the searches run ahead while each is the one the loop would
     * start next and would end within `budget`. Returns with `budget` as the loop would have left it after them.
     */
    static void Take(
      PathQueue& queue,
      int& budget
    )
    {
      SPhase& phase = Phase();
      if (!phase.mActive) {
        return;
      }
      PathQueue::Impl& impl = *queue.mImpl;
      const bool check = sim_ParallelPathCheck;
      while (budget > 0 && impl.mBase.mTraveler.empty() && !impl.mPendingTravelers.empty()) {
        CAiPathFinder* const finder = dynamic_cast<CAiPathFinder*>(impl.mPendingTravelers.front());
        SJob* const job = finder != nullptr ? FindJob(finder) : nullptr;
        if (job == nullptr || job->mQueue != &queue || job->mStale) {
          break;
        }
        // sim_ParallelPathNoWait: a search no worker started is dropped and one still running is left to finish
        // unused; the loop below runs it, as with the switch off, instead of this thread waiting for it.
        CSimJobStream& stream = CSimJobStream::Get();
        if (sim_ParallelPathNoWait && !stream.IsDone(job->mTicket)) {
          if (stream.TryDrop(job->mTicket)) {
            ++phase.mDroppedAtTurn;
          } else {
            ++phase.mRunningAtTurn;
            if (sim_ParallelPathCancel) {
              job->mCancel.store(true, std::memory_order_relaxed); // left unused: it stops at its next expansion
            }
          }
          job->mStale = true;
          break;
        }
        stream.Finish(job->mTicket); // runs here if no worker has taken it yet
        job->mStale = true;          // taken or refused once
        const SQuery& query = job->mQuery;
        if (job->mStopped) {
          break;
        }
        if (!(budget > query.mExpandCount)) {
          ++phase.mRefusedBudget; // the serial search would still be in flight at the end of this tick
          break;
        }
        if (!Valid(phase, *job)) {
          break;
        }
        if (check) {
          // The search on its turn, as the loop runs it, compared with the one run ahead.
          impl.mBase.BeginQuery(*finder, *impl.mOwner);
          impl.mBase.mBudget = budget;
          PathQueue::ImplBase::Step step;
          {
            const TraversePassScope traversePass(impl.mBase.CurrentTraveler());
            step = impl.mBase.WorkOnce(impl.mBase);
          }
          budget = impl.mBase.mBudget;
          fa::vector<SOCellPos> cells;
          (void)impl.mBase.BuildPath(impl.mBase.mClosestCell, cells);
          const bool reached = step == PathQueue::ImplBase::Step::GoalReached;
          const bool same = step != PathQueue::ImplBase::Step::BudgetExhausted && reached == query.mReachedGoal &&
            impl.mBase.mExpandCount == query.mExpandCount && impl.mBase.mPathCap == query.mPathCap &&
            impl.mBase.mClusterMap == query.mClusterMap &&
            std::memcmp(&impl.mBase.mClosestCell, &query.mClosestCell, sizeof(SOCellPos)) == 0 &&
            std::memcmp(&impl.mBase.mClosestDistance, &query.mClosestDistance, sizeof(float)) == 0 &&
            cells.size() == query.mCells.size() &&
            (cells.empty() || std::memcmp(&cells[0], query.mCells.data(), cells.size() * sizeof(SOCellPos)) == 0);
          ++phase.mChecked;
          if (!same && ++phase.mMismatches <= 50u) {
            gpg::Warnf(
              "PATHAHEAD mismatch: step %d reached %d/%d expansions %d/%d cells %zu/%zu",
              static_cast<int>(step),
              reached ? 1 : 0,
              query.mReachedGoal ? 1 : 0,
              static_cast<int>(impl.mBase.mExpandCount),
              static_cast<int>(query.mExpandCount),
              static_cast<std::size_t>(cells.size()),
              query.mCells.size()
            );
          }
          if (step == PathQueue::ImplBase::Step::BudgetExhausted) {
            break; // in flight: the loop continues it
          }
          impl.mBase.FinishQuery(reached);
          continue;
        }
        // Taken: what the serial loop does around this search, with its result.
        impl.mBase.BeginQuery(*finder, *impl.mOwner);
        impl.mBase.mBudget = budget - query.mExpandCount;
        impl.mBase.mExpandCount = query.mExpandCount;
        impl.mBase.mClosestCell = query.mClosestCell;
        impl.mBase.mClosestDistance = query.mClosestDistance;
        budget = impl.mBase.mBudget;
        impl.mBase.FinishQueryWithCells(query.mReachedGoal, query.mCells);
        ++phase.mTaken;
        phase.mTakenExpansions += static_cast<std::uint64_t>(query.mExpandCount);
      }
    }
  };

  void PATH_BeginArmiesPhase(
    Sim& sim
  )
  {
    PathQueueAhead::Begin(sim);
  }

  void PATH_BeforeArmyTick(
    std::size_t
  )
  {}

  void PATH_EndArmiesPhase()
  {
    PathQueueAhead::End();
  }

  void PATH_AheadBarrierSlow(
    const EPathAheadWrite cause
  ) noexcept
  {
    PathQueueAhead::Barrier(cause);
  }

  void PATH_AheadQueued(
    CAiPathFinder& finder
  )
  {
    PathQueueAhead::Queued(finder);
  }

  void PATH_AheadFinderWrite(
    const CAiPathFinder& finder,
    const bool structural
  )
  {
    PathQueueAhead::FinderWrite(finder, structural);
  }
#else
  bool sim_ParallelPath = false;
  bool sim_ParallelPathCheck = false;
  std::atomic<bool> gPathAheadActive{false};
  struct PathQueueAhead
  {};

  void PATH_BeginArmiesPhase(
    Sim&
  )
  {}

  void PATH_BeforeArmyTick(
    std::size_t
  )
  {}

  void PATH_EndArmiesPhase() {}

  void PATH_AheadBarrierSlow(
    EPathAheadWrite
  ) noexcept
  {}

  void PATH_AheadQueued(
    CAiPathFinder&
  )
  {}

  void PATH_AheadFinderWrite(
    const CAiPathFinder&,
    bool
  )
  {}
#endif

  void PathQueue::Work(
    int& budget
  )
  {
    // Engine addition (flow-field pathing): what the queue did, for PATHSTATS (FlowField.h), kept only with the
    // feature on or `path_PathStats` set, so a normal game pays nothing for it. Nothing in the sim reads it.
    const bool statsOn = SCFA_IsSimFixActive(EScfaSimFix::FlowFieldPathing) || FLOW_PathStatsWanted();
    tPathStatsOn = statsOn;
    const auto workStarted = statsOn ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    std::uint64_t shadowNanoseconds = 0; // path_ShadowAStar: kept out of this queue's own time
    SPathQueueStats& stats = FLOW_Stats();
    ++stats.workCalls;

    // Engine addition (flow-field pathing): only a session that has it on ever makes a cache.
    CFlowFieldCache* const flowCache =
      SCFA_IsSimFixActive(EScfaSimFix::FlowFieldPathing) ? &FLOW_CacheFor(this) : nullptr;
    if (flowCache != nullptr) {
      flowCache->Tick();
    }

#if SCFA_ARCH_64BIT
    const bool replayUsable = ReplayUsable(flowCache);
#endif
#if SCFA_ARCH_64BIT
    // Engine addition (sim_ParallelPath, PathAhead.h): the searches run ahead for this queue, while each is the one
    // the loop below would run and would end within the budget.
    PathQueueAhead::Take(*this, budget);
#endif

    while (budget > 0) {
      Impl& impl = *mImpl;

      if (impl.mBase.mTraveler.empty()) {
        if (impl.mPendingTravelers.empty()) {
          // Nothing queued; the remaining budget goes unspent.
          break;
        }

#if SCFA_ARCH_64BIT
        // Engine addition (sim_PathReplay): a repeat of a recorded search whose reads all hold is handed over.
        const SReplayRecord* replayExpected = nullptr;
        if (replayUsable && PathQueueReplay::TryTake(impl, budget, replayExpected)) {
          continue;
        }
#endif
        impl.mBase.BeginQuery(*impl.mPendingTravelers.front(), *impl.mOwner);
#if SCFA_ARCH_64BIT
        if (replayUsable) {
          PathQueueReplay::Begin(impl, replayExpected);
        }
#endif
        if (flowCache != nullptr) {
          BeginFlowQuery(*flowCache, *impl.mBase.CurrentTraveler(), impl.mPendingTravelers, *impl.mOwner);
        }
        // path_ShadowAStar: every other request runs the original search before the queue's own, the rest after,
        // so the cluster data whichever runs first builds (and pays for) favours neither side.
        if (flowCache != nullptr && FLOW_ShadowAStar() && (stats.shadowPaths & 1u) == 0u) {
          shadowNanoseconds += RunShadowSearch(impl.mBase, *impl.mOwner, stats);
          ShadowedFirst().insert(impl.mBase.CurrentTraveler());
        }
      }

      // "!mTraveler.empty()", PathQueue.cpp:169
      assert(!impl.mBase.mTraveler.empty());

      // Engine addition (flow-field pathing): the field grows within its own allowance for the tick, and the unit's
      // search runs at once, joining whatever the field has settled (settled cells are final).
      CFlowField* const field = (flowCache != nullptr) ? flowCache->mActive : nullptr;
      if (field != nullptr) {
        field->mLastUsedTick = flowCache->mTick;
        if (!field->Complete() && flowCache->mFieldAllowance > 0) {
          (void)field->Build(flowCache->mFieldAllowance, *impl.mBase.CurrentTraveler(), stats.fieldExpansions);
        }
      }

      impl.mBase.mBudget = budget;
      ImplBase::Step step;
      bool joinedField = false;
#if SCFA_ARCH_64BIT
      SReplayRecorder* const replayRecorder = PathQueueReplay::BeginPass(impl, replayUsable);
#endif
      {
        const TraversePassScope traversePass(impl.mBase.CurrentTraveler());
        const FlowPassScope flowPass(field);
        step = impl.mBase.WorkOnce(impl.mBase);
        joinedField = tFlowPassJoined;
      }
#if SCFA_ARCH_64BIT
      PathQueueReplay::EndPass();
#endif
      budget = impl.mBase.mBudget;

      if (step == ImplBase::Step::BudgetExhausted) {
        // "cpuBudget <= 0", PathQueue.cpp:179
        assert(budget <= 0);
#if SCFA_ARCH_64BIT
        PathQueueReplay::Cut(replayRecorder);
#endif
      } else {
        const CFlowField* const joined = joinedField ? field : nullptr;
        if (const int logAbove = FLOW_LogLongSearches(); logAbove > 0 && impl.mBase.mExpandCount > logAbove) {
          const auto* const finder = dynamic_cast<const CAiPathFinder*>(impl.mBase.CurrentTraveler());
          if (finder != nullptr && finder->mUnit != nullptr) {
            const Wm3::Vec3f& pos = finder->mUnit->GetPosition();
            gpg::Logf(
              "LONGPATH unit %d at (%.0f,%.0f) goal [%d,%d,%d,%d] inner [%d,%d,%d,%d] fits %u expansions %d reached %d "
              "closest (%d,%d) field %d",
              static_cast<int>(finder->mUnit->GetEntityId()),
              static_cast<double>(pos.x),
              static_cast<double>(pos.z),
              finder->mGoal.minX,
              finder->mGoal.minZ,
              finder->mGoal.maxX,
              finder->mGoal.maxZ,
              finder->mGoal.aux0,
              finder->mGoal.aux1,
              finder->mGoal.aux2,
              finder->mGoal.aux3,
              static_cast<unsigned>(finder->mGoalBoundaryFits),
              static_cast<int>(impl.mBase.mExpandCount),
              step == ImplBase::Step::GoalReached ? 1 : 0,
              static_cast<int>(impl.mBase.mClosestCell.x),
              static_cast<int>(impl.mBase.mClosestCell.z),
              field != nullptr ? 1 : 0
            );
          }
        }
        if (flowCache != nullptr && FLOW_ShadowAStar() && ShadowedFirst().erase(impl.mBase.CurrentTraveler()) == 0u) {
          shadowNanoseconds += RunShadowSearch(impl.mBase, *impl.mOwner, stats);
        }
#if SCFA_ARCH_64BIT
        PathQueueReplay::SFinishScope replayFinish(replayRecorder);
#endif
        impl.mBase.FinishQuery(step == ImplBase::Step::GoalReached, joined);
#if SCFA_ARCH_64BIT
        PathQueueReplay::Finish(replayRecorder, impl.mBase, step, replayFinish.mCells);
#endif
        ++stats.pathsFinished;
        {
          const std::int32_t spent = impl.mBase.mExpandCount;
          const int bucket = spent <= 50 ? 0 : spent <= 500 ? 1 : spent <= 5000 ? 2 : 3;
          ++stats.pathsByCost[bucket];
          stats.expansionsByCost[bucket] += static_cast<std::uint64_t>(spent);
        }
        if (field != nullptr) {
          ++stats.pathsWithField;
        }
        if (joined != nullptr) {
          ++stats.pathsFromField;
        }
        if (flowCache != nullptr) {
          flowCache->mActive = nullptr;
        }
      }
    }

    if (!statsOn) {
      return;
    }
    const Impl& impl = *mImpl;
    for (const IPathTraveler* const waiting : impl.mPendingTravelers) {
      (void)waiting;
      ++stats.waitingTravelerTicks;
    }
    if (!impl.mBase.mTraveler.empty()) {
      ++stats.waitingTravelerTicks;
    }
    stats.workNanoseconds +=
      static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - workStarted).count()
      ) -
      shadowNanoseconds;
    stats.shadowNanoseconds += shadowNanoseconds;
  }

  /**
   * Address: 0x00765DD0 (FUN_00765DD0)
   *
   * IDA signature:
   * void __userpurge sub_765DD0(int *pBudget@<esi>, Moho::PathQueue *arg0, Moho::CAiPathFinder *a2);
   *
   * What it does:
   * Answers one path query synchronously instead of queueing it.
   *
   * The search state is a local `ImplBase` rather than the queue's own, so a
   * caller that needs an answer this instant cannot corrupt whatever query the
   * queue already has in flight. Only a single `WorkOnce` pass runs: whatever
   * the budget buys is what the traveller gets, and it is notified either way.
   */
  void PathQueue::WorkImmediate(
    int& budget,
    IPathTraveler& traveller
  )
  {
    ImplBase scratch;

    scratch.BeginQuery(traveller, *mImpl->mOwner);

    // "!mTraveler.empty()", PathQueue.cpp:169
    assert(!scratch.mTraveler.empty());

    scratch.mBudget = budget;
    ImplBase::Step step;
    {
      const TraversePassScope traversePass(scratch.CurrentTraveler());
      step = scratch.WorkOnce(scratch);
    }
    budget = scratch.mBudget;

    scratch.FinishQuery(step == ImplBase::Step::GoalReached);
  }

  void PathQueue::QueueTraveler(
    IPathTraveler& traveller
  )
  {
    mImpl->mPendingTravelers.push_back(&traveller);
  }

  /**
   * Address: 0x00701AD0 (FUN_00701AD0, Moho::PathQueue::Move)
   *
   * What it does:
   * Stores the new queue in the owner's slot, then deletes the previous one
   * (`~PathQueue` deletes its `Impl`) -- `scoped_ptr::reset` inlined.
   */
  void PathQueue::Move(
    PathQueue** const slot,
    PathQueue* const replacement
  ) noexcept
  {
    PathQueue* const previous = *slot;
    *slot = replacement;
    delete previous;
  }

  /**
   * Address: 0x0076B750 (FUN_0076B750, ??0OccupySourceBinding@Moho@@QAE@@Z_0)
   *
   * What it does:
   * Initializes one path occupation-source binding with null grid and
   * null footprint owners.
   */
  OccupySourceBinding::OccupySourceBinding()
    : mGrid(nullptr)
    , mFootprint(nullptr)
  {}

  /**
   * Address: 0x0076B760 (FUN_0076B760, ??0OccupySourceBinding@Moho@@QAE@@Z_1)
   *
   * What it does:
   * Initializes one path occupation-source binding with explicit grid and
   * footprint owners.
   */
  OccupySourceBinding::OccupySourceBinding(
    COGrid* const grid,
    SNamedFootprint* const footprint
  )
    : mGrid(grid)
    , mFootprint(footprint)
  {}

  /**
   * Address: 0x0076CB50 (FUN_0076CB50, ??0OccupySourceBinding@Moho@@QAE@@Z)
   *
   * What it does:
   * Copy-constructs one path occupation-source binding owner pair.
   */
  OccupySourceBinding::OccupySourceBinding(
    const OccupySourceBinding& other
  )
    : mGrid(other.mGrid)
    , mFootprint(other.mFootprint)
  {}

  /**
   * Address: 0x0076B770 (FUN_0076B770, Moho::OccupySourceBinding::GetOccupyData)
   *
   * What it does:
   * Builds one 9-lane HaStar occupation mask neighborhood for the supplied
   * world cell using footprint occupancy filtering.
   */
  void OccupySourceBinding::GetOccupationData(
    const int worldX,
    const int worldY,
    gpg::HaStar::OccupationData& outData
  )
  {
    constexpr std::size_t kOccupationResultColumnCount = 9u;
    constexpr std::size_t kMaxFootprintRows = 32u;
    constexpr std::size_t kMaxRowMaskCount = kOccupationResultColumnCount + kMaxFootprintRows;

    if (mFootprint == nullptr || mGrid == nullptr) {
      outData = {};
      return;
    }

    const std::uint32_t footprintWidth = static_cast<std::uint32_t>(mFootprint->mSizeX);
    const std::uint32_t footprintHeight = static_cast<std::uint32_t>(mFootprint->mSizeZ);
    const std::uint32_t activeRowCount =
      footprintHeight + static_cast<std::uint32_t>(kOccupationResultColumnCount - 1u);
    const std::uint32_t widthMask = (1u << footprintWidth) - 1u;

    std::array<std::uint32_t, kMaxRowMaskCount> rowMasks{};
    for (std::uint32_t row = 0; row < activeRowCount && row < rowMasks.size(); ++row) {
      rowMasks[row] = 0x1FFu;
      for (std::uint32_t x = 0; x < (footprintWidth + static_cast<std::uint32_t>(kOccupationResultColumnCount - 1u));
           ++x) {
        SOCellPos cellPos{};
        cellPos.x = static_cast<std::int16_t>(worldX + static_cast<int>(x));
        cellPos.z = static_cast<std::int16_t>(worldY + static_cast<int>(row));

        const EOccupancyCaps filteredCaps = OCCUPY_Filter(*mFootprint, *mGrid, cellPos, EOccupancyCaps::OC_ANY);
        if (filteredCaps == static_cast<EOccupancyCaps>(0u)) {
          const std::uint32_t shiftedMask = (widthMask << x) >> (footprintWidth - 1u);
          rowMasks[row] &= ~shiftedMask;
        }
      }
    }

    if (footprintHeight > 1u) {
      for (std::size_t column = 0; column < kOccupationResultColumnCount; ++column) {
        for (std::uint32_t y = 1u; y < footprintHeight; ++y) {
          rowMasks[column] &= rowMasks[column + y];
        }
      }
    }

    for (std::size_t i = 0; i < kOccupationResultColumnCount; ++i) {
      outData.mRows[i] = static_cast<std::uint16_t>(rowMasks[i]);
    }
  }

  /**
   * Address: 0x0076BA40 (FUN_0076BA40, ??0Impl@PathTables@Moho@@QAE@@Z)
   *
   * What it does:
   * Empty source and map vectors, then a fresh cluster cache: one
   * `ClusterCacheImpl` under a new shared count (`FUN_009356E0`).
   */
  PathTables::Impl::Impl()
  {
    gpg::HaStar::InitializeClusterCache(mClusterCache);
  }

  /**
   * Address: 0x0076CF30 (FUN_0076CF30, ??1Impl@PathTables@Moho@@QAE@@Z)
   *
   * What it does:
   * Member teardown in reverse order: the cluster cache's reference, then the
   * map and source vectors' storage. The maps themselves are `~PathTables`'.
   */
  PathTables::Impl::~Impl() = default;

  /**
   * Address: 0x0076B8C0 (FUN_0076B8C0, ??0PathTables@Moho@@QAE@@Z)
   *
   * What it does:
   * One occupancy source and one cluster map per footprint, in footprint index
   * order. Each map spans the whole grid with two hierarchy levels and pads
   * its cluster area by one cell around the footprint.
   */
  PathTables::PathTables(
    const SRuleFootprintsBlueprint& footprints,
    COGrid* const grid,
    const int width,
    const int height
  )
    : mImpl(new Impl())
  {
    mImpl->mWidth = width;
    mImpl->mHeight = height;

    const std::size_t footprintCount = footprints.mFootprints.size();
    mImpl->mSources.resize(footprintCount);
    mImpl->mMaps.resize(footprintCount);

    std::int32_t index = 0;
    for (const SNamedFootprint& entry : footprints.mFootprints) {
      SNamedFootprint& footprint = const_cast<SNamedFootprint&>(entry);
      if (index != footprint.mIndex) {
        gpg::HandleAssertFailure("i == fp.mIndex", 113, "c:\\work\\rts\\main\\code\\src\\sim\\PathTables.cpp");
      }

      OccupySourceBinding& source = mImpl->mSources[index];
      source.mGrid = grid;
      source.mFootprint = &footprint;

      gpg::Rect2i area{};
      area.x0 = -1;
      area.z0 = -1;
      area.x1 = static_cast<int>(footprint.mSizeX) + 1;
      area.z1 = static_cast<int>(footprint.mSizeZ) + 1;
      mImpl->mMaps[index] = new ClusterMap(
        &source, static_cast<unsigned int>(width), static_cast<unsigned int>(height), mImpl->mClusterCache, 2u, area
      );
      ++index;
    }
  }

  /**
   * Address: 0x0076BAC0 (FUN_0076BAC0, ??1PathTables@Moho@@QAE@@Z)
   *
   * What it does:
   * Deletes every cluster map, then the `Impl`.
   */
  PathTables::~PathTables()
  {
    for (ClusterMap* const map : mImpl->mMaps) {
      delete map;
    }
    delete mImpl;
  }

  /**
   * Address: 0x0076BC10 (FUN_0076BC10)
   */
  void PathTables::UpdateBackground(
    int* budget
  )
  {
    if (!budget || !mImpl) {
      return;
    }

    // /genpath one-shot pass forces "unlimited" budget through every cluster once.
    if (IsGenPathEnabled() && gGenPathWarmupPending) {
      for (ClusterMap* const cluster : mImpl->mMaps) {
        if (cluster != nullptr) {
          *budget = INT_MAX;
          cluster->BackgroundWork(*budget);
        }
      }
      gGenPathWarmupPending = false;
    }

    for (ClusterMap* const cluster : mImpl->mMaps) {
      if (cluster != nullptr) {
        cluster->BackgroundWork(*budget);
      }
    }
  }

  // ---------------------------------------------------------------------

  /// True when `cluster` points at committed, writable private heap memory,
  /// which every live `ClusterMap` does (`::operator new(sizeof(ClusterMap))`
  /// in the `PathTables` constructor). A pointer into the image, a reserved
  /// or free region, or a read-only page is corruption by definition.
  [[nodiscard]] bool ClusterMapPointerLooksLive(
    const ClusterMap* const cluster
  ) noexcept
  {
    MEMORY_BASIC_INFORMATION info{};
    if (::VirtualQuery(cluster, &info, sizeof(info)) != sizeof(info)) {
      return false;
    }
    if (info.State != MEM_COMMIT || info.Type != MEM_PRIVATE) {
      return false;
    }

    constexpr DWORD kWritableMask = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if ((info.Protect & kWritableMask) == 0u || (info.Protect & PAGE_GUARD) != 0u) {
      return false;
    }

    // The object must fit inside the region it starts in; a pointer landing in
    // the last few bytes of a block is the signature of a mid-block overwrite.
    const auto address = reinterpret_cast<std::uintptr_t>(cluster);
    const auto regionEnd = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
    return (address + sizeof(ClusterMap)) <= regionEnd;
  }

  /// Emits one line per corrupt lane entry, plus the whole array on the first
  /// hit, so the shape of the damage is visible: a single bad slot means the
  /// `ClusterMap` block was recycled, whereas several bad slots (or a wrecked
  /// begin/end pair) mean the pointer array itself was overwritten.
  void ReportCorruptClusterMapLane(
    const PathTables::Impl* const impl,
    ClusterMap** const slot,
    const ClusterMap* const cluster
  ) noexcept
  {
    static bool sDumpedLane = false;

    char line[256];
    MEMORY_BASIC_INFORMATION info{};
    const bool queried = ::VirtualQuery(cluster, &info, sizeof(info)) == sizeof(info);
    (void)std::snprintf(
      line,
      sizeof(line),
      "[CLUSTERLANE] bad slot=%p index=%d cluster=%p state=%08lX type=%08lX protect=%08lX\n",
      static_cast<const void*>(slot),
      static_cast<int>(slot - impl->mMaps.begin()),
      static_cast<const void*>(cluster),
      queried ? info.State : 0ul,
      queried ? info.Type : 0ul,
      queried ? info.Protect : 0ul
    );
    ::OutputDebugStringA(line);

    if (sDumpedLane) {
      return;
    }
    sDumpedLane = true;

    (void)std::snprintf(
      line,
      sizeof(line),
      "[CLUSTERLANE] impl=%p first=%p last=%p end=%p count=%d\n",
      static_cast<const void*>(impl),
      static_cast<const void*>(impl->mMaps.begin()),
      static_cast<const void*>(impl->mMaps.end()),
      static_cast<const void*>(impl->mMaps.begin() + impl->mMaps.capacity()),
      static_cast<int>(impl->mMaps.size())
    );
    ::OutputDebugStringA(line);

    for (ClusterMap** it = impl->mMaps.begin(); it != impl->mMaps.end(); ++it) {
      (void)std::snprintf(
        line,
        sizeof(line),
        "[CLUSTERLANE]   [%d] = %p\n",
        static_cast<int>(it - impl->mMaps.begin()),
        static_cast<const void*>(*it)
      );
      ::OutputDebugStringA(line);
    }
  }

  /**
   * Address: 0x0076BBD0 (FUN_0076BBD0, Moho::PathQueue::DirtyClusters)
   */
  void PathTables::DirtyClusters(
    const gpg::Rect2i& dirtyRect
  )
  {
    if (!mImpl) {
      return;
    }

    for (ClusterMap** it = mImpl->mMaps.begin(); it != mImpl->mMaps.end(); ++it) {
      ClusterMap* const cluster = *it;
      if (!cluster) {
        continue;
      }

      static const ClusterMap* sVerifiedLanes[32]{};
      const std::ptrdiff_t lane = it - mImpl->mMaps.begin();
      const bool cached = lane < std::ssize(sVerifiedLanes) && sVerifiedLanes[lane] == cluster;
      if (!cached) {
        if (!ClusterMapPointerLooksLive(cluster)) {
          ReportCorruptClusterMapLane(mImpl, it, cluster);
          continue;
        }
        if (lane < std::ssize(sVerifiedLanes)) {
          sVerifiedLanes[lane] = cluster;
        }
      }

      cluster->DirtyRect(dirtyRect);
    }

    // Engine addition (flow-field pathing): a field over the changed cells read them as they were.
    FLOW_InvalidateRect(dirtyRect);
  }

  // Static cached RType slot for the placeholder `PathQueue` type;
  // populated lazily by `gpg::RRef_PathQueue` via cached lookup.
  gpg::RType* PathQueue::sType = nullptr;
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls gpg::LookupRType. See StaticInitPhase.h.
GPG_PREREGISTER_INIT(
  RegisterPathQueueTypeInfo_96e1d0,
  moho::RegisterPathQueueTypeInfo
)
GPG_PREREGISTER_INIT(
  RegisterPathQueueImplTypeInfo_96e1d0,
  moho::RegisterPathQueueImplTypeInfo
)
