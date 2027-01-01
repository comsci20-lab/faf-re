// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <random>
#include <utility>
#include <vector>

#include "moho/collision/CColPrimitiveBase.h"
#include "moho/entity/Entity.h"
#include "moho/sim/CArmyImpl.h"
#include "moho/sim/COGrid.h"
#include "moho/sim/EAllianceTypeInfo.h"
#include "moho/unit/tasks/PatrolSearch.h"
#include "platform/PlatformDefines.h"

namespace moho
{
  extern bool sim_GatherOccupiedCells; // COGrid.cpp
  extern bool sim_GatherProjectileCells;
}

#if defined(SCFA_OCCUPATION_DELETE_TRACE)
namespace
{
  struct AllocationTrace;
  thread_local AllocationTrace* activeTrace = nullptr;
  /**
   * Only the outermost new/delete entry point counts: the array forms forward
   * to the scalar ones, and that inner call must not show up as a second one.
   */
  thread_local int traceDepth = 0;

  struct AllocationTrace
  {
    struct Entry
    {
      void* pointer = nullptr;
      bool arrayNew = false;
      int scalarDeletes = 0;
      int arrayDeletes = 0;
    };
    Entry entries[256]{};
    int size = 0;
    bool overflow = false;
    AllocationTrace* previous = activeTrace;

    AllocationTrace()
    {
      activeTrace = this;
    }
    ~AllocationTrace()
    {
      activeTrace = previous;
    }

    void RecordNew(
      void* pointer,
      bool array
    )
    {
      if (size == 256) {
        overflow = true;
        return;
      }
      entries[size].pointer = pointer;
      entries[size].arrayNew = array;
      ++size;
    }

    void RecordDelete(
      void* pointer,
      bool array
    )
    {
      // The newest allocation at this address is the one being freed.
      for (int i = size - 1; i >= 0; --i) {
        if (entries[i].pointer == pointer) {
          ++(array ? entries[i].arrayDeletes : entries[i].scalarDeletes);
          return;
        }
      }
    }

    const Entry* Find(
      const void* pointer
    ) const
    {
      for (int i = size - 1; i >= 0; --i) {
        if (entries[i].pointer == pointer)
          return &entries[i];
      }
      return nullptr;
    }
  };
} // namespace

// GNU/LLVM linker wrapping observes which overload a call site selects without
// replacing the engine's allocator. Every call goes on to the real function.
extern "C" void* __real__Znwm(std::size_t);
extern "C" void* __real__Znam(std::size_t);
extern "C" void __real__ZdlPv(void*) noexcept;
extern "C" void __real__ZdaPv(void*) noexcept;
extern "C" void* __wrap__Znwm(
  std::size_t bytes
)
{
  ++traceDepth;
  void* const pointer = __real__Znwm(bytes);
  --traceDepth;
  if (activeTrace && traceDepth == 0)
    activeTrace->RecordNew(pointer, false);
  return pointer;
}
extern "C" void* __wrap__Znam(
  std::size_t bytes
)
{
  ++traceDepth;
  void* const pointer = __real__Znam(bytes);
  --traceDepth;
  if (activeTrace && traceDepth == 0)
    activeTrace->RecordNew(pointer, true);
  return pointer;
}
extern "C" void __wrap__ZdlPv(
  void* pointer
) noexcept
{
  if (activeTrace && traceDepth == 0)
    activeTrace->RecordDelete(pointer, false);
  ++traceDepth;
  __real__ZdlPv(pointer);
  --traceDepth;
}
extern "C" void __wrap__ZdaPv(
  void* pointer
) noexcept
{
  if (activeTrace && traceDepth == 0)
    activeTrace->RecordDelete(pointer, true);
  ++traceDepth;
  __real__ZdaPv(pointer);
  --traceDepth;
}
#endif

namespace
{
  /**
   * These cases execute the actual engine manager and its ordinary allocator.
   */
  void CheckBucketsChunksAndRepeatedGrowth(
    const int requested
  )
  {
    moho::EntityOccupationManager manager(128, 256);
    EXPECT_EQ(manager.mWidth, 32);
    EXPECT_EQ(manager.mHeight, 64);
    EXPECT_EQ(manager.mLastIndex, 2047);
    EXPECT_EQ(manager.mGridWidthShift, 5);
    EXPECT_EQ(manager.mFreeNodeCount, 0);
    EXPECT_EQ(manager.mFreeNodeHead, nullptr);
    EXPECT_TRUE(manager.mAllBlocks.empty());
    for (int i = 0; i <= manager.mLastIndex; ++i) {
      ASSERT_EQ(manager.mUnitBuckets[i], nullptr);
      ASSERT_EQ(manager.mPropBuckets[i], nullptr);
      ASSERT_EQ(manager.mEntityBuckets[i], nullptr);
    }
    const int expected = ((requested + 8191) / 8192) * 8192;
    manager.EnsureSize(requested);
    EXPECT_EQ(manager.mFreeNodeCount, expected);
    EXPECT_EQ(manager.mAllBlocks.size(), expected / 8192);
    int count = 0;
    for (auto* node = manager.mFreeNodeHead; node; node = node->next) {
      ASSERT_LT(count, expected) << "Free-list cycle";
      ++count;
    }
    EXPECT_EQ(count, expected);
    auto* const first = manager.mFreeNodeHead;
    manager.EnsureSize(requested);
    EXPECT_EQ(manager.mFreeNodeHead, first);
    EXPECT_EQ(manager.mAllBlocks.size(), expected / 8192);
  }

  /**
   * A plain loop rather than INSTANTIATE_TEST_SUITE_P: gtest 1.15's macro
   * declares a tuple it only reads in decltype, which clang reports as
   * -Wunused-variable on Linux, where gtest's headers are not system headers.
   */
  TEST(
    OccupationManagerGrowth,
    BucketsChunksAndRepeatedGrowth
  )
  {
    for (const int requested : {0, 1, 16385, 155649}) {
      SCOPED_TRACE(::testing::Message() << "request=" << requested);
      CheckBucketsChunksAndRepeatedGrowth(requested);
    }
  }

  TEST(
    OccupationManagerLifecycle,
    RepeatedConstructionAndDestruction
  )
  {
    for (int i = 0; i < 32; ++i) {
      moho::EntityOccupationManager manager(128, 128);
      manager.EnsureSize(8193);
      ASSERT_EQ(manager.mAllBlocks.size(), 2);
    }
  }

