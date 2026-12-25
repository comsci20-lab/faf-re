// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/MotionPrepass.h"
#include "moho/console/CConCommand.h"
#include "moho/path/PathAhead.h"
#include "moho/math/AxisAlignedBounds.h"
#include "scfa/core/utils/Logging.h"
#include "moho/sim/COGrid.h"

#include <utility>
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <typeinfo>
#include <unordered_map>
#include <vector>

#include "legacy/math/X87Math.h"
#include "moho/containers/SCoordsVec2.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/SerializationError.h"
#include "moho/entity/Entity.h"
#include "moho/sim/CArmyImpl.h"
#include "moho/containers/BVIntSet.h"
#include "moho/entity/EntityDb.h"
#include "moho/collision/CColPrimitiveBase.h"
#include "moho/math/Vector3f.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/unit/core/Unit.h"
#include "moho/path/PathTables.h"
#include "moho/math/Box3.h"
#include "moho/sim/Sim.h"
#include "moho/sim/SOCellPos.h"
#include "moho/sim/STIMap.h"
#include "moho/sim/GridTraversalLine.h"
#include "moho/sim/SimThreadRole.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "platform/NanSign.h"

namespace
{
  using moho::AdvanceGridTraversalEdge;
  using moho::GetGridTraversalCell;
  using moho::GridTraversalLine;
  using moho::InitGridTraversalLine;
  using moho::IsGridTraversalBeyondEnd;

  // One collision cell spans 4 world units, so world -> cell is a shift by 2.
  inline constexpr int kWorldToCollisionCellShift = 2;
} // namespace

/**
 * Initializes grid-walker line state from segment endpoints and step size. Each axis whose end lies before its start is
 * negated so the walk always runs in the increasing direction, and the flip is recorded in that axis' mask.
 */
void moho::InitGridTraversalLine(
  GridTraversalLine& line,
  const std::int32_t step,
  const float xEnd,
  const float xStart,
  const float zStart,
  const float zEnd
) noexcept
{
  {
    line.step = step;

    if (!(xEnd >= xStart)) {
      line.x0 = platform::Minus(xStart);
      line.x1 = platform::Minus(xEnd);
      line.xMask = -step;
    } else {
      line.x0 = xStart;
      line.x1 = xEnd;
      line.xMask = 0;
    }

    std::int32_t zMask = 0;
    if (!(zEnd >= zStart)) {
      line.z0 = platform::Minus(zStart);
      line.z1 = platform::Minus(zEnd);
      zMask = -step;
    } else {
      line.z0 = zStart;
      line.z1 = zEnd;
    }

    line.dx = line.x1 - line.x0;
    line.dz = line.z1 - line.z0;
    line.zMask = zMask;

    const std::int32_t alignMask = -step;
    line.xEdge = fa::FloorToIntX87(line.x0) & alignMask;
    line.zEdge = fa::FloorToIntX87(line.z0) & alignMask;
  }
}

/**
 * Advances one grid-boundary edge (X or Z) based on segment crossing order.
 */
void moho::AdvanceGridTraversalEdge(
  GridTraversalLine& line
) noexcept
{
  const std::int32_t nextXEdge = line.xEdge + line.step;
  const std::int32_t nextZEdge = line.zEdge + line.step;

  const float xMetric = (static_cast<float>(nextXEdge) - line.x1) * line.dz;
  const float zMetric = (static_cast<float>(nextZEdge) - line.z1) * line.dx;
  if (zMetric > xMetric) {
    line.xEdge = nextXEdge;
  } else {
    line.zEdge = nextZEdge;
  }
}

/**
 * Decodes current signed cell coordinates from masked traversal edge state.
 */
void moho::GetGridTraversalCell(
  const GridTraversalLine& line,
  std::int32_t& outX,
  std::int32_t& outZ
) noexcept
{
  outX = line.xEdge ^ line.xMask;
  outZ = line.zEdge ^ line.zMask;
}

/**
 * Returns true once traversal edges move past the segment end coordinates.
 */
bool moho::IsGridTraversalBeyondEnd(
  const GridTraversalLine& line
) noexcept
{
  return static_cast<float>(line.xEdge) > line.x1 || static_cast<float>(line.zEdge) > line.z1;
}

namespace
{
  constexpr std::uint32_t kLineQueryEntitySpanTypeMask = 0x0D00u;
  constexpr float kWorldToOccupancyCellScale = 0.25f;

  /**
   * Added in our engine implementation: per-thread dedup for occupancy gathers run on
   * CSimWorkerPool workers.
   *
   * It sets `CollisionShapeBase::mMarked` on each shape it collects and clears the marks after the
   * walk. Every query is therefore a write to shared shapes, and two gathers running at once would
   * corrupt each other's marks.
   *
   * On a worker, the same walk dedups through this thread-private set instead: same shapes, same
   * order, no shared writes. A generation stamp makes `Begin` O(1), so the table is never cleared
   * between queries.
   */
  class GatherVisitSet
  {
  public:
    void Begin() noexcept
    {
      if (++mStamp == 0u) {
        std::fill(mSlots.begin(), mSlots.end(), Slot{});
        mStamp = 1u;
      }
      mSize = 0u;
    }

    /// True the first time `shape` is seen since `Begin`.
    [[nodiscard]] bool Insert(
      const moho::CollisionShapeBase* const shape
    )
    {
      if ((mSize + 1u) * 2u > mSlots.size()) {
        Grow();
      }
      return Place(shape);
    }

  private:
    struct Slot
    {
      const moho::CollisionShapeBase* shape = nullptr;
      std::uint32_t stamp = 0u;
    };

    [[nodiscard]] bool Place(
      const moho::CollisionShapeBase* const shape
    ) noexcept
    {
      const std::size_t mask = mSlots.size() - 1u;
      // Fibonacci hashing of the pointer; shapes are at least 4-byte aligned.
      std::size_t index = static_cast<std::size_t>((reinterpret_cast<std::uintptr_t>(shape) >> 2) * 2654435761u) & mask;
      for (;;) {
        Slot& slot = mSlots[index];
        if (slot.stamp != mStamp) {
          slot.shape = shape;
          slot.stamp = mStamp;
          ++mSize;
          return true;
        }
        if (slot.shape == shape) {
          return false;
        }
        index = (index + 1u) & mask;
      }
    }

    void Grow()
    {
      std::vector<Slot> previous = std::move(mSlots);
      mSlots.assign(previous.empty() ? 256u : previous.size() * 2u, Slot{});
      mSize = 0u;
      for (const Slot& slot : previous) {
        if (slot.stamp == mStamp) {
          (void)Place(slot.shape);
        }
      }
    }

    std::vector<Slot> mSlots;
    std::uint32_t mStamp = 0u;
    std::size_t mSize = 0u;
  };

  thread_local GatherVisitSet tGatherVisits;

  /**
   * Claims `shape` for the current gather.
   */
  [[nodiscard]] bool ClaimGatherShape(
    moho::CollisionShapeBase* const shape,
    const bool useSharedMarks
  )
  {
    if (useSharedMarks) {
      if (shape->mMarked != 0u) {
        return false;
      }
      shape->mMarked = 1u;
      return true;
    }
    return tGatherVisits.Insert(shape);
  }

  /**
   * Walks the occupancy grid along a 2-D line between (lineEnd.x, lineStart.z) and (lineStart.x, lineEnd.z), gathering
   * each unmarked `CollisionShapeBase*` it visits into `outSpans`.
   */
  std::int32_t MarchLineAndGatherCollisionSpans(
    moho::EntityOccupationManager& manager,
    scfa::core::FastVectorInline<moho::CollisionShapeBase*>& outSpans,
    const moho::math::Vector3f& lineStart,
    const moho::math::Vector3f& lineEnd
  )
  {
    outSpans.ResetStorageToInline();

    GridTraversalLine line{};
    InitGridTraversalLine(
      line,
      1,
      lineEnd.x * kWorldToOccupancyCellScale,
      lineStart.x * kWorldToOccupancyCellScale,
      lineStart.z * kWorldToOccupancyCellScale,
      lineEnd.z * kWorldToOccupancyCellScale
    );

    moho::EntityCollisionCellNode** const entityBuckets = manager.mEntityBuckets;
    moho::EntityCollisionCellNode** const unitBuckets = manager.mUnitBuckets;

    // Pool workers must not write `mMarked` on shared shapes; see `GatherVisitSet`.
    const bool useSharedMarks = !moho::IsSimWorkerThread();
    if (!useSharedMarks) {
      tGatherVisits.Begin();
    }

    while (!IsGridTraversalBeyondEnd(line)) {
      std::int32_t cellX = 0;
      std::int32_t cellZ = 0;
      GetGridTraversalCell(line, cellX, cellZ);

      const std::int32_t bucketIndex = manager.mLastIndex & (cellX + (cellZ << manager.mGridWidthShift));
      if (entityBuckets != nullptr) {
        for (moho::EntityCollisionCellNode* node = entityBuckets[bucketIndex]; node != nullptr; node = node->next) {
          moho::CollisionShapeBase* const shape = node->owner;
          if ((shape->mBucketFlags & kLineQueryEntitySpanTypeMask) == 0u || !ClaimGatherShape(shape, useSharedMarks)) {
            continue;
          }

          outSpans.PushBack(shape);
        }
      }

      if (unitBuckets != nullptr) {
        for (moho::EntityCollisionCellNode* node = unitBuckets[bucketIndex]; node != nullptr; node = node->next) {
          moho::CollisionShapeBase* const shape = node->owner;
          if (!ClaimGatherShape(shape, useSharedMarks)) {
            continue;
          }

          outSpans.PushBack(shape);
        }
      }

      AdvanceGridTraversalEdge(line);
    }

    const std::int32_t count = static_cast<std::int32_t>(outSpans.end_ - outSpans.start_);
    if (useSharedMarks) {
      for (std::int32_t index = 0; index < count; ++index) {
        outSpans.start_[index]->mMarked = 0u;
      }
    }
    return count;
  }

  /// Here the shapes go into a vector of their own, and the owners into the
  /// caller's.
  using GatheredShapes = scfa::core::FastVectorN<moho::CollisionShapeBase*, 20>;

  std::int32_t CopyGatheredOwners(
    const GatheredShapes& shapes,
    scfa::core::FastVectorInline<moho::Entity*>& outEntities
  )
  {
    outEntities.ResetStorageToInline();
    for (moho::CollisionShapeBase* const* shape = shapes.start_; shape != shapes.end_; ++shape) {
      outEntities.PushBack(moho::CollisionShape<moho::Entity>::OwnerOf(*shape));
    }
    return static_cast<std::int32_t>(outEntities.end_ - outEntities.start_);
  }

  /**
   * Runs `MarchLineAndGatherCollisionSpans` on the caller's own vector, then rewrites each `CollisionShapeBase*` in
   * place as its owning `Entity*` (`add reg, -4Ch`, the `CollisionShape<Entity>` base offset).
   */
  std::int32_t GatherUnmarkedEntitiesInLine(
    moho::EntityOccupationManager& manager,
    scfa::core::FastVectorInline<moho::Entity*>& outEntities,
    const moho::math::Vector3f& lineStart,
    const moho::math::Vector3f& lineEnd
  )
  {
    GatheredShapes shapes;
    (void)MarchLineAndGatherCollisionSpans(manager, shapes, lineStart, lineEnd);
    return CopyGatheredOwners(shapes, outEntities);
  }

  using TypeInfo = moho::COGridTypeInfo;

  [[nodiscard]] TypeInfo& GetCOGridTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] std::uint32_t GetCoGridMapWidthMinusOne(
    const moho::Sim* const sim
  ) noexcept
  {
    const moho::CHeightField* const field = sim->mMapData->GetHeightField();
    return static_cast<std::uint32_t>(field->width - 1);
  }

  [[nodiscard]] std::uint32_t GetCoGridMapHeightMinusOne(
    const moho::Sim* const sim
  ) noexcept
  {
    const moho::CHeightField* const field = sim->mMapData->GetHeightField();
    return static_cast<std::uint32_t>(field->height - 1);
  }

  [[nodiscard]] std::uint16_t ClampCollisionCellStartToU16(
    const int value
  ) noexcept
  {
    if (value <= 0) {
      return 0u;
    }
    if (value >= 0xFFFF) {
      return 0xFFFFu;
    }
    return static_cast<std::uint16_t>(value);
  }

  [[nodiscard]] std::uint16_t ClampCollisionCellExtentToU16(
    const int extentCandidate,
    const std::uint16_t startCell
  ) noexcept
  {
    const int maxExtent = 0xFFFF - static_cast<int>(startCell);
    int extent = extentCandidate;
    if (extent >= maxExtent) {
      extent = maxExtent;
    }
    if (extent < 0) {
      extent = 0;
    }
    return static_cast<std::uint16_t>(extent);
  }

} // namespace

