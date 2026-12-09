// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "PathTables.h"
#include "gpg/core/utils/Logging.h"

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
#include <typeinfo>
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

  /** The running pass's `CAiPathFinder`, or null outside a pass or for any other traveler. */
  [[nodiscard]] const moho::CAiPathFinder* PassFinder() noexcept
  {
    return tTraverseCache.mFinder;
  }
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
    if (!sim_PathTraverseCache || cache.mPassDepth <= 0) {
      return traveler.CanTraverseCell(cell);
    }
    static_assert(sizeof(SOCellPos) == sizeof(std::uint32_t), "the cell is its own 32-bit key");
    std::uint32_t key;
    std::memcpy(&key, &cell, sizeof(key));
    if (const bool* const known = cache.answers.Find(key)) {
      return *known;
    }
    const bool traversable = traveler.CanTraverseCell(cell);
    (void)cache.answers.Insert(key, traversable);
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
    // "mTraveler.empty()", PathQueue.cpp:148
    assert(mTraveler.empty());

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
    mTraveler.push_back(&traveler);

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

    while (budget > 0) {
      Impl& impl = *mImpl;

      if (impl.mBase.mTraveler.empty()) {
        if (impl.mPendingTravelers.empty()) {
          // Nothing queued; the remaining budget goes unspent.
          break;
        }

        impl.mBase.BeginQuery(*impl.mPendingTravelers.front(), *impl.mOwner);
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
      {
        const TraversePassScope traversePass(impl.mBase.CurrentTraveler());
        const FlowPassScope flowPass(field);
        step = impl.mBase.WorkOnce(impl.mBase);
        joinedField = tFlowPassJoined;
      }
      budget = impl.mBase.mBudget;

      if (step == ImplBase::Step::BudgetExhausted) {
        // "cpuBudget <= 0", PathQueue.cpp:179
        assert(budget <= 0);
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
        impl.mBase.FinishQuery(step == ImplBase::Step::GoalReached, joined);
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