  TEST(
    OccupationManagerLifecycle,
    IncreasingRequestsPreserveTheExistingFreeList
  )
  {
    moho::EntityOccupationManager manager(128, 128);
    for (const int requested : {1, 8193, 16385, 155649}) {
      auto* const oldHead = manager.mFreeNodeHead;
      auto* const oldNext = oldHead ? oldHead->next : nullptr;
      const int expected = ((requested + 8191) / 8192) * 8192;
      manager.EnsureSize(requested);
      EXPECT_EQ(manager.mFreeNodeCount, expected);
      EXPECT_EQ(manager.mAllBlocks.size(), expected / 8192);
      int count = 0;
      int oldHeadCount = 0;
      for (auto* node = manager.mFreeNodeHead; node; node = node->next) {
        ASSERT_LT(count, expected);
        ++count;
        oldHeadCount += node == oldHead;
      }
      EXPECT_EQ(count, expected);
      if (oldHead) {
        EXPECT_EQ(oldHeadCount, 1);
        EXPECT_EQ(oldHead->next, oldNext);
      }
    }
  }

  /**
   * Destroys a test entity in place and frees the storage `MakeGridShape` gave it.
   */
  struct DestroyTestEntity
  {
    void operator()(
      moho::Entity* const entity
    ) const noexcept
    {
      entity->~Entity();
      ::operator delete(static_cast<void*>(entity), std::align_val_t{alignof(moho::Entity)});
    }
  };
  using GridShapePtr = std::unique_ptr<moho::Entity, DestroyTestEntity>;

  /**
   * A grid shape as the game has it: the `CollisionShape<Entity>` base of an entity. The grid reads the army of a shape
   * in the unit buckets through its owner (`EntityOccupationManager::UnitArmyBit`).
   */
  GridShapePtr MakeGridShape(
    moho::EntityOccupationManager& manager,
    const std::uint32_t family
  )
  {
    void* const storage = ::operator new(sizeof(moho::Entity), std::align_val_t{alignof(moho::Entity)});
    GridShapePtr entity(::new (storage) moho::Entity(nullptr, family));
    static_cast<moho::CollisionShapeBase&>(*entity).mSpatialGrid = &manager;
    return entity;
  }

  /**
   * sim_GatherOccupiedCells (64-bit builds): a gather that visits only the occupied cells returns the same shapes in
   * the same order as the walk over every cell, for every family mix, with rects that cross the map's edge.
   */
  void CheckOccupiedGather(
    const std::uint32_t worldWidth,
    const std::uint32_t worldHeight,
    const int shapeCount
  )
  {
    moho::EntityOccupationManager manager(worldWidth, worldHeight);
    const int cellsX = manager.mWidth;
    const int cellsZ = manager.mHeight;
    std::mt19937 random(12345u + worldWidth + worldHeight);
    const auto pick = [&random](const int low, const int high) {
      return std::uniform_int_distribution<int>(low, high)(random);
    };
    constexpr std::uint32_t kFamilies[] = {
      moho::ENTITYTYPE_Unit, moho::ENTITYTYPE_Prop, moho::ENTITYTYPE_Projectile, moho::ENTITYTYPE_Entity
    };
    const auto place = [&](moho::CollisionShapeBase& shape) {
      shape.mStartX = static_cast<std::uint16_t>(pick(0, cellsX - 1));
      shape.mStartZ = static_cast<std::uint16_t>(pick(0, cellsZ - 1));
      shape.mWidth = static_cast<std::uint16_t>(std::min(pick(1, 6), cellsX - shape.mStartX));
      shape.mHeight = static_cast<std::uint16_t>(std::min(pick(1, 6), cellsZ - shape.mStartZ));
    };

    std::vector<GridShapePtr> shapes;
    const auto addShape = [&] {
      GridShapePtr entity = MakeGridShape(manager, kFamilies[pick(0, 3)]);
      moho::CollisionShapeBase& shape = *entity;
      place(shape);
      shape.Add();
      shapes.push_back(std::move(entity));
    };
    for (int i = 0; i < shapeCount; ++i) {
      addShape();
    }

    const auto checkBits = [&] {
#if SCFA_ARCH_64BIT
      moho::EntityCollisionCellNode* const* const families[] = {
        manager.mUnitBuckets, manager.mPropBuckets, manager.mEntityBuckets
      };
      for (int family = 0; family < 3; ++family) {
        for (int bucket = 0; bucket <= manager.mLastIndex; ++bucket) {
          const bool bit = ((manager.mOccupiedBits[family][bucket >> 6] >> (bucket & 63)) & 1u) != 0u;
          ASSERT_EQ(bit, families[family][bucket] != nullptr) << "family " << family << ", bucket " << bucket;
        }
      }
      for (int bucket = 0; bucket <= manager.mLastIndex; ++bucket) {
        int projectiles = 0;
        for (const moho::EntityCollisionCellNode* node = manager.mEntityBuckets[bucket]; node; node = node->next) {
          projectiles += (node->owner->mBucketFlags & moho::ENTITYTYPE_Projectile) != 0u ? 1 : 0;
        }
        ASSERT_EQ(manager.mProjectileNodes[bucket], projectiles) << "bucket " << bucket;
        ASSERT_EQ(((manager.mProjectileBits[bucket >> 6] >> (bucket & 63)) & 1u) != 0u, projectiles != 0)
          << "bucket " << bucket;
      }
#endif
    };

    const auto checkRebuild = [&] {
#if SCFA_ARCH_64BIT
      for (std::vector<std::uint64_t>& bits : manager.mOccupiedBits) {
        std::fill(bits.begin(), bits.end(), 0xA5A5A5A5A5A5A5A5ull); // stale bits, as before a keyframe load
      }
      std::fill(manager.mProjectileBits.begin(), manager.mProjectileBits.end(), 0xA5A5A5A5A5A5A5A5ull);
      std::fill(manager.mProjectileNodes.begin(), manager.mProjectileNodes.end(), std::uint16_t{7u});
      manager.RebuildOccupiedBits();
      checkBits();
#endif
    };

    const auto compareGathers = [&](const int queries) {
      for (int q = 0; q < queries; ++q) {
        moho::CollisionDBRect rect{};
        rect.mStartX = static_cast<std::uint16_t>(pick(0, cellsX + 14)); // past the edge too
        rect.mStartZ = static_cast<std::uint16_t>(pick(0, cellsZ + 14));
        rect.mWidth = static_cast<std::uint16_t>(pick(1, std::max(cellsX / 3, 8)));
        rect.mHeight = static_cast<std::uint16_t>(pick(1, std::max(cellsZ / 3, 8)));
        std::uint32_t flags = 0u;
        while (flags == 0u) {
          for (const std::uint32_t family : kFamilies) {
            flags |= pick(0, 1) != 0 ? family : 0u;
          }
        }
        if (q % 4 == 0) {
          flags = moho::ENTITYTYPE_Projectile; // what a weapon against projectiles asks for
        }
        scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> walked;
        scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> skipped;
        moho::sim_GatherOccupiedCells = false;
        const int walkedCount = manager.GatherUnmarkedUnitsInRect(walked, rect, static_cast<moho::EEntityType>(flags));
        moho::sim_GatherOccupiedCells = true;
        const int skippedCount =
          manager.GatherUnmarkedUnitsInRect(skipped, rect, static_cast<moho::EEntityType>(flags));
        ASSERT_EQ(walkedCount, skippedCount) << "query " << q;
        for (int i = 0; i < walkedCount; ++i) {
          ASSERT_EQ(walked.start_[i], skipped.start_[i]) << "query " << q << ", shape " << i;
        }
      }
    };

    checkBits();
    compareGathers(400);
    // Moves, removals and new shapes: the bits follow every bucket that fills or empties.
    for (int round = 0; round < 5; ++round) {
      for (int i = 0; i < shapeCount / 2; ++i) {
        moho::CollisionShapeBase& shape =
          *shapes[static_cast<std::size_t>(pick(0, static_cast<int>(shapes.size()) - 1))];
        shape.Remove();
        place(shape);
        shape.Add();
      }
      for (int i = 0; i < shapeCount / 8 && !shapes.empty(); ++i) {
        shapes.erase(shapes.begin() + pick(0, static_cast<int>(shapes.size()) - 1));
      }
      for (int i = 0; i < shapeCount / 16; ++i) {
        addShape();
      }
      checkBits();
      compareGathers(200);
    }
    checkRebuild();
    compareGathers(200);
    shapes.clear();
    checkBits();
    moho::sim_GatherOccupiedCells = true;
  }