namespace moho
{
  COGrid::COGrid(
    Sim* const simArg
  )
    : sim(simArg)
    , mEntityOccupationManager(GetCoGridMapWidthMinusOne(simArg), GetCoGridMapHeightMinusOne(simArg))
    , terrainOccupation(GetCoGridMapWidthMinusOne(simArg), GetCoGridMapHeightMinusOne(simArg))
    , waterOccupation(GetCoGridMapWidthMinusOne(simArg), GetCoGridMapHeightMinusOne(simArg))
    , mOccupation(GetCoGridMapWidthMinusOne(simArg), GetCoGridMapHeightMinusOne(simArg))
  {}

  EntityOccupationManager::EntityOccupationManager(
    const std::uint32_t width,
    const std::uint32_t height
  )
    : mWidth(static_cast<std::int32_t>(width >> 2))
    , mHeight(static_cast<std::int32_t>(height >> 2))
    , mLastIndex(0)
    , mGridWidthShift(
        mWidth > 0 ? static_cast<std::int32_t>(std::bit_width(static_cast<std::uint32_t>(mWidth)) - 1u) : -1
      )
    , mUnitBuckets(nullptr)
    , mPropBuckets(nullptr)
    , mEntityBuckets(nullptr)
    , mFreeNodeHead(nullptr)
    , mFreeNodeCount(0)
  {
    mLastIndex =
      static_cast<std::int32_t>((static_cast<std::uint32_t>(mWidth) * static_cast<std::uint32_t>(mHeight)) - 1u);

    const std::size_t bucketCount = static_cast<std::size_t>(mLastIndex + 1);
    const std::size_t bucketBytes = bucketCount * sizeof(void*);

    mUnitBuckets = static_cast<EntityCollisionCellNode**>(::operator new[](bucketBytes));
    mPropBuckets = static_cast<EntityCollisionCellNode**>(::operator new[](bucketBytes));
    mEntityBuckets = static_cast<EntityCollisionCellNode**>(::operator new[](bucketBytes));

    std::memset(mUnitBuckets, 0, bucketBytes);
    std::memset(mPropBuckets, 0, bucketBytes);
    std::memset(mEntityBuckets, 0, bucketBytes);

#if SCFA_ARCH_64BIT
    for (std::vector<std::uint64_t>& bits : mOccupiedBits) {
      bits.assign((bucketCount + 63u) / 64u, 0u);
    }
    mUnitArmyBits.assign(bucketCount, 0u);
#endif
  }

#if SCFA_ARCH_64BIT
  int EntityOccupationManager::OccupiedFamily(
    const EntityCollisionCellNode* const* const bucketHeads
  ) const noexcept
  {
    return bucketHeads == mUnitBuckets ? 0 : (bucketHeads == mPropBuckets ? 1 : 2);
  }

  void EntityOccupationManager::RebuildOccupiedBits()
  {
    ++gPropPlaceGeneration; // sim_PatrolCandidates: every bucket was relinked at once
    EntityCollisionCellNode* const* const families[] = {mUnitBuckets, mPropBuckets, mEntityBuckets};
    for (int family = 0; family < 3; ++family) {
      std::vector<std::uint64_t>& bits = mOccupiedBits[family];
      std::fill(bits.begin(), bits.end(), 0u);
      for (int bucket = 0; bucket <= mLastIndex; ++bucket) {
        if (families[family][bucket] != nullptr) {
          const auto bit = static_cast<std::uint32_t>(bucket);
          bits[bit >> 6u] |= 1ull << (bit & 63u);
        }
      }
    }
  }

  std::uint64_t EntityOccupationManager::UnitArmyBit(
    const CollisionShapeBase* const shape
  ) noexcept
  {
    const Entity* const owner = CollisionShape<Entity>::OwnerOf(const_cast<CollisionShapeBase*>(shape));
    const CArmyImpl* const army = owner->ArmyRef;
    if (army == nullptr) {
      return 1ull << 63u;
    }
    const auto index = static_cast<std::uint32_t>(army->mConstDat.mArmyIndex);
    return index < 63u ? (1ull << index) : (1ull << 63u);
  }

  void EntityOccupationManager::RebuildUnitArmyBits()
  {
    for (int bucket = 0; bucket <= mLastIndex; ++bucket) {
      std::uint64_t armies = 0u;
      for (const EntityCollisionCellNode* node = mUnitBuckets[bucket]; node != nullptr; node = node->next) {
        armies |= UnitArmyBit(node->owner);
      }
      mUnitArmyBits[static_cast<std::size_t>(bucket)] = armies;
    }
  }
#endif

  COGrid::~COGrid() = default;

  /**
   * Marks `mOccupation` set over `rect` by filling the rectangle extents.
   */
  void COGrid::OccupyRect(
    const scfa::Rect2i& rect
  )
  {
    mOccupation.FillRect(rect, true);
  }

  /**
   * Clears `mOccupation` bits over `rect`.
   */
  void COGrid::VacateRect(
    const scfa::Rect2i& rect
  )
  {
    mOccupation.FillRect(rect, false);
  }

  /**
   * Returns whether any `mOccupation` bit over `rect` is set.
   */
  bool COGrid::IsRectOccupied(
    const scfa::Rect2i& rect
  ) const
  {
    return mOccupation.GetRectOr(rect.x0, rect.z0, rect.x1 - rect.x0, rect.z1 - rect.z0, true);
  }

  EntityOccupationManager::~EntityOccupationManager()
  {
#if SCFA_ARCH_64BIT
    ++gPropPlaceGeneration; // sim_PatrolCandidates
#endif
    ::operator delete[](mUnitBuckets);
    ::operator delete[](mPropBuckets);
    ::operator delete[](mEntityBuckets);

    // ; the vector's own storage is released by ~vector.
    const int blockCount = static_cast<int>(mAllBlocks.size());
    for (int index = 0; index < blockCount; ++index) {
      ::operator delete[](mAllBlocks[index]);
    }
  }

  /**
   * Ensures free-node list contains at least `requiredFreeNodes` entries by
   * allocating 0x2000-node chunks (0x10000 bytes each) and linking them.
   */
  void EntityOccupationManager::EnsureSize(
    const int requiredFreeNodes
  )
  {
    while (mFreeNodeCount < requiredFreeNodes) {
      // 0x2000 nodes: 0x10000 bytes on x86.
      auto* chunk = static_cast<EntityCollisionCellNode*>(::operator new[](0x2000u * sizeof(EntityCollisionCellNode)));
      for (int i = 0; i < 0x1FFF; ++i) {
        chunk[i].next = &chunk[i + 1];
      }

      chunk[0x1FFF].next = mFreeNodeHead;
      mFreeNodeHead = chunk;

      mAllBlocks.push_back(chunk);
      mFreeNodeCount += 0x2000;
    }
  }

  /**
   * Chooses the bucket array for a shape's family bits: units, props, then
   * entities/projectiles; shared by `AddColShapeAt` and `RemoveColShapeAt`.
   */
  static EntityCollisionCellNode** SelectBucketArray(
    EntityOccupationManager& grid,
    const std::uint32_t bucketFlags
  ) noexcept
  {
    if ((bucketFlags & 0x100u) != 0u) {
      return grid.mUnitBuckets;
    }
    if ((bucketFlags & 0x200u) != 0u) {
      return grid.mPropBuckets;
    }
    if ((bucketFlags & 0x0C00u) != 0u) {
      return grid.mEntityBuckets;
    }
    return nullptr;
  }

  /**
   * Pops one node from the grid free-list, tags ownership to `shape`, then
   * prepends it to the selected collision bucket chain.
   */
  void EntityOccupationManager::AddColShapeAt(
    CollisionShapeBase* const shape,
    const int bucketIndex
  )
  {
    if ((shape->mBucketFlags & 0x0F00u) == 0u) {
      return;
    }

    EntityCollisionCellNode** const bucketHeads = SelectBucketArray(*this, shape->mBucketFlags);
    if (bucketHeads == mUnitBuckets) {
      // Added in our engine implementation (sim_ParallelPath): path searches running ahead
      // read the unit buckets.
      PATH_AheadBarrier(EPathAheadWrite::UnitGrid);
    }
    EntityCollisionCellNode* const node = mFreeNodeHead;
    mFreeNodeHead = node->next;
    node->owner = shape;

    node->next = bucketHeads[bucketIndex];
    bucketHeads[bucketIndex] = node;
#if SCFA_ARCH_64BIT
    if (bucketHeads == mPropBuckets) {
      StampPropCell(bucketIndex); // sim_PatrolCandidates
    }
    const auto bit = static_cast<std::uint32_t>(bucketIndex);
    mOccupiedBits[OccupiedFamily(bucketHeads)][bit >> 6u] |= 1ull << (bit & 63u);
    if (bucketHeads == mUnitBuckets) {
      mUnitArmyBits[static_cast<std::size_t>(bucketIndex)] |= UnitArmyBit(shape);
    }
#endif

    --mFreeNodeCount;
    gUnitPlacesVersion += (shape->mBucketFlags >> 8u) & 1u;
#if SCFA_ARCH_64BIT
    gCollidePlacesVersion += (shape->mBucketFlags & 0x300u) != 0u ? 1u : 0u; // sim_MotionPrepass
#endif
  }

  void EntityOccupationManager::SaveBucketOrder(
    scfa::WriteArchive* const archive,
    const EntityDB& entities
  ) const
  {
    int entityCount = 0;
    for (const auto& [id, entity] : entities.mAllUnits) {
      entityCount += entity != nullptr ? 1 : 0;
    }
    archive->WriteInt(entityCount);
    for (const auto& [id, entity] : entities.mAllUnits) {
      if (entity != nullptr) {
        CollisionDBRect rect = *static_cast<const CollisionShape<Entity>*>(entity);
        archive->WriteUInt(id);
        archive->WriteBytes(&rect, sizeof(rect));
      }
    }

    EntityCollisionCellNode* const* const families[] = {mUnitBuckets, mPropBuckets, mEntityBuckets};
    for (EntityCollisionCellNode* const* const buckets : families) {
      for (int bucket = 0; bucket <= mLastIndex; ++bucket) {
        if (buckets[bucket] == nullptr) {
          continue;
        }

        archive->WriteInt(bucket);
        int count = 0;
        for (const EntityCollisionCellNode* node = buckets[bucket]; node != nullptr; node = node->next) {
          ++count;
        }
        archive->WriteInt(count);
        for (const EntityCollisionCellNode* node = buckets[bucket]; node != nullptr; node = node->next) {
          const Entity* const entity =
            static_cast<const Entity*>(static_cast<const CollisionShape<Entity>*>(node->owner));
          archive->WriteUInt(static_cast<unsigned int>(entity->id_));
        }
      }
      archive->WriteInt(-1);
    }
  }