  TEST(
    OccupationManagerGather,
    OccupiedCellsGiveTheSameShapesInTheSameOrder
  )
  {
    // 64 x 64 cells (one word a row), 256 x 256, a map twice as wide as tall, and 1024 x 1024.
    const struct
    {
      std::uint32_t width;
      std::uint32_t height;
      int shapes;
    } kGrids[] = {{256, 256, 150}, {1024, 1024, 600}, {1024, 512, 400}, {4096, 4096, 3000}};
    for (const auto& grid : kGrids) {
      SCOPED_TRACE(::testing::Message() << "world " << grid.width << " x " << grid.height);
      CheckOccupiedGather(grid.width, grid.height, grid.shapes);
      if (::testing::Test::HasFatalFailure()) {
        return;
      }
    }
  }

#if SCFA_ARCH_64BIT
  /**
   * sim_AroundPointUnitList: the cells of a circle hold a unit exactly when the gather around the point finds it, also
   * for units whose cells wrap at the map's edge.
   */
  TEST(
    OccupationManagerGather,
    AroundPointCellsHoldTheUnitsAGatherFinds
  )
  {
    moho::EntityOccupationManager manager(1024, 512);
    std::mt19937 random(4242u);
    const auto pick = [&random](const int low, const int high) {
      return std::uniform_int_distribution<int>(low, high)(random);
    };
    std::vector<GridShapePtr> shapes;
    for (int i = 0; i < 300; ++i) {
      GridShapePtr entity = MakeGridShape(manager, i % 5 == 0 ? moho::ENTITYTYPE_Prop : moho::ENTITYTYPE_Unit);
      moho::CollisionShapeBase& shape = *entity;
      if (i % 7 != 0) { // the others are in no cell
        shape.mStartX = static_cast<std::uint16_t>(pick(0, manager.mWidth + 2));
        shape.mStartZ = static_cast<std::uint16_t>(pick(0, manager.mHeight + 2));
        shape.mWidth = static_cast<std::uint16_t>(pick(1, 5));
        shape.mHeight = static_cast<std::uint16_t>(pick(1, 5));
        shape.Add();
      }
      shapes.push_back(std::move(entity));
    }

    constexpr float kInfinity = std::numeric_limits<float>::infinity();
    const float radii[] = {0.0f, 3.0f, 40.0f, 200.0f, 900.0f, 999999.0f, kInfinity, -5.0f, std::nanf("")};
    int answered = 0;
    for (int query = 0; query < 900; ++query) {
      const float radius = radii[query % 9];
      const moho::math::Vector3f center{
        static_cast<float>(pick(-100, 1100)), 0.0f, static_cast<float>(pick(-100, 600))
      };
      moho::SAroundPointCells cells{};
      if (!moho::COGRID_AroundPointCells(manager, center, radius, cells)) {
        continue;
      }
      ++answered;
      std::size_t cellsWithUnits = 0u;
      for (int z = cells.mStartZ; z < cells.mStartZ + cells.mCountZ; ++z) {
        for (int x = cells.mStartX; x < cells.mStartX + cells.mCountX; ++x) {
          cellsWithUnits += manager.mUnitBuckets[x + (z << manager.mGridWidthShift)] != nullptr ? 1u : 0u;
        }
      }
      ASSERT_EQ(cells.CountWithUnits(std::numeric_limits<std::size_t>::max()), cellsWithUnits) << "query " << query;
      moho::CollisionDBRect rect{};
      (void)moho::func_AABoxToRect(
        &rect,
        moho::math::AxisAlignedBox3f{
          moho::math::Vector3f{center.x - radius, -10000.0f, center.z - radius},
          moho::math::Vector3f{center.x + radius, 10000.0f, center.z + radius},
        }
      );
      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> found;
      (void)manager.GatherUnmarkedUnitsInRect(found, rect, moho::ENTITYTYPE_Unit);
      for (const GridShapePtr& entity : shapes) {
        moho::CollisionShapeBase* const shape = entity.get();
        ASSERT_EQ(cells.HoldUnit(*shape), std::find(found.begin(), found.end(), shape) != found.end())
          << "query " << query << ", radius " << radius;
      }
    }
    EXPECT_GT(answered, 300);
    shapes.clear();
  }