  void EntityOccupationManager::LoadBucketOrder(
    scfa::ReadArchive* const archive,
    const EntityDB& entities
  )
  {
    EntityCollisionCellNode** const families[] = {mUnitBuckets, mPropBuckets, mEntityBuckets};
    for (EntityCollisionCellNode** const buckets : families) {
      for (int bucket = 0; bucket <= mLastIndex; ++bucket) {
        for (EntityCollisionCellNode* node = buckets[bucket]; node != nullptr;) {
          EntityCollisionCellNode* const next = node->next;
          node->owner = nullptr;
          node->next = mFreeNodeHead;
          mFreeNodeHead = node;
          ++mFreeNodeCount;
          node = next;
        }
        buckets[bucket] = nullptr;
      }
    }

    int entityCount = 0;
    archive->ReadInt(&entityCount);
    for (int index = 0; index < entityCount; ++index) {
      unsigned int id = 0u;
      archive->ReadUInt(&id);
      CollisionDBRect rect{};
      archive->ReadBytes(&rect, sizeof(rect));

      const auto found = entities.mAllUnits.find(id);
      if (found == entities.mAllUnits.end() || found->second == nullptr) {
        throw scfa::SerializationError("Keyframe: an entity with a saved grid rect was not loaded");
      }
      static_cast<CollisionDBRect&>(*static_cast<CollisionShape<Entity>*>(found->second)) = rect;
    }

    for (EntityCollisionCellNode** const buckets : families) {
      for (;;) {
        int bucket = -1;
        archive->ReadInt(&bucket);
        if (bucket < 0) {
          break;
        }
        if (bucket > mLastIndex) {
          throw scfa::SerializationError("Keyframe: a saved grid bucket is out of range");
        }

        int count = 0;
        archive->ReadInt(&count);
        archive->CheckCount(count);
        EnsureSize(count);
        EntityCollisionCellNode** link = &buckets[bucket];
        for (int index = 0; index < count; ++index) {
          unsigned int id = 0u;
          archive->ReadUInt(&id);

          const auto found = entities.mAllUnits.find(id);
          if (found == entities.mAllUnits.end() || found->second == nullptr) {
            throw scfa::SerializationError("Keyframe: an entity in a saved grid bucket was not loaded");
          }

          EntityCollisionCellNode* const node = mFreeNodeHead;
          mFreeNodeHead = node->next;
          --mFreeNodeCount;
          node->owner = static_cast<CollisionShape<Entity>*>(found->second);
          node->next = nullptr;
          *link = node;
          link = &node->next;
        }
      }
    }
#if SCFA_ARCH_64BIT
    RebuildOccupiedBits(); // every bucket was cleared and relinked above
    RebuildUnitArmyBits();
#endif
    ++gUnitPlacesVersion;
    ++gCollidePlacesVersion; // sim_MotionPrepass
  }

  /**
   * Removes `shape`'s node from the selected bucket chain and returns the node
   * to the grid free-list.
   */
  void EntityOccupationManager::RemoveColShapeAt(
    const int bucketIndex,
    CollisionShapeBase* const shape
  )
  {
    if ((shape->mBucketFlags & 0x0F00u) == 0u) {
      return;
    }

    EntityCollisionCellNode** const bucketHeads = SelectBucketArray(*this, shape->mBucketFlags);
    if (bucketHeads == mUnitBuckets) {
      // Added in our engine implementation (sim_ParallelPath): path searches running ahead
      // read the unit buckets.
      PATH_AheadBarrier(EPathAheadWrite::UnitGrid);
    }
    EntityCollisionCellNode** link = &bucketHeads[bucketIndex];
    EntityCollisionCellNode* node = *link;
    while (node->owner != shape) {
      link = &node->next;
      node = node->next;
    }

    *link = node->next;
#if SCFA_ARCH_64BIT
    if (bucketHeads == mPropBuckets) {
      StampPropCell(bucketIndex); // sim_PatrolCandidates
    }
    if (bucketHeads[bucketIndex] == nullptr) {
      const auto bit = static_cast<std::uint32_t>(bucketIndex);
      mOccupiedBits[OccupiedFamily(bucketHeads)][bit >> 6u] &= ~(1ull << (bit & 63u));
    }
    if (bucketHeads == mUnitBuckets) {
      // The removed unit's army may still have another unit here: the mask is the cell's remaining units' armies.
      std::uint64_t armies = 0u;
      for (const EntityCollisionCellNode* rest = bucketHeads[bucketIndex]; rest != nullptr; rest = rest->next) {
        armies |= UnitArmyBit(rest->owner);
      }
      mUnitArmyBits[static_cast<std::size_t>(bucketIndex)] = armies;
    }
#endif
    node->owner = nullptr;
    node->next = mFreeNodeHead;
    ++mFreeNodeCount;
    mFreeNodeHead = node;
    gUnitPlacesVersion += (shape->mBucketFlags >> 8u) & 1u;
#if SCFA_ARCH_64BIT
    gCollidePlacesVersion += (shape->mBucketFlags & 0x300u) != 0u ? 1u : 0u; // sim_MotionPrepass
#endif
  }

  CollisionShapeBase::~CollisionShapeBase()
  {
    if (mSpatialGrid != nullptr) {
      Remove();
    }
  }

  /**
   * Adds current shape membership into collision buckets for all covered cells.
   */
  void CollisionShapeBase::Add()
  {
    EntityOccupationManager& grid = *mSpatialGrid;
    const std::int32_t requiredNodes =
      static_cast<std::int32_t>(static_cast<std::uint32_t>(mWidth) * static_cast<std::uint32_t>(mHeight));
    grid.EnsureSize(requiredNodes);

    int rowBase = static_cast<int>(mStartX) + (static_cast<int>(mStartZ) << grid.mGridWidthShift);
    for (int row = 0; row < static_cast<int>(mHeight); ++row) {
      for (int col = 0; col < static_cast<int>(mWidth); ++col) {
        grid.AddColShapeAt(this, (rowBase + col) & static_cast<int>(grid.mLastIndex));
      }
      rowBase += grid.mWidth;
    }
  }

  /**
   * Removes current shape membership from collision buckets for all covered cells.
   */
  void CollisionShapeBase::Remove()
  {
    EntityOccupationManager& grid = *mSpatialGrid;
    int rowBase = static_cast<int>(mStartX) + (static_cast<int>(mStartZ) << grid.mGridWidthShift);
    for (int row = 0; row < static_cast<int>(mHeight); ++row) {
      for (int col = 0; col < static_cast<int>(mWidth); ++col) {
        grid.RemoveColShapeAt((rowBase + col) & static_cast<int>(grid.mLastIndex), this);
      }
      rowBase += grid.mWidth;
    }
  }

  namespace
  {
    /// Added in our engine implementation (sim_ParallelCoords): this thread's relink deferral slot,
    /// see DeferredRelink.
    thread_local CollisionShapeBase::DeferredRelink* tDeferredRelink = nullptr;
  } // namespace

  void CollisionShapeBase::SetDeferredRelinkSlot(
    DeferredRelink* const slot
  ) noexcept
  {
    tDeferredRelink = slot;
  }

  void CollisionShapeBase::RelinkTo(
    const CollisionDBRect& rect
  )
  {
    if (tDeferredRelink != nullptr) {
      // Added in our engine implementation: held back for the owner thread
      // (sim_ParallelCoords).
      tDeferredRelink->shape = this;
      tDeferredRelink->rect = rect;
      return;
    }
#if SCFA_ARCH_64BIT
    // sim_PatrolCandidates: a prop's collision shape changes only on its way here (UpdateRect); its blocks are stamped
    // even when it keeps its cells (a cell change stamps them through the unlink and link below anyway).
    if (
      mSpatialGrid != nullptr && !mSpatialGrid->mPropBlockStamps.empty() && (mBucketFlags & 0x100u) == 0u &&
      (mBucketFlags & 0x200u) != 0u
    ) {
      int rowBase = static_cast<int>(mStartX) + (static_cast<int>(mStartZ) << mSpatialGrid->mGridWidthShift);
      for (int row = 0; row < static_cast<int>(mHeight); ++row) {
        for (int col = 0; col < static_cast<int>(mWidth); ++col) {
          mSpatialGrid->StampPropCell((rowBase + col) & static_cast<int>(mSpatialGrid->mLastIndex));
        }
        rowBase += mSpatialGrid->mWidth;
      }
    }
#endif
    if (!rect.NotEqual(*this)) {
      return;
    }

    Remove();
    static_cast<CollisionDBRect&>(*this) = rect;
    Add();
  }

  /**
   * Reads primitive AABB, rebuilds quantized shape rectangle, and if changed:
   * removes old bucket membership, writes new rectangle, then re-adds membership.
   */
  void CollisionShapeBase::UpdateRect(
    const CColPrimitiveBase* const primitive
  )
  {
    CollisionDBRect rect{};
    if (primitive != nullptr) {
      (void)func_AABoxToRect(&rect, primitive->GetBoundingBox());
    }
    RelinkTo(rect);
  }

  /**
   * Rebuilds quantized collision-cell rectangle directly from bounds and
   * relinks bucket membership only when the rectangle changed.
   */
  void CollisionShapeBase::UpdateRect(
    const moho::math::AxisAlignedBox3f& bounds
  )
  {
    CollisionDBRect rect{};
    (void)func_AABoxToRect(&rect, bounds);
    RelinkTo(rect);
  }

  /// Added in our engine implementation: the occupation gather loads the next list node and the
  /// next cell's first node while it handles the current one (same results, same order).
  bool sim_GatherPrefetch = true;
  TConVar<bool> gTConVar_sim_GatherPrefetch(
    "sim_GatherPrefetch",
    "Occupation-grid gathers load the next cell's nodes ahead of time (same results, same order).",
    &sim_GatherPrefetch
  );

  /// Added in our engine implementation (64-bit builds): the occupation gather visits only the cells whose
  /// buckets hold an entity (`EntityOccupationManager::mOccupiedBits`); same results, same order. x86 always
  /// walks every cell.
  std::uint64_t gUnitPlacesVersion = 0u;

  bool sim_GatherOccupiedCells = true;
  TConVar<bool> gTConVar_sim_GatherOccupiedCells(
    "sim_GatherOccupiedCells",
    "Occupation-grid gathers skip cells with no entities, found 64 at a time (64-bit builds; same results, same "
    "order).",
    &sim_GatherOccupiedCells
  );

  bool sim_TargetSkipAllyCells = true;
  TConVar<bool> gTConVar_sim_TargetSkipAllyCells(
    "sim_TargetSkipAllyCells",
    "64-bit: a unit's target search skips grid cells whose units all belong to its army's allies (the search drops "
    "those units anyway; same targets, same order).",
    &sim_TargetSkipAllyCells
  );
  bool sim_TargetSkipAllyCellsCheck = false;

  std::uint64_t COGRID_AllyArmyBits(
    const BVIntSet& allies
  ) noexcept
  {
    std::uint64_t bits = 0u;
    std::uint32_t word = allies.mFirstWordIndex;
    for (const unsigned int* value = allies.mWords.start_; value != allies.mWords.end_; ++value, ++word) {
      const std::uint32_t base = word << 5u;
      if (base >= 63u) {
        break;
      }
      bits |= static_cast<std::uint64_t>(*value) << base;
    }
    return bits & ~(1ull << 63u);
  }
  TConVar<bool> gTConVar_sim_TargetSkipAllyCellsCheck(
    "sim_TargetSkipAllyCellsCheck",
    "With sim_TargetSkipAllyCells, also gather every cell and log a TARGETSKIP mismatch when the non-ally units differ "
    "(slow; for tests).",
    &sim_TargetSkipAllyCellsCheck
  );