  /**
   * sim_PatrolCandidates: a gather of units and props gives each cell's units, then its props, and takes a shape at
   * the first cell of its rect it reaches, row by row. So the units-only gather and the props-only gather, merged by
   * each shape's first-cell walk position with units first, are the full gather, element for element; and a prop node
   * linked, unlinked or relinked in place stamps its 8 x 8-cell block, while a unit does not.
   */
  TEST(
    OccupationManagerGather,
    UnitsAndPropsMergeByFirstCellIntoTheFullGather
  )
  {
    moho::EntityOccupationManager manager(1024, 1024);
    const int cellsX = manager.mWidth;
    const int cellsZ = manager.mHeight;
    std::mt19937 random(777u);
    const auto pick = [&random](const int low, const int high) {
      return std::uniform_int_distribution<int>(low, high)(random);
    };
    const auto place = [&](moho::CollisionShapeBase& shape) {
      shape.mWidth = static_cast<std::uint16_t>(pick(1, 5));
      shape.mHeight = static_cast<std::uint16_t>(pick(1, 5));
      shape.mStartX = static_cast<std::uint16_t>(pick(0, cellsX - shape.mWidth));
      shape.mStartZ = static_cast<std::uint16_t>(pick(0, cellsZ - shape.mHeight));
    };
    std::vector<GridShapePtr> shapes;
    for (int i = 0; i < 4000; ++i) {
      GridShapePtr entity = MakeGridShape(manager, pick(0, 2) == 0 ? moho::ENTITYTYPE_Unit : moho::ENTITYTYPE_Prop);
      moho::CollisionShapeBase& shape = *entity;
      place(shape);
      shape.Add();
      shapes.push_back(std::move(entity));
    }
    int compared = 0;
    for (int q = 0; q < 600; ++q) {
      moho::CollisionDBRect rect{};
      rect.mStartX = static_cast<std::uint16_t>(pick(0, cellsX - 1));
      rect.mStartZ = static_cast<std::uint16_t>(pick(0, cellsZ - 1));
      rect.mWidth = static_cast<std::uint16_t>(pick(1, 60));
      rect.mHeight = static_cast<std::uint16_t>(pick(1, 60));
      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> full;
      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> units;
      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> props;
      const int fullCount = manager.GatherUnmarkedUnitsInRect(
        full, rect, static_cast<moho::EEntityType>(moho::ENTITYTYPE_Unit | moho::ENTITYTYPE_Prop)
      );
      const int unitCount = manager.GatherUnmarkedUnitsInRect(units, rect, moho::ENTITYTYPE_Unit);
      const int propCount = manager.GatherUnmarkedUnitsInRect(props, rect, moho::ENTITYTYPE_Prop);
      std::vector<moho::CollisionShapeBase*> merged;
      int prop = 0;
      bool walks = true;
      std::uint32_t propWalk = 0u;
      const auto walkOf = [&](const moho::CollisionShapeBase& shape, std::uint32_t& walk) {
        return moho::COGRID_FirstCellWalkIndex(manager, rect, shape, walk);
      };
      for (int u = 0; u < unitCount && walks; ++u) {
        std::uint32_t unitWalk = 0u;
        walks = walkOf(*units.start_[u], unitWalk);
        while (walks && prop < propCount && (walks = walkOf(*props.start_[prop], propWalk)) && propWalk < unitWalk) {
          merged.push_back(props.start_[prop++]);
        }
        merged.push_back(units.start_[u]);
      }
      for (; walks && prop < propCount; ++prop) {
        merged.push_back(props.start_[prop]);
      }
      if (!walks) {
        continue; // a walk past the grid's edge: the search takes the full gather there
      }
      ++compared;
      ASSERT_EQ(static_cast<int>(merged.size()), fullCount) << "query " << q;
      for (int i = 0; i < fullCount; ++i) {
        ASSERT_EQ(merged[static_cast<std::size_t>(i)], full.start_[i]) << "query " << q << ", shape " << i;
      }
    }
    EXPECT_GT(compared, 400);

    manager.EnsurePropBlockStamps();
    const auto blockStamp = [&manager, cellsX](const moho::CollisionShapeBase& shape) {
      const int blocksX = (cellsX + 7) / 8;
      return manager.mPropBlockStamps[static_cast<std::size_t>(shape.mStartZ / 8) * blocksX + shape.mStartX / 8];
    };
    for (const GridShapePtr& entity : shapes) {
      moho::CollisionShapeBase& shape = *entity;
      const bool isProp = (shape.mBucketFlags & 0x200u) != 0u && (shape.mBucketFlags & 0x100u) == 0u;
      const std::uint32_t before = moho::gPropPlaceSerial;
      const std::uint32_t stampBefore = blockStamp(shape);
      const moho::CollisionDBRect same = shape;
      moho::CollisionShapeBase::ApplyDeferredRelink({&shape, same}); // a shape change that keeps the cells
      if (isProp) {
        EXPECT_GT(blockStamp(shape), before);
      } else {
        EXPECT_EQ(blockStamp(shape), stampBefore);
      }
      shape.Remove();
      place(shape);
      shape.Add();
      if (isProp) {
        EXPECT_GT(blockStamp(shape), before);
      }
    }
  }

  /**
   * sim_GatherAreaStamps: what a grid gather reads of one candidate.
   */
  struct SeenCandidate
  {
    const moho::Entity* entity;
    const moho::CColPrimitiveBase* primitive;
    moho::math::AxisAlignedBox3f bounds;
    moho::math::AxisAlignedBox3f shape;

    [[nodiscard]] bool operator==(
      const SeenCandidate& other
    ) const noexcept
    {
      return entity == other.entity && primitive == other.primitive &&
        std::memcmp(&bounds, &other.bounds, sizeof(bounds)) == 0 &&
        std::memcmp(&shape, &other.shape, sizeof(shape)) == 0;
    }
  };

  std::vector<SeenCandidate> SeeCandidates(
    moho::EntityOccupationManager& manager,
    const moho::CollisionDBRect& rect,
    const moho::EEntityType flags
  )
  {
    scfa::core::FastVectorN<moho::Entity*, 20> found;
    (void)manager.GatherUnmarkedEntities(found, rect, flags);
    std::vector<SeenCandidate> seen;
    for (const moho::Entity* const entity : found) {
      SeenCandidate candidate{entity, entity->CollisionExtents, entity->mAABox, {}};
      if (entity->CollisionExtents != nullptr) {
        candidate.shape = entity->CollisionExtents->GetBoundingBox();
      }
      seen.push_back(candidate);
    }
    return seen;
  }

  /**
   * sim_GatherAreaStamps: units and props that move, change or lose their shape, come and go or enter their cells
   * again, some past the map's edge. A prepared gather that counts as unchanged must find the same candidates with the
   * same bounds and shapes in the same order; and most gathers must stay good after a change elsewhere.
   */
  TEST(
    OccupationManagerGather,
    AreaStampsNoticeEveryChangeAGatherCanSee
  )
  {
    moho::EntityOccupationManager manager(1024, 512);
    std::mt19937 random(90210u);
    const auto pick = [&random](const int low, const int high) {
      return low + static_cast<int>(random() % static_cast<std::uint32_t>(high - low + 1));
    };
    const auto makeBox = [&pick]() {
      moho::math::Box3f shape{};
      shape.Axis[0] = {1.0f, 0.0f, 0.0f};
      shape.Axis[1] = {0.0f, 1.0f, 0.0f};
      shape.Axis[2] = {0.0f, 0.0f, 1.0f};
      shape.Extent[0] = static_cast<float>(pick(1, 9));
      shape.Extent[1] = 1.0f;
      shape.Extent[2] = static_cast<float>(pick(1, 9));
      return shape;
    };
    const auto moveTo = [](moho::Entity& entity, const float x, const float z) {
      moho::VTransform place = entity.mVarDat.mCurTransform;
      place.pos_ = {x, 0.0f, z};
      entity.SetPendingTransform(place, 0.0f);
      entity.AdvanceCoords();
    };
    const auto make = [&](const int i) {
      GridShapePtr entity = MakeGridShape(manager, i % 3 == 0 ? moho::ENTITYTYPE_Unit : moho::ENTITYTYPE_Prop);
      entity->SetCollisionBoxShape(makeBox());
      moveTo(*entity, static_cast<float>(pick(0, 1030)), static_cast<float>(pick(0, 518)));
      return entity;
    };
    std::vector<GridShapePtr> entities;
    for (int i = 0; i < 600; ++i) {
      entities.push_back(make(i));
    }

    struct Prepared
    {
      moho::CollisionDBRect rect{};
      moho::EEntityType flags = moho::ENTITYTYPE_Unit;
      moho::SGatherArea area{};
      std::vector<SeenCandidate> seen;
    };
    constexpr auto kBoth = static_cast<moho::EEntityType>(moho::ENTITYTYPE_Unit | moho::ENTITYTYPE_Prop);
    int kept = 0;
    int keptPastProps = 0;
    int changed = 0;
    for (int round = 0; round < 60; ++round) {
      if (round == 30) {
        manager.mAreaSerial = 1u << 30u; // the numbers start again
      }
      const moho::SGatherStart start = manager.BeginAreaStamps();
      ASSERT_NE(start.mPeriod, 0u);
      ASSERT_EQ(start.mSerial == 0u, round == 0 || round == 30);
      std::vector<Prepared> gathers(150);
      for (Prepared& gather : gathers) {
        gather.rect.mStartX = static_cast<std::uint16_t>(pick(0, manager.mWidth - 1));
        gather.rect.mStartZ = static_cast<std::uint16_t>(pick(0, manager.mHeight - 1));
        gather.rect.mWidth = static_cast<std::uint16_t>(pick(1, 24));
        gather.rect.mHeight = static_cast<std::uint16_t>(pick(1, 24));
        gather.flags = pick(0, 1) == 0 ? moho::ENTITYTYPE_Unit : kBoth;
        gather.area = manager.AreaOf(gather.rect);
        ASSERT_TRUE(gather.area.mKnown);
        gather.seen = SeeCandidates(manager, gather.rect, gather.flags);
        ASSERT_TRUE(manager.AreaUnchanged(gather.area, gather.flags, start));
        ASSERT_FALSE(manager.AreaUnchanged(gather.area, moho::ENTITYTYPE_Projectile, start));
      }
      bool unitsChanged = false;
      for (int change = 0; change < 8; ++change) {
        const std::size_t index = random() % entities.size();
        moho::Entity& entity = *entities[index];
        const moho::math::Vector3f from = entity.mVarDat.mCurTransform.pos_;
        unitsChanged = unitsChanged || index % 3u == 0u;
        switch (pick(0, 6)) {
        case 0: // stays in its cells most of the time
          moveTo(entity, from.x + 0.25f, from.z);
          break;
        case 1:
          moveTo(entity, static_cast<float>(pick(0, 1030)), static_cast<float>(pick(0, 518)));
          break;
        case 2:
          entity.SetCollisionBoxShape(makeBox());
          break;
        case 3:
          entity.SetCollisionSphereShape({0.0f, 0.0f, 0.0f}, static_cast<float>(pick(1, 9)));
          break;
        case 4:
          entity.SetCollisionShapeNone();
          break;
        case 5: // into the same cells again: first in their lists now
          entity.Remove();
          entity.Add();
          break;
        default:
          entities[index].reset();
          entities[index] = make(static_cast<int>(index));
          break;
        }
        for (const Prepared& gather : gathers) {
          const bool same = SeeCandidates(manager, gather.rect, gather.flags) == gather.seen;
          if (manager.AreaUnchanged(gather.area, gather.flags, start)) {
            ASSERT_TRUE(same) << "round " << round << ", change " << change;
            ++kept;
            keptPastProps += !unitsChanged && gather.flags == moho::ENTITYTYPE_Unit ? 1 : 0;
          }
          changed += same ? 0 : 1;
        }
      }
      const moho::SGatherStart later = manager.BeginAreaStamps(); // what was prepared before it is no longer good
      EXPECT_NE(later.mPeriod, start.mPeriod);
      EXPECT_GT(later.mSerial, start.mSerial);
      EXPECT_FALSE(manager.AreaUnchanged(gathers[0].area, kBoth, start));
      EXPECT_TRUE(manager.AreaUnchanged(gathers[0].area, kBoth, later));
      manager.EndAreaStamps();
      EXPECT_FALSE(manager.AreaUnchanged(gathers[0].area, kBoth, later));
      moveTo(*entities[0], 40.0f, 40.0f); // not noted, so nothing from before may count as unchanged later
      EXPECT_NE(manager.BeginAreaStamps().mPeriod, later.mPeriod);
      EXPECT_FALSE(manager.AreaUnchanged(gathers[0].area, kBoth, later));
      manager.EndAreaStamps();
    }
    EXPECT_GT(kept, 40000); // of 72,000
    EXPECT_GT(keptPastProps, 500);
    EXPECT_GT(changed, 1000);

    moho::CollisionDBRect wide{};
    wide.mStartX = static_cast<std::uint16_t>(manager.mWidth); // past the edge: no known blocks
    wide.mWidth = wide.mHeight = 2u;
    EXPECT_FALSE(manager.AreaOf(wide).mKnown);
    EXPECT_FALSE(manager.AreaUnchanged({}, kBoth, manager.BeginAreaStamps()));
    entities.clear();
  }

  /**
   * A patrol sweep without a sim: units belong to one of four made-up armies, and some entities never count.
   */
  struct TestPatrolSweep
  {
    moho::math::Vector3f self{};
    std::uint32_t refusedArmies = 0u;
    std::uint32_t wantedProps = moho::PROPKIND_Reclaimable;
    const moho::Entity* claimed = nullptr;
    static inline std::uint32_t kindsTurn = 0u; // another value: every prop's blueprint says something else