  int GatherUnmarkedInRect(
    EntityOccupationManager& manager,
    scfa::core::FastVectorInline<CollisionShapeBase*>& outSpans,
    const CollisionDBRect& rect,
    const EEntityType flags,
    [[maybe_unused]] const std::uint64_t skipArmies = 0u
  )
  {
    outSpans.ResetStorageToInline();

    const int startX = static_cast<int>(rect.mStartX);
    const int startZ = static_cast<int>(rect.mStartZ);
    int currentRowBase = startX + (startZ << manager.mGridWidthShift);

    int xCount = static_cast<int>(rect.mWidth);
    const int maxXCount = manager.mWidth - startX;
    if (xCount >= maxXCount) {
      xCount = maxXCount;
    }

    int zCount = manager.mHeight - startZ;
    const int requestedZCount = static_cast<int>(rect.mHeight);
    if (requestedZCount < zCount) {
      zCount = requestedZCount;
    }

    EntityCollisionCellNode** const unitBuckets = manager.mUnitBuckets;
    EntityCollisionCellNode** const propBuckets = manager.mPropBuckets;
    EntityCollisionCellNode** const entityBuckets = manager.mEntityBuckets;

    // Pool workers must not write `mMarked` on shared shapes; see `GatherVisitSet`.
    const bool useSharedMarks = !IsSimWorkerThread();
    if (!useSharedMarks) {
      tGatherVisits.Begin();
    }

    const std::uint32_t flagBits = std::to_underlying(flags);
    const bool includeUnits = (flagBits & ENTITYTYPE_Unit) != 0u && unitBuckets != nullptr;
    const bool includeProps = (flagBits & ENTITYTYPE_Prop) != 0u && propBuckets != nullptr;
    const bool includeDynamic =
      (flagBits & (ENTITYTYPE_Projectile | ENTITYTYPE_Entity)) != 0u && entityBuckets != nullptr;
    const bool prefetch = sim_GatherPrefetch;

    // One cell: its units, then its props, then its entities and projectiles. `nextIndex` is the
    // cell visited next (-1: none), whose unit list the prefetch loads ahead.
    const auto visitCell = [&](const int bucketIndex, const int nextIndex) {
      if (includeUnits) {
        if (prefetch && nextIndex >= 0) {
          __builtin_prefetch(unitBuckets[nextIndex]);
        }
        for (EntityCollisionCellNode* node = unitBuckets[bucketIndex]; node; node = node->next) {
          if (prefetch && node->next != nullptr) {
            __builtin_prefetch(node->next);
          }
          CollisionShapeBase* const shape = node->owner;
          if (ClaimGatherShape(shape, useSharedMarks)) {
            outSpans.PushBack(shape);
          }
        }
      }

      if (includeProps) {
        for (EntityCollisionCellNode* node = propBuckets[bucketIndex]; node; node = node->next) {
          CollisionShapeBase* const shape = node->owner;
          if (ClaimGatherShape(shape, useSharedMarks)) {
            outSpans.PushBack(shape);
          }
        }
      }

      if (includeDynamic) {
        for (EntityCollisionCellNode* node = entityBuckets[bucketIndex]; node; node = node->next) {
          CollisionShapeBase* const shape = node->owner;
          if (((flagBits & shape->mBucketFlags) != 0u) && ClaimGatherShape(shape, useSharedMarks)) {
            outSpans.PushBack(shape);
          }
        }
      }
    };

#if SCFA_ARCH_64BIT
    // Added in our engine implementation (sim_GatherOccupiedCells): only the cells whose included buckets hold
    // a node, found 64 at a time in `mOccupiedBits`, in the same ascending order. A skipped cell has empty
    // buckets for every included family, so it adds nothing and the result is the same, element for element.
    // Rows whose cells would wrap through `mLastIndex` take the walk below.
    const bool occupiedOnly = sim_GatherOccupiedCells && zCount > 0 && xCount > 0 &&
      currentRowBase + (zCount - 1) * manager.mWidth + (xCount - 1) <= manager.mLastIndex;
    if (occupiedOnly) {
      const std::uint64_t* const unitBits = includeUnits ? manager.mOccupiedBits[0].data() : nullptr;
      const std::uint64_t* const propBits = includeProps ? manager.mOccupiedBits[1].data() : nullptr;
      const std::uint64_t* const entityBits = includeDynamic ? manager.mOccupiedBits[2].data() : nullptr;
      // Added in our engine implementation (sim_TargetSkipAllyCells): a units-only gather that drops `skipArmies`'
      // units skips a cell whose units are all theirs. Every unit that could come out of the gather and survive
      // the caller sits in a visited cell, and the visited cells keep their order, so those units come out in the
      // same order.
      const std::uint64_t* const armyBits =
        (skipArmies != 0u && includeUnits && !includeProps && !includeDynamic) ? manager.mUnitArmyBits.data() : nullptr;
      const std::uint64_t keepArmies = ~skipArmies;
      const auto occupiedWord = [&](const int word) {
        return (unitBits != nullptr ? unitBits[word] : 0u) | (propBits != nullptr ? propBits[word] : 0u) |
          (entityBits != nullptr ? entityBits[word] : 0u);
      };
      for (int row = 0; row < zCount; ++row) {
        const int rowStart = currentRowBase + row * manager.mWidth;
        const int rowEnd = rowStart + xCount; // one past the row's last cell
        int pending = -1;                     // an occupied cell found, visited once the next one is known
        for (int word = rowStart >> 6; (word << 6) < rowEnd; ++word) {
          std::uint64_t bits = occupiedWord(word);
          const int wordStart = word << 6;
          if (wordStart < rowStart) {
            bits &= ~0ull << (rowStart - wordStart);
          }
          if (rowEnd - wordStart < 64) {
            bits &= (1ull << (rowEnd - wordStart)) - 1u;
          }
          while (bits != 0u) {
            const int cell = wordStart + std::countr_zero(bits);
            bits &= bits - 1u;
            if (armyBits != nullptr && (armyBits[cell] & keepArmies) == 0u) {
              continue;
            }
            if (pending >= 0) {
              visitCell(pending, cell);
            }
            pending = cell;
          }
        }
        if (pending >= 0) {
          visitCell(pending, -1);
        }
      }
    } else
#endif
      if (zCount > 0) {
      do {
        if (xCount > 0) {
          int position = currentRowBase;
          int remainingX = xCount;
          do {
            const int bucketIndex = position & manager.mLastIndex;
            visitCell(bucketIndex, remainingX > 1 ? ((position + 1) & manager.mLastIndex) : -1);
            ++position;
            --remainingX;
          } while (remainingX != 0);
        }

        currentRowBase += manager.mWidth;
        --zCount;
      } while (zCount != 0);
    }

    const int count = static_cast<int>(outSpans.end_ - outSpans.start_);
    if (useSharedMarks) {
      for (int index = 0; index < count; ++index) {
        outSpans.start_[index]->mMarked = 0u;
      }
    }

    return count;
  }

  int EntityOccupationManager::GatherUnmarkedUnitsInRect(
    scfa::core::FastVectorInline<CollisionShapeBase*>& outSpans,
    const CollisionDBRect& rect,
    const EEntityType flags,
    const std::uint64_t skipArmies
  )
  {
    return GatherUnmarkedInRect(*this, outSpans, rect, flags, skipArmies);
  }

  int EntityOccupationManager::GatherUnmarkedEntities(
    scfa::core::FastVectorInline<Entity*>& outEntities,
    const CollisionDBRect& rect,
    const EEntityType flags,
    const std::uint64_t skipArmies
  )
  {
    GatheredShapes shapes;
    (void)GatherUnmarkedUnitsInRect(shapes, rect, flags, skipArmies);
    return CopyGatheredOwners(shapes, outEntities);
  }

  COGridTypeInfo::COGridTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(COGrid), this);
  }

  COGridTypeInfo::~COGridTypeInfo() = default;

  const char* COGridTypeInfo::GetName() const
  {
    return "COGrid";
  }

  void COGridTypeInfo::Init()
  {
    size_ = sizeof(COGrid);
    scfa::RType::Init();
    Finish();
  }

  void register_COGridTypeInfo()
  {
    (void)GetCOGridTypeInfo();
  }

  namespace
  {
    // Expose the mask explicitly so behavior code can keep using named bits
    // instead of raw hex.
    constexpr std::uint8_t kTerrainOccupancyMask = std::to_underlying(EOccupancyCaps::OC_LAND) |
      std::to_underlying(EOccupancyCaps::OC_SEABED) | std::to_underlying(EOccupancyCaps::OC_SUB);
  } // namespace

  /**
   * Sets the occupancy bits for `rect` in the terrain and/or water bitmaps selected by `caps`, then asks the sim path
   * tables to mark every path-cluster covering `rect` dirty so future path queries see the newly occupied cells.
   */
  void COGrid::ExecuteOccupy(
    const EOccupancyCaps caps,
    const scfa::Rect2i& rect
  )
  {
    const std::uint8_t capsBits = std::to_underlying(caps);
    const int rectWidth = rect.x1 - rect.x0;
    const int rectHeight = rect.z1 - rect.z0;

    if ((capsBits & kTerrainOccupancyMask) != 0u) {
      terrainOccupation.FillRect(rect.x0, rect.z0, rectWidth, rectHeight, true);
    }
    if ((capsBits & std::to_underlying(EOccupancyCaps::OC_WATER)) != 0u) {
      waterOccupation.FillRect(rect.x0, rect.z0, rectWidth, rectHeight, true);
    }
    sim->mPathTables->DirtyClusters(rect);
  }

  /**
   * Mirror of `ExecuteOccupy` — clears the same occupancy bits over `rect` and dirties the covering path clusters.
   * Freed cells become available for future construction / pathing again.
   */
  void COGrid::ReleaseOccupy(
    const EOccupancyCaps caps,
    const scfa::Rect2i& rect
  )
  {
    const std::uint8_t capsBits = std::to_underlying(caps);
    const int rectWidth = rect.x1 - rect.x0;
    const int rectHeight = rect.z1 - rect.z0;

    if ((capsBits & kTerrainOccupancyMask) != 0u) {
      terrainOccupation.FillRect(rect.x0, rect.z0, rectWidth, rectHeight, false);
    }
    if ((capsBits & std::to_underlying(EOccupancyCaps::OC_WATER)) != 0u) {
      waterOccupation.FillRect(rect.x0, rect.z0, rectWidth, rectHeight, false);
    }
    sim->mPathTables->DirtyClusters(rect);
  }

  namespace
  {
    /**
     * The footprint's cells at `origin`: (x, z, x + mSizeX, z + mSizeZ), from
     * the 16-bit origin words and the footprint's two size bytes.
     */
    [[nodiscard]] scfa::Rect2i FootprintRectAt(
      const SOCellPos& origin,
      const SFootprint& footprint
    ) noexcept
    {
      const int x0 = origin.x;
      const int z0 = origin.z;
      return scfa::Rect2i{x0, z0, x0 + footprint.mSizeX, z0 + footprint.mSizeZ};
    }
  } // namespace

  /**
   * Occupies the footprint's cells at `origin` with its own occupancy caps.
   */
  void COGrid::ExecuteOccupy(
    const SOCellPos& origin,
    const SFootprint& footprint
  )
  {
    ExecuteOccupy(footprint.mOccupancyCaps, FootprintRectAt(origin, footprint));
  }

  /**
   * Releases the footprint's cells at `origin`.
   */
  void COGrid::ReleaseOccupy(
    const SOCellPos& origin,
    const SFootprint& footprint
  )
  {
    ReleaseOccupy(footprint.mOccupancyCaps, FootprintRectAt(origin, footprint));
  }

  /**
   * Converts one world-space collision bounds lane into a quantized collision-cell rectangle and gathers unmarked
   * entity owners of `flags` from this grid's occupation manager into `outEntities`.
   */
  int COGrid::GatherUnmarkedEntities(
    const moho::math::AxisAlignedBox3f& bounds,
    const EEntityType flags,
    scfa::core::FastVectorInline<Entity*>& outEntities
  )
  {
    CollisionDBRect rect{};
    (void)func_AABoxToRect(&rect, bounds);
    return mEntityOccupationManager.GatherUnmarkedEntities(outEntities, rect, flags);
  }

  bool sim_GatherLargeBuffers = true;
  TConVar<bool> gTConVar_sim_GatherLargeBuffers(
    "sim_GatherLargeBuffers",
    "Give grid gathers large stack buffers so dense queries stay off the heap (same results).",
    &sim_GatherLargeBuffers
  );

  bool sim_SweptProbeEarlyOut = true;
  TConVar<bool> gTConVar_sim_SweptProbeEarlyOut(
    "sim_SweptProbeEarlyOut",
    "Swept path probes test units before the box overlap and stop at the first blocker (same results).",
    &sim_SweptProbeEarlyOut
  );

  bool sim_GatherReserve = true;
  TConVar<bool> gTConVar_sim_GatherReserve(
    "sim_GatherReserve",
    "Size EntitiesAroundPoint's result list once for every gathered entity instead of growing it (same results).",
    &sim_GatherReserve
  );

  namespace
  {
    // Inline window of the stack-local gather buffers below. A gather fills the
    // buffer in the same order whatever its capacity (the inline/heap choice
    // only decides where the elements live), so a larger window changes nothing
    // but the malloc/free pair. These locals are not part of any struct layout.
    constexpr std::size_t kGatherInlineCapacity = 256u;
    constexpr std::size_t kGatherBinaryCapacity = 20u;
    // `UnitIsBlocked`'s `CollisionResult` buffer (10 inline slots).
    constexpr std::size_t kUnitBlockedInlineCapacity = 32u;

    /**
     * A gather's stack buffer: the large inline window. Both are built; `Get` hands out the one
     * in use.
     */
    template <class T, std::size_t LargeCapacity, std::size_t BinaryCapacity>
    struct GatherScratch
    {
      scfa::core::FastVectorN<T, LargeCapacity> large{};
      scfa::core::FastVectorN<T, BinaryCapacity> binary{};

      [[nodiscard]] scfa::core::FastVectorInline<T>& Get() noexcept
      {
        if (sim_GatherLargeBuffers) {
          return large;
        }
        return binary;
      }
    };
  } // namespace

  [[nodiscard]] static moho::math::AxisAlignedBox3f BuildAxisAlignedBoundsFromOrientedBox(
    const moho::math::Box3f& box
  ) noexcept
  {
    return moho::AxisAlignedBoundsFromBox(box);
  }

  /**
   * AABB overlap as CollectEntitiesInBox. Written as `!(a > b)`, not `a <= b`,
   * so that a NaN bound compares unordered and passes, as the `ja` lets it.
   */
  /// Added in our engine implementation: a collect loop loads ahead what it reads per
  /// candidate: the bounds four candidates on, the collision primitive two on (same results,
  /// same order).
  bool sim_CollectPrefetch = true;
  TConVar<bool> gTConVar_sim_CollectPrefetch(
    "sim_CollectPrefetch",
    "Entity collision collects load each candidate's bounds and primitive ahead of time (same results).",
    &sim_CollectPrefetch
  );

  static void PrefetchCollectCandidates(
    Entity* const* const candidates,
    const int index,
    const int count
  ) noexcept
  {
    if (index + 4 < count) {
      if (const Entity* const ahead = candidates[index + 4]; ahead != nullptr) {
        __builtin_prefetch(&ahead->mAABox);
      }
    }
    if (index + 2 < count) {
      if (const Entity* const closer = candidates[index + 2]; closer != nullptr) {
        __builtin_prefetch(closer->CollisionExtents);
      }
    }
  }

  [[nodiscard]] static bool AxisAlignedBoundsOverlapEntityBounds(
    const moho::math::AxisAlignedBox3f& bounds,
    const Entity& entity
  ) noexcept
  {
    const moho::math::Vector3f& entityMin = entity.mAABox.Min;
    const moho::math::Vector3f& entityMax = entity.mAABox.Max;
    return !(bounds.Min.x > entityMax.x) && !(entityMin.x > bounds.Max.x) && !(bounds.Min.y > entityMax.y) &&
      !(entityMin.y > bounds.Max.y) && !(bounds.Min.z > entityMax.z) && !(entityMin.z > bounds.Max.z);
  }

  [[nodiscard]] static moho::math::AxisAlignedBox3f BuildAxisAlignedBoundsFromSphere(
    const moho::math::Sphere3f& sphere
  ) noexcept
  {
    moho::math::AxisAlignedBox3f bounds{};
    bounds.Min.x = sphere.Center.x - sphere.Radius;
    bounds.Min.y = sphere.Center.y - sphere.Radius;
    bounds.Min.z = sphere.Center.z - sphere.Radius;
    bounds.Max.x = sphere.Center.x + sphere.Radius;
    bounds.Max.y = sphere.Center.y + sphere.Radius;
    bounds.Max.z = sphere.Center.z + sphere.Radius;
    return bounds;
  }

  /**
   * Gathers unmarked candidate entities in one query box's collision-cell range, prefilters by cached per-entity AABB
   * overlap, then appends primitive `CollideBox` hits to `outCollisions`.
   */
  void COGrid::CollectEntitiesInBox(
    scfa::core::FastVectorN<CollisionResult, 10>& outCollisions,
    const EEntityType flags,
    const moho::math::Box3f& box
  )
  {
    const moho::math::AxisAlignedBox3f queryBounds = BuildAxisAlignedBoundsFromOrientedBox(box);

    GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
    scfa::core::FastVectorInline<Entity*>& gatheredEntities = gatherScratch.Get();
    const int gatheredCount = GatherUnmarkedEntities(queryBounds, flags, gatheredEntities);

    outCollisions.ResetStorageToInline();

    // The original initializes this result once before traversing candidates.
    // A primitive that leaves a lane unwritten retains the preceding value.
    CollisionResult collisionResult{};
    const bool prefetch = sim_CollectPrefetch;
    for (int index = 0; index < gatheredCount; ++index) {
      if (prefetch) {
        PrefetchCollectCandidates(gatheredEntities.start_, index, gatheredCount);
      }
      Entity* const candidate = gatheredEntities.start_[index];
      if (candidate == nullptr || !AxisAlignedBoundsOverlapEntityBounds(queryBounds, *candidate)) {
        continue;
      }

      CColPrimitiveBase* const collisionPrimitive = candidate->CollisionExtents;
      if (collisionPrimitive == nullptr) {
        continue;
      }

      if (!collisionPrimitive->CollideBox(&box, &collisionResult)) {
        continue;
      }

      collisionResult.sourceEntity = candidate;
      outCollisions.PushBack(collisionResult);
    }
  }