    [[nodiscard]] static bool IsUnit(
      const moho::Entity& entity
    )
    {
      return (entity.mBucketFlags & 0x100u) != 0u;
    }
    [[nodiscard]] static std::uint32_t ArmyBit(
      const moho::Entity& entity
    )
    {
      return 1u << (static_cast<std::uint32_t>(entity.id_) % 4u);
    }
    [[nodiscard]] static std::uint32_t PropKinds(
      moho::Entity& entity
    )
    {
      const std::uint32_t id = static_cast<std::uint32_t>(entity.id_) + kindsTurn;
      if (id % 7u == 0u) {
        return 0u;
      }
      return moho::PROPKIND_Reclaimable | (id % 5u == 0u ? 0u : moho::PROPKIND_Energy) |
        (id % 3u == 0u ? moho::PROPKIND_Mass : 0u);
    }
    [[nodiscard]] static bool UnitMayCount(
      const moho::Entity& entity
    )
    {
      return static_cast<std::uint32_t>(entity.id_) % 7u != 0u;
    }
    [[nodiscard]] const moho::math::Vector3f& From() const
    {
      return self;
    }
    [[nodiscard]] std::uint32_t WantedProps() const
    {
      return wantedProps;
    }
    [[nodiscard]] bool Accepts(
      moho::Entity* const entity,
      float& weight
    ) const
    {
      const auto id = static_cast<std::uint32_t>(entity->id_);
      weight = !IsUnit(*entity) ? 1.0f : (id % 3u == 0u ? 2.0f : 0.5f);
      if (IsUnit(*entity)) {
        return id % 7u != 0u && (ArmyBit(*entity) & refusedArmies) == 0u;
      }
      return (PropKinds(*entity) & wantedProps) != 0u && entity != claimed;
    }
    [[nodiscard]] float WeightedDistanceSq(
      const moho::math::Vector3f& position,
      const float weight
    ) const
    {
      const float dx = self.x - position.x;
      const float dy = self.y - position.y;
      const float dz = self.z - position.z;
      return (dx * dx + dy * dy + dz * dz) * weight;
    }
    [[nodiscard]] std::uint64_t RefusedArmies() const
    {
      return refusedArmies;
    }
  };