#if SCFA_ARCH_64BIT
  bool sim_PatrolCandidates = true;
  TConVar<bool> gTConVar_sim_PatrolCandidates(
    "sim_PatrolCandidates",
    "64-bit: a patrolling unit's reclaim/attack search keeps, for its leg's box, the props that hit the box, in "
    "gather order, while no prop entered, left or changed near the box; it gathers and tests only the units each time "
    "and puts both in the order the full gather gives (same candidates, same order).",
    &sim_PatrolCandidates
  );
  bool sim_PatrolCandidatesCheck = false;
  TConVar<bool> gTConVar_sim_PatrolCandidatesCheck(
    "sim_PatrolCandidatesCheck",
    "With sim_PatrolCandidates: every kept answer is compared with the full gather (PATROLCAND mismatch lines; counts "
    "every 65536 searches).",
    &sim_PatrolCandidatesCheck
  );

  bool sim_PatrolBlockRefresh = true;
  TConVar<bool> gTConVar_sim_PatrolBlockRefresh(
    "sim_PatrolBlockRefresh",
    "With sim_PatrolCandidates: a kept list whose props changed in some blocks is brought up to date by gathering "
    "again only the props first met in those blocks, instead of the whole box (same candidates, same order).",
    &sim_PatrolBlockRefresh
  );

  std::uint32_t gPropPlaceSerial = 0u;
  std::uint32_t gPropPlaceGeneration = 0u;

  namespace
  {
    constexpr int kPropBlockShift = 3; // 8 x 8 cells

    /// One patrol task's kept candidates (see `COGrid::CollectPatrolCandidates`).
    struct SPatrolCandidates
    {
      moho::math::Box3f mBox{};
      const EntityOccupationManager* mGrid = nullptr;
      std::uint32_t mGeneration = 0u;
      std::uint32_t mSerial = 0u;
      int mStartX = 0;
      int mStartZ = 0;
      int mCountX = 0;
      int mCountZ = 0;
      bool mValid = false;
      std::vector<std::pair<Entity*, std::uint32_t>> mProps; // props that hit the box, gather order, first cell
    };

    struct SPatrolCandidateStats
    {
      std::uint64_t mCalls = 0;
      std::uint64_t mKept = 0;
      std::uint64_t mRebuilt = 0;
      std::uint64_t mFull = 0;
      std::uint64_t mChecked = 0;
      std::uint64_t mMismatches = 0;
      std::uint64_t mUnitsGathered = 0; // kept answers: units the unit-only gathers returned
      std::uint64_t mPropsKept = 0;     // kept answers: props taken from the kept list
      std::uint64_t mFullHits = 0;      // full gathers: hits
      std::uint64_t mRefreshed = 0;     // sim_PatrolBlockRefresh: kept lists brought up to date block by block
    };

    std::unordered_map<const void*, SPatrolCandidates>& PatrolCandidateTable()
    {
      static std::unordered_map<const void*, SPatrolCandidates> table;
      return table;
    }
    SPatrolCandidateStats gPatrolCandidateStats;

    /// The cells a gather of `rect` walks (GatherUnmarkedInRect's clamps); false when the walk would wrap.
    [[nodiscard]] bool PatrolWalkRect(
      const EntityOccupationManager& manager,
      const CollisionDBRect& rect,
      int& startX,
      int& startZ,
      int& countX,
      int& countZ
    ) noexcept
    {
      startX = static_cast<int>(rect.mStartX);
      startZ = static_cast<int>(rect.mStartZ);
      countX = std::min(static_cast<int>(rect.mWidth), manager.mWidth - startX);
      countZ = std::min(static_cast<int>(rect.mHeight), manager.mHeight - startZ);
      if (countX <= 0 || countZ <= 0) {
        return false;
      }
      const int rowBase = startX + (startZ << manager.mGridWidthShift);
      return rowBase + (countZ - 1) * manager.mWidth + (countX - 1) <= manager.mLastIndex;
    }

    /// Where in the walk a gather of the walk rect takes `shape`: its first cell inside the rect, row by row.
    [[nodiscard]] bool PatrolFirstCell(
      const EntityOccupationManager& manager,
      const CollisionShapeBase& shape,
      const int startX,
      const int startZ,
      const int countX,
      std::uint32_t& walkIndex
    ) noexcept
    {
      const int x0 = static_cast<int>(shape.mStartX);
      const int z0 = static_cast<int>(shape.mStartZ);
      if (
        x0 + static_cast<int>(shape.mWidth) > manager.mWidth || z0 + static_cast<int>(shape.mHeight) > manager.mHeight
      ) {
        return false; // its cells wrap: leave it to the full gather
      }
      const int x = std::max(x0, startX);
      const int z = std::max(z0, startZ);
      walkIndex = static_cast<std::uint32_t>((z - startZ) * countX + (x - startX));
      return true;
    }

    [[nodiscard]] bool PropBlocksUnchanged(
      const EntityOccupationManager& manager,
      const SPatrolCandidates& kept
    ) noexcept
    {
      const int blocksX = (manager.mWidth + (1 << kPropBlockShift) - 1) >> kPropBlockShift;
      const int bx0 = kept.mStartX >> kPropBlockShift;
      const int bx1 = (kept.mStartX + kept.mCountX - 1) >> kPropBlockShift;
      const int bz0 = kept.mStartZ >> kPropBlockShift;
      const int bz1 = (kept.mStartZ + kept.mCountZ - 1) >> kPropBlockShift;
      for (int bz = bz0; bz <= bz1; ++bz) {
        for (int bx = bx0; bx <= bx1; ++bx) {
          const std::size_t index = static_cast<std::size_t>(bz) * blocksX + bx;
          if (index >= manager.mPropBlockStamps.size() || manager.mPropBlockStamps[index] > kept.mSerial) {
            return false;
          }
        }
      }
      return true;
    }

    /// A prop-family shape (SelectBucketArray: not a unit, a prop).
    [[nodiscard]] bool IsPropShape(
      const CollisionShapeBase& shape
    ) noexcept
    {
      return (shape.mBucketFlags & 0x100u) == 0u && (shape.mBucketFlags & 0x200u) != 0u;
    }

    /**
     * Added in our engine implementation (sim_PatrolBlockRefresh): brings a kept list up to date by gathering again
     * only the props whose first walked cell lies in a block stamped since the list was made; false: rebuild it whole.
     */
    [[nodiscard]] bool RefreshChangedPropBlocks(
      const EntityOccupationManager& manager,
      SPatrolCandidates& kept,
      const moho::math::AxisAlignedBox3f& queryBounds,
      const moho::math::Box3f& box
    )
    {
      const int startX = kept.mStartX;
      const int startZ = kept.mStartZ;
      const int countX = kept.mCountX;
      const int countZ = kept.mCountZ;
      const int blocksX = (manager.mWidth + (1 << kPropBlockShift) - 1) >> kPropBlockShift;
      const int bx0 = startX >> kPropBlockShift;
      const int bx1 = (startX + countX - 1) >> kPropBlockShift;
      const int bz0 = startZ >> kPropBlockShift;
      const int bz1 = (startZ + countZ - 1) >> kPropBlockShift;
      const int spanX = bx1 - bx0 + 1;
      const int blockCount = spanX * (bz1 - bz0 + 1);

      // A prop that entered, left or changed stamped every block it touches, its first walked cell's included; a kept
      // prop whose first cell's block is unstamped is unchanged, and so is the bucket order of that block's cells.
      static std::vector<std::uint8_t> changed;
      changed.assign(static_cast<std::size_t>(blockCount), 0u);
      int changedCount = 0;
      for (int bz = bz0; bz <= bz1; ++bz) {
        for (int bx = bx0; bx <= bx1; ++bx) {
          const std::size_t index = static_cast<std::size_t>(bz) * blocksX + bx;
          if (index >= manager.mPropBlockStamps.size()) {
            return false;
          }
          if (manager.mPropBlockStamps[index] > kept.mSerial) {
            changed[static_cast<std::size_t>((bz - bz0) * spanX + (bx - bx0))] = 1u;
            ++changedCount;
          }
        }
      }
      if (changedCount * 2 > blockCount) {
        return false; // most of the box changed: the full gather costs about the same
      }
      const auto blockChanged = [&](const int x, const int z) {
        const int bx = (x >> kPropBlockShift) - bx0;
        const int bz = (z >> kPropBlockShift) - bz0;
        return changed[static_cast<std::size_t>(bz * spanX + bx)] != 0u;
      };

      // The changed blocks' props, each taken at its first walked cell and tested as CollectEntitiesInBox tests it.
      static std::vector<std::pair<Entity*, std::uint32_t>> fresh;
      fresh.clear();
      const int rowBase = startX + (startZ << manager.mGridWidthShift);
      CollisionResult result{};
      for (int bz = bz0; bz <= bz1; ++bz) {
        const int z0 = std::max(bz << kPropBlockShift, startZ);
        const int z1 = std::min((bz + 1) << kPropBlockShift, startZ + countZ);
        for (int bx = bx0; bx <= bx1; ++bx) {
          if (changed[static_cast<std::size_t>((bz - bz0) * spanX + (bx - bx0))] == 0u) {
            continue;
          }
          const int x0 = std::max(bx << kPropBlockShift, startX);
          const int x1 = std::min((bx + 1) << kPropBlockShift, startX + countX);
          for (int z = z0; z < z1; ++z) {
            for (int x = x0; x < x1; ++x) {
              const int bucket = rowBase + (z - startZ) * manager.mWidth + (x - startX);
              const auto walk = static_cast<std::uint32_t>((z - startZ) * countX + (x - startX));
              for (EntityCollisionCellNode* node = manager.mPropBuckets[bucket]; node != nullptr; node = node->next) {
                CollisionShapeBase* const shape = node->owner;
                if (!IsPropShape(*shape)) {
                  return false;
                }
                std::uint32_t first = 0u;
                if (!PatrolFirstCell(manager, *shape, startX, startZ, countX, first)) {
                  return false;
                }
                if (first != walk) {
                  continue; // taken at an earlier cell of the walk
                }
                Entity* const entity = CollisionShape<Entity>::OwnerOf(shape);
                if (entity == nullptr || !AxisAlignedBoundsOverlapEntityBounds(queryBounds, *entity)) {
                  continue;
                }
                CColPrimitiveBase* const primitive = entity->CollisionExtents;
                if (primitive == nullptr || !primitive->CollideBox(&box, &result)) {
                  continue;
                }
                fresh.emplace_back(entity, walk);
              }
            }
          }
        }
      }
      // Walk order; a cell's props keep their bucket order.
      std::stable_sort(fresh.begin(), fresh.end(), [](const auto& a, const auto& b) {
        return a.second < b.second;
      });

      static std::vector<std::pair<Entity*, std::uint32_t>> merged;
      merged.clear();
      std::size_t next = 0;
      for (const std::pair<Entity*, std::uint32_t>& prop : kept.mProps) {
        const int x = startX + static_cast<int>(prop.second % static_cast<std::uint32_t>(countX));
        const int z = startZ + static_cast<int>(prop.second / static_cast<std::uint32_t>(countX));
        if (blockChanged(x, z)) {
          continue;
        }
        for (; next < fresh.size() && fresh[next].second < prop.second; ++next) {
          merged.push_back(fresh[next]);
        }
        merged.push_back(prop);
      }
      for (; next < fresh.size(); ++next) {
        merged.push_back(fresh[next]);
      }
      kept.mProps.swap(merged);
      kept.mSerial = gPropPlaceSerial;
      return true;
    }
  } // namespace

  bool COGRID_FirstCellWalkIndex(
    const EntityOccupationManager& manager,
    const CollisionDBRect& query,
    const CollisionShapeBase& shape,
    std::uint32_t& walkIndex
  ) noexcept
  {
    int startX = 0;
    int startZ = 0;
    int countX = 0;
    int countZ = 0;
    return PatrolWalkRect(manager, query, startX, startZ, countX, countZ) &&
      PatrolFirstCell(manager, shape, startX, startZ, countX, walkIndex);
  }

  void EntityOccupationManager::EnsurePropBlockStamps()
  {
    if (!mPropBlockStamps.empty()) {
      return;
    }
    const int blocksX = (mWidth + (1 << kPropBlockShift) - 1) >> kPropBlockShift;
    const int blocksZ = (mHeight + (1 << kPropBlockShift) - 1) >> kPropBlockShift;
    mPropBlockStamps.assign(static_cast<std::size_t>(blocksX) * static_cast<std::size_t>(blocksZ), 0u);
  }

  void EntityOccupationManager::StampPropCell(
    const int bucketIndex
  ) noexcept
  {
    if (mPropBlockStamps.empty() || mWidth <= 0) {
      return;
    }
    const int x = bucketIndex % mWidth;
    const int z = bucketIndex / mWidth;
    const int blocksX = (mWidth + (1 << kPropBlockShift) - 1) >> kPropBlockShift;
    const std::size_t index =
      static_cast<std::size_t>(z >> kPropBlockShift) * blocksX + static_cast<std::size_t>(x >> kPropBlockShift);
    if (index < mPropBlockStamps.size()) {
      mPropBlockStamps[index] = ++gPropPlaceSerial;
    }
  }

  void COGrid::ReleasePatrolCandidates(
    const void* const owner
  ) noexcept
  {
    (void)PatrolCandidateTable().erase(owner);
  }

  void COGrid::CollectPatrolCandidates(
    scfa::core::FastVectorN<CollisionResult, 10>& outCollisions,
    const moho::math::Box3f& box,
    const void* const owner
  )
  {
    constexpr auto kFlags = static_cast<EEntityType>(ENTITYTYPE_Unit | ENTITYTYPE_Prop);
    EntityOccupationManager& manager = mEntityOccupationManager;
    SPatrolCandidateStats& stats = gPatrolCandidateStats;
    ++stats.mCalls;
    if (sim_PatrolCandidatesCheck && (stats.mCalls & 0xFFFFu) == 0u) {
      scfa::Logf(
        "PATROLCAND stats calls=%llu kept=%llu rebuilt=%llu full=%llu checked=%llu mismatches=%llu unitsGathered=%llu "
        "propsKept=%llu fullHits=%llu refreshed=%llu",
        static_cast<unsigned long long>(stats.mCalls),
        static_cast<unsigned long long>(stats.mKept),
        static_cast<unsigned long long>(stats.mRebuilt),
        static_cast<unsigned long long>(stats.mFull),
        static_cast<unsigned long long>(stats.mChecked),
        static_cast<unsigned long long>(stats.mMismatches),
        static_cast<unsigned long long>(stats.mUnitsGathered),
        static_cast<unsigned long long>(stats.mPropsKept),
        static_cast<unsigned long long>(stats.mFullHits),
        static_cast<unsigned long long>(stats.mRefreshed)
      );
    }

    const moho::math::AxisAlignedBox3f queryBounds = BuildAxisAlignedBoundsFromOrientedBox(box);
    CollisionDBRect rect{};
    (void)func_AABoxToRect(&rect, queryBounds);
    int startX = 0;
    int startZ = 0;
    int countX = 0;
    int countZ = 0;
    if (
      !sim_PatrolCandidates || IsSimWorkerThread() || !PatrolWalkRect(manager, rect, startX, startZ, countX, countZ)
    ) {
      ++stats.mFull;
      CollectEntitiesInBox(outCollisions, kFlags, box);
      return;
    }

    manager.EnsurePropBlockStamps();
    SPatrolCandidates& kept = PatrolCandidateTable()[owner];
    const bool sameBox = kept.mValid && kept.mGrid == &manager && kept.mGeneration == gPropPlaceGeneration &&
      std::memcmp(&kept.mBox, &box, sizeof(box)) == 0 && kept.mStartX == startX && kept.mStartZ == startZ &&
      kept.mCountX == countX && kept.mCountZ == countZ;
    bool holds = sameBox && PropBlocksUnchanged(manager, kept);
    if (sameBox && !holds && sim_PatrolBlockRefresh) {
      if (RefreshChangedPropBlocks(manager, kept, queryBounds, box)) {
        ++stats.mRefreshed;
        holds = true;
      }
    }

    // The units, gathered and tested as CollectEntitiesInBox does (units come before props within a cell, so the
    // unit-only gather keeps their relative order); each with the walk position of its first cell.
    const auto keptAnswer = [&](scfa::core::FastVectorN<CollisionResult, 10>& out) {
      GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
      scfa::core::FastVectorInline<Entity*>& units = gatherScratch.Get();
      const int unitCount = GatherUnmarkedEntities(queryBounds, ENTITYTYPE_Unit, units);
      stats.mUnitsGathered += static_cast<std::uint64_t>(unitCount);
      stats.mPropsKept += kept.mProps.size();
      out.ResetStorageToInline();
      CollisionResult result{};
      std::size_t prop = 0;
      for (int index = 0; index < unitCount; ++index) {
        Entity* const candidate = units.start_[index];
        if (candidate == nullptr || !AxisAlignedBoundsOverlapEntityBounds(queryBounds, *candidate)) {
          continue;
        }
        CColPrimitiveBase* const primitive = candidate->CollisionExtents;
        if (primitive == nullptr || !primitive->CollideBox(&box, &result)) {
          continue;
        }
        std::uint32_t walk = 0u;
        if (!PatrolFirstCell(manager, *candidate, startX, startZ, countX, walk)) {
          return false;
        }
        for (; prop < kept.mProps.size() && kept.mProps[prop].second < walk; ++prop) {
          CollisionResult propHit{};
          propHit.sourceEntity = kept.mProps[prop].first;
          out.PushBack(propHit);
        }
        result.sourceEntity = candidate;
        out.PushBack(result);
      }
      for (; prop < kept.mProps.size(); ++prop) {
        CollisionResult propHit{};
        propHit.sourceEntity = kept.mProps[prop].first;
        out.PushBack(propHit);
      }
      return true;
    };

    if (holds && !sim_PatrolCandidatesCheck) {
      if (keptAnswer(outCollisions)) {
        ++stats.mKept;
        return;
      }
      ++stats.mFull;
      CollectEntitiesInBox(outCollisions, kFlags, box);
      return;
    }

    // The full gather answers; its props are kept for the next search with this box.
    CollectEntitiesInBox(outCollisions, kFlags, box);
    stats.mFullHits += static_cast<std::uint64_t>(outCollisions.end() - outCollisions.begin());
    if (holds) {
      ++stats.mChecked;
      scfa::core::FastVectorN<CollisionResult, 10> fast;
      const bool answered = keptAnswer(fast);
      bool same = answered && (fast.end() - fast.begin()) == (outCollisions.end() - outCollisions.begin());
      for (std::ptrdiff_t i = 0; same && i < (fast.end() - fast.begin()); ++i) {
        same = fast.begin()[i].sourceEntity == outCollisions.begin()[i].sourceEntity;
      }
      if (answered && !same) {
        ++stats.mMismatches;
        scfa::Logf(
          "PATROLCAND mismatch: kept %d full %d",
          static_cast<int>(fast.end() - fast.begin()),
          static_cast<int>(outCollisions.end() - outCollisions.begin())
        );
      }
      return; // the kept props still hold
    }
    ++stats.mRebuilt;
    kept.mBox = box;
    kept.mGrid = &manager;
    kept.mGeneration = gPropPlaceGeneration;
    kept.mSerial = gPropPlaceSerial;
    kept.mStartX = startX;
    kept.mStartZ = startZ;
    kept.mCountX = countX;
    kept.mCountZ = countZ;
    kept.mProps.clear();
    kept.mValid = true;
    for (const CollisionResult& hit : outCollisions) {
      Entity* const entity = hit.sourceEntity;
      if (entity == nullptr || !IsPropShape(*entity)) {
        continue;
      }
      std::uint32_t walk = 0u;
      if (!PatrolFirstCell(manager, *entity, startX, startZ, countX, walk)) {
        kept.mValid = false;
        kept.mProps.clear();
        return;
      }
      kept.mProps.emplace_back(entity, walk);
    }
  }