  /**
   * sim_PatrolCandidates: the search that starts at the nearest block of props picks what the full gather with the box
   * test first picks: the first of the nearest, also when props or a unit and a prop tie, and never one outside the
   * box. Several patrols share the grid's blocks while props move, go and come between their searches. The places lie
   * on a coarse lattice up to and past the map's edges, so ties and shapes that only touch the box or a block are
   * common.
   */
  void CheckPatrolSearch(
    const int entityCount,
    const int rounds
  )
  {
    constexpr int kCellsX = 128;
    constexpr int kCellsZ = 64;
    moho::EntityOccupationManager manager(kCellsX * 4, kCellsZ * 4);
    std::mt19937 random(4242u);
    // Not a standard distribution, whose numbers differ between libraries: the cases counted below come up everywhere.
    const auto pick = [&random](const int low, const int high) {
      return low + static_cast<int>(random() % static_cast<std::uint32_t>(high - low + 1));
    };
    std::vector<GridShapePtr> entities;
    const auto place = [&](moho::Entity& entity) {
      moho::math::Vector3f& position = entity.mVarDat.mCurTransform.pos_;
      const float height = pick(0, 9) == 0 ? 160.0f : 0.0f;
      position = {static_cast<float>(pick(0, kCellsX) * 4), height, static_cast<float>(pick(0, kCellsZ) * 4)};
      if (pick(0, 3) == 0 && !entities.empty()) { // as near as another one from everywhere
        position = entities[random() % entities.size()]->mVarDat.mCurTransform.pos_;
      }
      entity.UpdateCollision();
    };
    const auto make = [&](const int id) {
      GridShapePtr entity = MakeGridShape(manager, id % 4 == 0 ? moho::ENTITYTYPE_Unit : moho::ENTITYTYPE_Prop);
      entity->id_ = static_cast<moho::EntId>(id / 4);
      moho::math::Box3f shape{};
      shape.Center = {static_cast<float>(pick(-1, 1) * 6), 0.0f, static_cast<float>(pick(-1, 1) * 6)}; // off its place
      shape.Axis[0] = {1.0f, 0.0f, 0.0f};
      shape.Axis[1] = {0.0f, 1.0f, 0.0f};
      shape.Axis[2] = {0.0f, 0.0f, 1.0f};
      shape.Extent[0] = static_cast<float>(pick(1, pick(0, 9) == 0 ? 24 : 4));
      shape.Extent[1] = 1.0f;
      shape.Extent[2] = static_cast<float>(pick(1, 4));
      if (pick(0, 3) == 0) {
        entity->CollisionExtents = new moho::CColPrimitive<moho::math::Sphere3f>(shape.Center, shape.Extent[0]);
      } else {
        entity->CollisionExtents = new moho::CColPrimitive<moho::math::Box3f>(shape);
      }
      place(*entity);
      return entity;
    };
    for (int id = 0; id < entityCount; ++id) {
      entities.push_back(make(id));
    }

    std::vector<moho::math::Box3f> boxes(5);
    TestPatrolSweep sweep;
    int compared = 0;
    std::uint64_t blockAnswers = 0u;
    int unitsFromBlocks = 0;
    int unitsTied = 0;
    int unitAndProp = 0;
    int unitFirst = 0;
    int propsTied = 0;
    int oneCellTied = 0;
    int nearerOutside = 0;
    int found = 0;
    int foundProp = 0;
    int atEdge = 0;
    int nothing = 0;
    for (int round = 0; round < rounds; ++round) {
      moho::math::Box3f& box = boxes[static_cast<std::size_t>(round) % boxes.size()];
      if (round % 20 < static_cast<int>(boxes.size())) {
        const float yaw = static_cast<float>(pick(0, 15)) * 0.39269908f;
        box.Center = {static_cast<float>(pick(0, kCellsX) * 4), 0.0f, static_cast<float>(pick(0, kCellsZ) * 4)};
        box.Axis[0] = {std::cos(yaw), 0.0f, -std::sin(yaw)};
        box.Axis[1] = {0.0f, 1.0f, 0.0f};
        box.Axis[2] = {std::sin(yaw), 0.0f, std::cos(yaw)};
        box.Extent[0] = static_cast<float>(pick(2, 8) * 4);
        box.Extent[1] = 100.0f;
        box.Extent[2] = static_cast<float>(pick(4, 50) * 4);
      }
      // Every third time the units stay where they are, as while many patrols begin in one step: a search from the
      // blocks of units (sim_PatrolUnitBlocks), sometimes on ones filled by the search before.
      const int changes = round % 3 == 2 ? 0 : pick(0, 8);
      moho::gUnitPlacesVersion += changes != 0 ? 1u : 0u; // as every step a unit takes
      for (int i = changes; i > 0; --i) {
        const int id = pick(0, static_cast<int>(entities.size()) - 1);
        moho::Entity& entity = *entities[static_cast<std::size_t>(id)];
        switch (pick(0, 4)) {
        case 0:
          entities[static_cast<std::size_t>(id)] = make(id); // the old one leaves the grid and is freed
          break;
        case 1: // near its place, most often in the same cells
          entity.mVarDat.mCurTransform.pos_.x += static_cast<float>(pick(-3, 3)) * 0.5f;
          entity.mVarDat.mCurTransform.pos_.z += static_cast<float>(pick(-3, 3)) * 0.5f;
          entity.UpdateCollision();
          break;
        case 2: // into the same cells again: first in their lists now
          entity.Remove();
          entity.Add();
          break;
        default:
          place(entity);
          break;
        }
      }
      if (round % 50 == 25) {
        ++TestPatrolSweep::kindsTurn;
        ++moho::gPropPlaceGeneration;
      }
      std::fill(manager.mUnitArmyBits.begin(), manager.mUnitArmyBits.end(), 0u);
      for (std::size_t cell = 0; cell < manager.mUnitArmyBits.size(); ++cell) {
        for (const auto* node = manager.mUnitBuckets[cell]; node != nullptr; node = node->next) {
          manager.mUnitArmyBits[cell] |=
            TestPatrolSweep::ArmyBit(*moho::CollisionShape<moho::Entity>::OwnerOf(node->owner));
        }
      }
      sweep.self = {static_cast<float>(pick(0, kCellsX) * 4), 0.0f, static_cast<float>(pick(0, kCellsZ) * 4)};
      sweep.refusedArmies = static_cast<std::uint32_t>(pick(0, 15));
      constexpr std::uint32_t kWanted[] = {
        0u, moho::PROPKIND_Energy, moho::PROPKIND_Mass, moho::PROPKIND_Reclaimable, moho::PROPKIND_Reclaimable
      };
      sweep.wantedProps = kWanted[pick(0, 4)];
      sweep.claimed = nullptr;

      moho::SPatrolArea area;
      moho::Entity* best = nullptr;
      if (!moho::PATROL_FindNearest(sweep, manager, box, area, best)) {
        continue; // the search takes the full gather there
      }
      if (best != nullptr && !TestPatrolSweep::IsUnit(*best) && pick(0, 1) == 0) { // as after it was tried once
        sweep.claimed = best;
        if (!moho::PATROL_FindNearest(sweep, manager, box, area, best)) {
          continue;
        }
      }
      ++compared;

      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> all;
      const int count = manager.GatherUnmarkedUnitsInRect(
        all, area.mRect, static_cast<moho::EEntityType>(moho::ENTITYTYPE_Unit | moho::ENTITYTYPE_Prop)
      );
      moho::Entity* expected = nullptr;
      float expectedDistance = std::numeric_limits<float>::infinity();
      float outsideDistance = std::numeric_limits<float>::infinity();
      std::vector<moho::Entity*> asNear;
      for (int i = 0; i < count; ++i) {
        moho::Entity* const entity = moho::CollisionShape<moho::Entity>::OwnerOf(all.start_[i]);
        float weight = 1.0f;
        if (!sweep.Accepts(entity, weight)) {
          continue;
        }
        const float distance = sweep.WeightedDistanceSq(entity->mVarDat.mCurTransform.pos_, weight);
        if (!moho::COGRID_BoxHitsEntity(box, area.mBounds, *entity)) {
          outsideDistance = std::min(outsideDistance, distance);
          continue;
        }
        EXPECT_TRUE(moho::COGRID_BoxMayHitWithin(box, entity->mAABox)) << "round " << round;
        if (expectedDistance > distance) {
          expectedDistance = distance;
          expected = entity;
          asNear.clear();
        } else if (expectedDistance == distance) {
          asNear.push_back(entity);
        }
      }
      ASSERT_EQ(best, expected) << "round " << round;
      const bool fromBlocks = manager.mUnitBlockAnswers != blockAnswers;
      blockAnswers = manager.mUnitBlockAnswers;
      if (expected == nullptr) {
        ++nothing;
        continue;
      }
      ++found;
      nearerOutside += outsideDistance < expectedDistance ? 1 : 0;
      const bool unit = TestPatrolSweep::IsUnit(*expected);
      foundProp += unit ? 0 : 1;
      const auto cellOf = [&](const moho::Entity& entity) {
        std::uint32_t walk = 0u;
        (void)moho::COGRID_FirstCellWalkIndex(manager, area.mRect, entity, walk);
        return walk;
      };
      bool other = false;
      bool unitTies = false;
      bool same = false;
      bool sameCell = false;
      for (const moho::Entity* const entity : asNear) {
        const bool alike = TestPatrolSweep::IsUnit(*entity) == unit;
        other = other || !alike;
        unitTies = unitTies || (alike && unit);
        same = same || (alike && !unit);
        sameCell = sameCell || (alike && !unit && cellOf(*entity) == cellOf(*expected));
      }
      unitsFromBlocks += fromBlocks && unit ? 1 : 0;
      unitsTied += fromBlocks && unit && unitTies ? 1 : 0;
      unitAndProp += other ? 1 : 0;
      unitFirst += other && unit ? 1 : 0;
      propsTied += same ? 1 : 0;
      oneCellTied += sameCell ? 1 : 0;
      atEdge += !unit &&
          (expected->mStartX == 0 || expected->mStartZ == 0 || expected->mStartX + expected->mWidth == manager.mWidth ||
           expected->mStartZ + expected->mHeight == manager.mHeight)
        ? 1
        : 0;
    }
    // Every case the search treats on its own came up.
    EXPECT_GT(compared, rounds * 9 / 10);
    EXPECT_GT(found, rounds / 2);
    EXPECT_GT(foundProp, rounds / 6);
    EXPECT_GT(nothing, rounds / 60);
    EXPECT_GT(nearerOutside, rounds / 4);
    EXPECT_GT(manager.mUnitBlockAnswers, static_cast<std::uint64_t>(rounds) / 4u);
    EXPECT_GT(unitsFromBlocks, rounds / 60);
    EXPECT_GT(unitsTied, 0);
    EXPECT_GT(unitAndProp, 1);
    EXPECT_GT(unitFirst, 0);
    EXPECT_GT(propsTied, rounds / 100);
    EXPECT_GT(oneCellTied, 3);
    EXPECT_GT(atEdge, rounds / 200);
    entities.clear();
  }