#endif

  /**
   * Coarse AABB spatial query: gathers unmarked unit entities whose cached collision AABB overlaps `box` and appends
   * one CollisionResult (sourceEntity = entity) per hit.
   */
  void GatherUnmarkedUnitsInBox(
    COGrid& grid,
    const moho::math::AxisAlignedBox3f& box,
    scfa::core::FastVectorInline<CollisionResult>& into
  )
  {
    GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
    scfa::core::FastVectorInline<Entity*>& gatheredEntities = gatherScratch.Get();
    const int gatheredCount = grid.GatherUnmarkedEntities(box, ENTITYTYPE_Unit, gatheredEntities);

    into.ResetStorageToInline();

    for (int index = 0; index < gatheredCount; ++index) {
      Entity* const candidate = gatheredEntities.start_[index];
      if (!AxisAlignedBoundsOverlapEntityBounds(box, *candidate)) {
        continue;
      }

      CollisionResult result{};
      result.sourceEntity = candidate;
      into.PushBack(result);
    }
  }

  /**
   * See the header declaration — footprint-AABB gather + per-candidate oriented
   * box intersection, first confirmed blocker wins.
   */
  bool COGrid::UnitIsBlocked(
    const SOCellPos& cellPos,
    COGrid& grid,
    Unit* const unit,
    const int mode
  )
  {
    // Query unit footprint drives both the gather AABB span and the later
    // oriented-box half-extents.
    const SFootprint& queryFootprint = unit->GetFootprint();
    const std::uint8_t sizeX = queryFootprint.mSizeX;
    const std::uint8_t sizeZ = queryFootprint.mSizeZ;
    const std::uint8_t maxSpan = (sizeX <= sizeZ) ? sizeZ : sizeX;

    moho::math::AxisAlignedBox3f box{};
    box.Min.x = static_cast<float>(cellPos.x);
    box.Max.x = static_cast<float>(cellPos.x + maxSpan);
    box.Min.y = -1000.0f;
    box.Max.y = 1000.0f;
    box.Min.z = static_cast<float>(cellPos.z);
    box.Max.z = static_cast<float>(cellPos.z + maxSpan);

    GatherScratch<CollisionResult, kUnitBlockedInlineCapacity, 10> nearbyScratch{};
    scfa::core::FastVectorInline<CollisionResult>& nearbyUnits = nearbyScratch.Get();
    GatherUnmarkedUnitsInBox(grid, box, nearbyUnits);
    if (nearbyUnits.empty()) {
      return false; // the loop below would not run; skip building the query box
    }

    // Loop-invariant, but every input is fixed for the whole loop - `box` is
    // local, and nothing in the loop writes `unit`'s blueprint or alt-footprint
    // flags, so `unit->GetFootprint()` (a pure read; it already succeeded
    // above) returns this same `queryFootprint`. The float expressions are
    // unchanged.
    const bool queryIgnoresStructures = (static_cast<std::uint8_t>(queryFootprint.mFlags) &
                                         static_cast<std::uint8_t>(EFootprintFlags::FPFLAG_IgnoreStructures)) != 0u;

    // Precise oriented-box intersection using the query unit's footprint
    // half-extents (X, 1000, Z), centered on the query box XZ midpoint.
    const moho::math::Vector3f boxCenter{(box.Max.x + box.Min.x) * 0.5f, 0.0f, (box.Max.z + box.Min.z) * 0.5f};
    const moho::math::Box3f queryBox(
      boxCenter,
      moho::math::Vector3f{1.0f, 0.0f, 0.0f},
      moho::math::Vector3f{0.0f, 1.0f, 0.0f},
      moho::math::Vector3f{0.0f, 0.0f, 1.0f},
      static_cast<float>(queryFootprint.mSizeX) * 0.5f,
      1000.0f,
      static_cast<float>(queryFootprint.mSizeZ) * 0.5f
    );

    for (const CollisionResult& hit : nearbyUnits) {
      Entity* const source = hit.sourceEntity;
      Unit* const candidate = source ? source->IsUnit() : nullptr;
      if (candidate == nullptr) {
        continue;
      }

      const ELayer candidateLayer = candidate->mVarDat.mLayerMask;
      if (candidateLayer == LAYER_Land) {
        // Land candidate: skip only when the query ignores structures but the
        // candidate does not (asymmetric ignore); otherwise run the pair test.
        const bool candidateIgnoresStructures =
          (static_cast<std::uint8_t>(candidate->GetFootprint().mFlags) &
           static_cast<std::uint8_t>(EFootprintFlags::FPFLAG_IgnoreStructures)) != 0u;
        if (queryIgnoresStructures && !candidateIgnoresStructures) {
          continue;
        }
      } else if (candidateLayer == LAYER_Air || candidateLayer == LAYER_Sub) {
        // Airborne / submerged candidates never block a footprint placement.
        continue;
      }

      Unit* const other = candidate->IsUnit();
      const bool formationDiffers = unit->IsUnitState(UNITSTATE_Attacking) || other->IsUnitState(UNITSTATE_Attacking) ||
        unit->mInfoCache.mFormationLayer == nullptr ||
        unit->mInfoCache.mFormationLayer != other->mInfoCache.mFormationLayer;
      if (!formationDiffers || func_IsSourceUnit(mode, *unit, other)) {
        continue;
      }

      // Immobile / tiny-footprint candidates block outright.
      if (!other->IsMobile()) {
        return true;
      }
      if (other->GetMaxFootprintSize() <= 1) {
        return true;
      }

      CollisionResult pairResult{};
      if (other->Intersects(queryBox, &pairResult)) {
        return true;
      }
    }

    return false;
  }

  // Rotates a vector by a quaternion (defined in Sim.cpp) — same free helper the
  // sibling manipulator/formation TUs forward-declare.
  moho::math::Vector3f*
  MultQuadVec(moho::math::Vector3f* dest, const moho::math::Vector3f* vec, const moho::math::Quaternionf* quat);

  // Quaternion rotating a movement direction 90 degrees about +Y (built from a
  // 45-degree half-angle) — quat_45deg1 (register_quat_45deg1). Stored (w, x,
  // y, z): cos(pi/4)=sin(pi/4)=0.70710677.
  constexpr moho::math::Quaternionf kSweptPathCrossRotation{0.70710677f, 0.0f, 0.70710677f, 0.0f};

  /**
   * Sweeps the moving unit's footprint from `fromCenter` to `toCenter` as an oriented box (width = blueprint size,
   * length = segment length, cross axis = direction rotated 90 degrees about Y) and reports whether any nearby mobile.
   */
  [[nodiscard]] bool SweptPathBlockedByUnit(
    COGrid& grid,
    Unit* const unit,
    const moho::math::Vector3f& fromCenter,
    const moho::math::Vector3f& toCenter,
    const int mode
  )
  {
    assert(unit != nullptr && "SweptPathBlockedByUnit: the moving unit is required");
    if (fromCenter == toCenter) {
      // Endpoints coincide — nothing to sweep.
      return false;
    }

    // `NormalizeVectorInto` -- zero only at length 0.
    const moho::math::Vector3f segment{toCenter.x - fromCenter.x, 0.0f, toCenter.z - fromCenter.z};
    moho::math::Vector3f direction{};
    (void)NormalizeVectorInto(&direction, segment);

    const RUnitBlueprint* const blueprint = unit->GetBlueprint();
    const moho::math::Vector3f center{
      (fromCenter.x + toCenter.x) * 0.5f, (fromCenter.y + toCenter.y) * 0.5f, (fromCenter.z + toCenter.z) * 0.5f
    };

    moho::math::Vector3f crossAxis;
    (void)MultQuadVec(&crossAxis, &direction, &kSweptPathCrossRotation);

    const float dx = fromCenter.x - toCenter.x;
    const float dz = fromCenter.z - toCenter.z;
    const float halfLength = std::sqrt((dz * dz) + (dx * dx)) * 0.5f;

    const moho::math::Box3f sweptBox(
      center,
      crossAxis,
      moho::math::Vector3f{0.0f, 1.0f, 0.0f},
      direction,
      static_cast<float>(blueprint->mSizeX) * 0.55555558f,
      1000.0f,
      halfLength
    );

    // Changed in our engine implementation (sim_SweptProbeEarlyOut): the answer is "some
    // candidate passes every test", and every test below only reads state, so the cheap unit
    // tests run before the box overlap and the first blocker ends the scan. Same candidates, same
    // tests, same answer as collecting every hit through CollectEntitiesInBox first.
    if (sim_SweptProbeEarlyOut) {
      const moho::math::AxisAlignedBox3f queryBounds = BuildAxisAlignedBoundsFromOrientedBox(sweptBox);
      GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
      scfa::core::FastVectorInline<Entity*>& gathered = gatherScratch.Get();
      const int gatheredCount = grid.GatherUnmarkedEntities(queryBounds, ENTITYTYPE_Unit, gathered);
      CollisionResult collisionResult{};
      for (int index = 0; index < gatheredCount; ++index) {
        Entity* const source = gathered.start_[index];
        if (source == nullptr || !AxisAlignedBoundsOverlapEntityBounds(queryBounds, *source)) {
          continue;
        }
        CColPrimitiveBase* const collisionPrimitive = source->CollisionExtents;
        Unit* const candidate = source->IsUnit();
        if (collisionPrimitive == nullptr || candidate == nullptr) {
          continue;
        }
        const ELayer candidateLayer = candidate->mVarDat.mLayerMask;
        if (candidateLayer == LAYER_Air || candidateLayer == LAYER_Sub) {
          continue;
        }
        if (unit->IsSameFormationLayerWith(candidate) || func_IsSourceUnit(mode, *unit, candidate)) {
          continue;
        }
        if (collisionPrimitive->CollideBox(&sweptBox, &collisionResult)) {
          return true;
        }
      }
      return false;
    }

    scfa::core::FastVectorN<CollisionResult, 10> hits{};
    grid.CollectEntitiesInBox(hits, ENTITYTYPE_Unit, sweptBox);

    for (const CollisionResult& hit : hits) {
      Entity* const source = hit.sourceEntity;
      Unit* const candidate = source ? source->IsUnit() : nullptr;
      if (candidate == nullptr) {
        continue;
      }
      const ELayer candidateLayer = candidate->mVarDat.mLayerMask;
      if (candidateLayer == LAYER_Air || candidateLayer == LAYER_Sub) {
        continue;
      }
      if (!unit->IsSameFormationLayerWith(candidate) && !func_IsSourceUnit(mode, *unit, candidate)) {
        return true;
      }
    }

    return false;
  }

  /**
   * Tests whether `unit` can occupy the transition from `fromCell` to `toCell`. For a same-cell move it defers to
   * COGrid::UnitIsBlocked; otherwise it sweeps the footprint between the two cell centres (SweptPathBlockedByUnit).
   */
  bool PathTransitionBlocked(
    const SOCellPos& toCell,
    const SOCellPos& fromCell,
    COGrid& grid,
    Unit* const unit,
    const int mode
  )
  {
    if (fromCell.x == toCell.x && fromCell.z == toCell.z) {
      return COGrid::UnitIsBlocked(fromCell, grid, unit, mode);
    }

    const SFootprint& footprint = unit->GetFootprint();
    const float halfSizeX = static_cast<float>(footprint.mSizeX) * 0.5f;
    const float halfSizeZ = static_cast<float>(footprint.mSizeZ) * 0.5f;

    const moho::math::Vector3f fromCenter{
      halfSizeX + static_cast<float>(fromCell.x), 0.0f, halfSizeZ + static_cast<float>(fromCell.z)
    };
    const moho::math::Vector3f toCenter{
      halfSizeX + static_cast<float>(toCell.x), 0.0f, halfSizeZ + static_cast<float>(toCell.z)
    };

    return SweptPathBlockedByUnit(grid, unit, fromCenter, toCenter, mode);
  }

  /**
   * Gathers unmarked candidate entities in one sphere bounds lane, then appends per-entity sphere collision results.
   * For larger radii, first accepts entities whose cached bounds overlap a reduced inner box (0.707r).
   */
  void COGrid::ForAllEntitiesIterator(
    scfa::core::FastVectorInline<CollisionResult>& outCollisions,
    const EEntityType flags,
    const moho::math::Sphere3f& sphere
  )
  {
    const moho::math::AxisAlignedBox3f queryBounds = BuildAxisAlignedBoundsFromSphere(sphere);

    GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
    scfa::core::FastVectorInline<Entity*>& gatheredEntities = gatherScratch.Get();
    const int gatheredCount = GatherUnmarkedEntities(queryBounds, flags, gatheredEntities);

    outCollisions.ResetStorageToInline();

    CollisionResult collisionResult{};
    if (!(sphere.Radius > 3.0f)) {
      for (int index = 0; index < gatheredCount; ++index) {
        Entity* const candidate = gatheredEntities.start_[index];
        if (candidate == nullptr) {
          continue;
        }

        CColPrimitiveBase* const collisionPrimitive = candidate->CollisionExtents;
        if (collisionPrimitive == nullptr || !collisionPrimitive->CollideSphere(&sphere, &collisionResult)) {
          continue;
        }

        collisionResult.sourceEntity = candidate;
        outCollisions.PushBack(collisionResult);
      }
      return;
    }

    constexpr float kInnerBoundsScale = 0.70700002f;
    const float innerRadius = sphere.Radius * kInnerBoundsScale;
    moho::math::AxisAlignedBox3f innerBounds{};
    innerBounds.Min.x = sphere.Center.x - innerRadius;
    innerBounds.Min.y = sphere.Center.y - innerRadius;
    innerBounds.Min.z = sphere.Center.z - innerRadius;
    innerBounds.Max.x = sphere.Center.x + innerRadius;
    innerBounds.Max.y = sphere.Center.y + innerRadius;
    innerBounds.Max.z = sphere.Center.z + innerRadius;

    for (int index = 0; index < gatheredCount; ++index) {
      Entity* const candidate = gatheredEntities.start_[index];
      if (candidate == nullptr) {
        continue;
      }

      // (This site used to test containment)
      if (AxisAlignedBoundsOverlapEntityBounds(innerBounds, *candidate)) {
        collisionResult.sourceEntity = candidate;
        outCollisions.PushBack(collisionResult);
        continue;
      }

      CColPrimitiveBase* const collisionPrimitive = candidate->CollisionExtents;
      if (collisionPrimitive == nullptr || !collisionPrimitive->CollideSphere(&sphere, &collisionResult)) {
        continue;
      }

      collisionResult.sourceEntity = candidate;
      outCollisions.PushBack(collisionResult);
    }
  }

  void COGrid::GetEntityCollisionsInLine(
    scfa::core::FastVectorN<EntityLineCollision, 10>& outCollisions,
    const moho::math::Vector3f& lineStart,
    const moho::math::Vector3f& lineEnd
  )
  {
    GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
    scfa::core::FastVectorInline<Entity*>& gatheredEntities = gatherScratch.Get();
    const std::int32_t gatheredCount =
      GatherUnmarkedEntitiesInLine(mEntityOccupationManager, gatheredEntities, lineStart, lineEnd);

    outCollisions.ResetStorageToInline();

    for (std::int32_t index = 0; index < gatheredCount; ++index) {
      Entity* const candidate = gatheredEntities.start_[index];
      if (candidate == nullptr) {
        continue;
      }

      CColPrimitiveBase* const collisionPrimitive = candidate->CollisionExtents;
      if (collisionPrimitive == nullptr) {
        continue;
      }

      CollisionSegmentResult collisionResult{};
      if (!collisionPrimitive->CollideLine(&lineStart, &lineEnd, &collisionResult)) {
        continue;
      }

      EntityLineCollision resultEntry{};
      resultEntry.entity = candidate;
      resultEntry.direction = collisionResult.direction;
      resultEntry.position = collisionResult.position;
      resultEntry.distanceFromLineStart = collisionResult.distanceFromLineStart;
      outCollisions.PushBack(resultEntry);
    }
  }

  /**
   * Returns `true` when `this` and `other` differ in any lane.
   */
  bool CollisionDBRect::NotEqual(
    const CollisionDBRect& other
  ) const noexcept
  {
    return other.mStartX != mStartX || other.mWidth != mWidth || other.mStartZ != mStartZ || other.mHeight != mHeight;
  }

  /**
   * Quantizes a world-space `scfa::Rect2f` into a 16-bit cell-space `CollisionDBRect` by right-shifting each corner by
   * 2 (4-world-unit cells: `kWorldToCollisionCellShift`), clamping the start corners into `[0, 0xFFFF]`.
   */
  CollisionDBRect* func_Rect2fToInt16(
    CollisionDBRect* const out,
    const scfa::Rect2f& rect
  )
  {
    constexpr int kCollisionCellMaxValue = 0xFFFF;

    int startX = static_cast<int>(rect.x0) >> 2;
    int startZ = static_cast<int>(rect.z0) >> 2;
    int endX = (static_cast<int>(rect.x1) + 3) >> 2;
    int endZ = (static_cast<int>(rect.z1) + 3) >> 2;

    if (startX >= kCollisionCellMaxValue) {
      startX = kCollisionCellMaxValue;
    }
    if (startX < 0) {
      startX = 0;
    }
    out->mStartX = static_cast<std::uint16_t>(startX);

    if (startZ >= kCollisionCellMaxValue) {
      startZ = kCollisionCellMaxValue;
    }
    if (startZ < 0) {
      startZ = 0;
    }
    out->mStartZ = static_cast<std::uint16_t>(startZ);

    int widthRemaining = kCollisionCellMaxValue - startX;
    int widthRequested = endX - startX;
    if (widthRequested >= widthRemaining) {
      widthRequested = widthRemaining;
    }
    if (widthRequested < 1) {
      widthRequested = 1;
    }
    out->mWidth = static_cast<std::uint16_t>(widthRequested);

    int heightRemaining = kCollisionCellMaxValue - startZ;
    int heightRequested = endZ - startZ;
    if (heightRequested >= heightRemaining) {
      heightRequested = heightRemaining;
    }
    if (heightRequested < 1) {
      heightRequested = 1;
    }
    out->mHeight = static_cast<std::uint16_t>(heightRequested);

    return out;
  }

  /**
   * Quantizes the X/Z footprint of a world-space axis-aligned box into a cell-space `CollisionDBRect`. Only the X and Z
   * lanes are read; the Y extent plays no part.
   */
  CollisionDBRect* func_AABoxToRect(
    CollisionDBRect* const out,
    const moho::math::AxisAlignedBox3f& box
  )
  {
    const int minCellX = fa::FloorToIntX87(box.Min.x) >> kWorldToCollisionCellShift;
    const int minCellZ = fa::FloorToIntX87(box.Min.z) >> kWorldToCollisionCellShift;
    const int maxCellX = (fa::CeilToIntX87(box.Max.x) + 3) >> kWorldToCollisionCellShift;
    const int maxCellZ = (fa::CeilToIntX87(box.Max.z) + 3) >> kWorldToCollisionCellShift;

    out->mStartX = ClampCollisionCellStartToU16(minCellX);
    out->mStartZ = ClampCollisionCellStartToU16(minCellZ);
    out->mWidth = ClampCollisionCellExtentToU16(maxCellX - static_cast<int>(out->mStartX), out->mStartX);
    out->mHeight = ClampCollisionCellExtentToU16(maxCellZ - static_cast<int>(out->mStartZ), out->mStartZ);
    return out;
  }

  /**
   * Returns `true` when `rect` intersects any live non-mobile unit's skirt rectangle, the boolean is "has blocking
   * unit", not "rect is free".
   */
  bool COGrid_RectHasBlockingUnit(
    const scfa::Rect2f& rect,
    COGrid& grid
  )
  {
    CollisionDBRect cellRect{};
    (void)func_Rect2fToInt16(&cellRect, rect);

    GatherScratch<CollisionShapeBase*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
    scfa::core::FastVectorInline<CollisionShapeBase*>& gatheredSpans = gatherScratch.Get();
    (void)grid.mEntityOccupationManager.GatherUnmarkedUnitsInRect(gatheredSpans, cellRect, ENTITYTYPE_Unit);

    // Each gathered shape is the `CollisionShape<Entity>` base of its entity.
    const int gatheredCount = static_cast<int>(gatheredSpans.end_ - gatheredSpans.start_);
    for (int index = 0; index < gatheredCount; ++index) {
      auto* const spanPtr = gatheredSpans.start_[index];
      if (spanPtr == nullptr) {
        continue;
      }

      Entity* const ownerEntity = CollisionShape<Entity>::OwnerOf(spanPtr);

      Unit* const ownerUnit = ownerEntity->IsUnit();
      if (ownerUnit == nullptr) {
        continue;
      }
      if (ownerUnit->IsMobile()) {
        continue;
      }

      const moho::math::Vector3f& unitPosition = ownerUnit->GetPosition();
      const SCoordsVec2 unitPosXZ{unitPosition.x, unitPosition.z};
      const RUnitBlueprint* const unitBlueprint = ownerUnit->GetBlueprint();
      const scfa::Rect2f unitSkirtRect = unitBlueprint->GetSkirtRect(unitPosXZ);

      if (
        unitSkirtRect.x1 > rect.x0 && rect.x1 > unitSkirtRect.x0 && unitSkirtRect.z1 > rect.z0 &&
        rect.z1 > unitSkirtRect.z0 && rect.x1 > rect.x0 && !(rect.z0 >= rect.z1) &&
        unitSkirtRect.x1 > unitSkirtRect.x0 && !(unitSkirtRect.z0 >= unitSkirtRect.z1)
      ) {
        return true;
      }
    }
    return false;
  }

  /**
   * Collects entities of `type` whose XZ distance to `center` is within `radius` into `outResults` (one
   * `CollisionResult` per hit, `sourceEntity` set).
   */
  void EntitiesAroundPoint(
    scfa::core::FastVectorN<CollisionResult, 10>& outResults,
    const float radius,
    COGrid& grid,
    const EEntityType type,
    const moho::math::Vector3f& center,
    const std::uint64_t skipArmies
  )
  {
    const float radiusSquared = radius * radius;

    // AABB around the query centre with an effectively unbounded vertical
    // extent.
    const moho::math::AxisAlignedBox3f queryBounds{
      moho::math::Vector3f{center.x - radius, -10000.0f, center.z - radius},
      moho::math::Vector3f{center.x + radius, 10000.0f, center.z + radius},
    };

    CollisionDBRect gatherRect{};
    (void)func_AABoxToRect(&gatherRect, queryBounds);

    GatherScratch<Entity*, kGatherInlineCapacity, kGatherBinaryCapacity> gatherScratch{};
    scfa::core::FastVectorInline<Entity*>& gatheredEntities = gatherScratch.Get();
    grid.mEntityOccupationManager.GatherUnmarkedEntities(gatheredEntities, gatherRect, type, skipArmies);

    // Release any escaped heap storage and rebind to the inline window before
    // repopulating (binary frees the heap buffer and restores the inline
    // start/cap sentinel, then sets end == start).
    outResults.ResetStorageToInline();
    // Changed in our engine implementation: room for every gathered entity up front, so a
    // dense blob fills one block instead of growing 10, 20, 40, ... with a copy each time. The
    // results are the same; only the allocations differ (as with kGatherInlineCapacity).
    if (sim_GatherReserve) {
      outResults.reserve(gatheredEntities.size());
    }

    CollisionResult hit{};
    for (Entity* const entity : gatheredEntities) {
      const float deltaX = entity->mVarDat.mCurTransform.pos_.x - center.x;
      const float deltaZ = entity->mVarDat.mCurTransform.pos_.z - center.z;
      if (!(radiusSquared > (deltaX * deltaX) + (deltaZ * deltaZ))) {
        continue;
      }

      hit.sourceEntity = entity;
      outResults.push_back(hit);
    }
  }
} // namespace moho

namespace
{
  struct COGridTypeInfoBootstrap
  {
    COGridTypeInfoBootstrap()
    {
      (void)moho::register_COGridTypeInfo();
    }
  };

  [[maybe_unused]] COGridTypeInfoBootstrap gCOGridTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_COGridTypeInfo_dc0e5e,
  moho::register_COGridTypeInfo
)