  TEST(
    OccupationManagerGather,
    PatrolSearchPicksTheFullGathersFirstNearest
  )
  {
    CheckPatrolSearch(1200, 12000);
  }

  TEST(
    OccupationManagerGather,
    PatrolSearchWithFewPropsPicksTheFullGathersFirstNearest
  )
  {
    CheckPatrolSearch(160, 12000);

    const moho::EntityOccupationManager odd(512, 240); // its cells aren't the buckets shapes are linked into
    moho::SPatrolArea area;
    EXPECT_FALSE(odd.PatrolAreaOf({}, area));
  }

  /**
   * sim_PatrolCandidates: the units a patrol's gather leaves out by army are ones its alliance test refuses, whatever
   * sets an army is in, for armies past the bits' range and for units without an army; the others keep their order.
   */
  TEST(
    OccupationManagerGather,
    PatrolLeavesOutOnlyArmiesItsAllianceTestRefuses
  )
  {
    constexpr int kArmies = 70; // the bits hold 63 armies; the rest share the last one
    std::vector<std::unique_ptr<moho::CArmyImpl>> armies;
    for (int index = 0; index < kArmies; ++index) {
      armies.push_back(std::make_unique<moho::CArmyImpl>());
      armies.back()->mConstDat.mArmyIndex = index;
    }
    std::mt19937 random(2024u);
    // Not a standard distribution, whose numbers differ between libraries: the cases counted below come up everywhere.
    const auto pick = [&random](const int low, const int high) {
      return low + static_cast<int>(random() % static_cast<std::uint32_t>(high - low + 1));
    };
    moho::EntityOccupationManager manager(256, 256);
    std::vector<GridShapePtr> units;
    for (int i = 0; i < 700; ++i) {
      GridShapePtr unit = MakeGridShape(manager, moho::ENTITYTYPE_Unit);
      const int index = pick(0, kArmies);
      unit->ArmyRef = index < kArmies ? armies[static_cast<std::size_t>(index)].get() : nullptr;
      moho::CollisionShapeBase& shape = *unit;
      shape.mWidth = static_cast<std::uint16_t>(pick(1, 2));
      shape.mHeight = static_cast<std::uint16_t>(pick(1, 2));
      shape.mStartX = static_cast<std::uint16_t>(pick(0, manager.mWidth - shape.mWidth));
      shape.mStartZ = static_cast<std::uint16_t>(pick(0, manager.mHeight - shape.mHeight));
      shape.Add();
      units.push_back(std::move(unit));
    }
    moho::CollisionDBRect rect{};
    rect.mWidth = static_cast<std::uint16_t>(manager.mWidth);
    rect.mHeight = static_cast<std::uint16_t>(manager.mHeight);
    int leftOut = 0;
    int alliesPicked = 0;
    for (int round = 0; round < 400; ++round) {
      // A new army each round: its sets are the ones an alliance change leaves, an army in several of them included.
      moho::CArmyImpl self;
      self.mConstDat.mArmyIndex = pick(0, kArmies - 1);
      for (int index = 0; index < kArmies; ++index) {
        const int sets = pick(0, 7);
        for (auto [bit, set] :
             {std::pair{1, &self.mVarDat.mNeutrals},
              std::pair{2, &self.mVarDat.mAllies},
              std::pair{4, &self.mVarDat.mEnemies}}) {
          if ((sets & bit) != 0) {
            (void)set->Add(static_cast<unsigned int>(index));
          }
        }
      }
      const bool alliesCount = round % 2 == 0;
      const std::uint64_t refused = moho::PATROL_RefusedArmies(self, alliesCount);
      EXPECT_EQ(refused >> 63u, 0u) << "round " << round;
      const auto counts = [&](const moho::Entity& unit) {
        const moho::EAlliance alliance = self.GetAllianceWith(unit.ArmyRef);
        return alliance == moho::ALLIANCE_Enemy || (alliance == moho::ALLIANCE_Ally && alliesCount);
      };
      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> all;
      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> some;
      const int allCount = manager.GatherUnmarkedUnitsInRect(all, rect, moho::ENTITYTYPE_Unit);
      const int someCount = manager.GatherUnmarkedUnitsInRect(some, rect, moho::ENTITYTYPE_Unit, refused);
      const auto counted = [&](const auto& shapes, const int count) {
        std::vector<const moho::Entity*> out;
        for (int i = 0; i < count; ++i) {
          const moho::Entity* const unit = moho::CollisionShape<moho::Entity>::OwnerOf(shapes.start_[i]);
          if (counts(*unit)) {
            out.push_back(unit);
            alliesPicked += self.GetAllianceWith(unit->ArmyRef) == moho::ALLIANCE_Ally ? 1 : 0;
          }
        }
        return out;
      };
      ASSERT_EQ(counted(some, someCount), counted(all, allCount)) << "round " << round;
      leftOut += allCount - someCount;
    }
    EXPECT_GT(leftOut, 10000);
    EXPECT_GT(alliesPicked, 1000);
  }
#endif

#if defined(SCFA_OCCUPATION_DELETE_TRACE)
  TEST(
    OccupationManagerDeallocation,
    EveryArrayAllocationUsesArrayDelete
  )
  {
    for (const int requested : {0, 1, 16385, 155649}) {
      AllocationTrace trace;
      void* watched[32]{};
      int watchedCount = 0;
      {
        moho::EntityOccupationManager manager(128, 256);
        manager.EnsureSize(requested);
        ASSERT_LE(manager.mAllBlocks.size() + 3, 32u);
        watched[watchedCount++] = manager.mUnitBuckets;
        watched[watchedCount++] = manager.mPropBuckets;
        watched[watchedCount++] = manager.mEntityBuckets;
        for (auto* block : manager.mAllBlocks)
          watched[watchedCount++] = block;
      }
      // Stop observing before assertion reporting can allocate or reuse memory.
      activeTrace = trace.previous;
      ASSERT_FALSE(trace.overflow) << "request=" << requested;
      for (int i = 0; i < watchedCount; ++i) {
        const auto* const entry = trace.Find(watched[i]);
        ASSERT_NE(entry, nullptr) << "request=" << requested << ", allocation=" << i;
        EXPECT_TRUE(entry->arrayNew) << "request=" << requested << ", allocation=" << i;
        EXPECT_EQ(entry->arrayDeletes, 1) << "request=" << requested << ", allocation=" << i;
        EXPECT_EQ(entry->scalarDeletes, 0) << "request=" << requested << ", allocation=" << i;
      }
    }
  }
#endif
} // namespace
