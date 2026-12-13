// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <new>
#include <random>
#include <vector>

#include "moho/entity/Entity.h"
#include "moho/sim/COGrid.h"
#include "platform/PlatformDefines.h"

namespace moho
{
  extern bool sim_GatherOccupiedCells; // COGrid.cpp
}

#if defined(SCFA_OCCUPATION_DELETE_TRACE)
namespace
{
  struct AllocationTrace;
  thread_local AllocationTrace* activeTrace = nullptr;
  // Only the outermost new/delete entry point counts: the array forms forward
  // to the scalar ones, and that inner call must not show up as a second one.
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
  // These cases execute the actual engine manager and its ordinary allocator.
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

  // A plain loop rather than INSTANTIATE_TEST_SUITE_P: gtest 1.15's macro
  // declares a tuple it only reads in decltype, which clang reports as
  // -Wunused-variable on Linux, where gtest's headers are not system headers.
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

  /// Destroys a test entity in place and frees the storage `MakeGridShape` gave it.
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
   * in the unit buckets through its owner (`EntityOccupationManager::UnitArmyBit`), so a bare `CollisionShapeBase`
   * there reads past its own allocation. The entity has no sim, so no army, which the grid treats as an army of its
   * own. Its storage is plain memory: `Entity::operator new` takes the entity slab or pool, which only a running sim
   * sets up.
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
   * the same order as the walk over every cell, for every family mix, with rects that cross the map's edge, after
   * shapes moved and went away. The bits match the bucket heads throughout, and a rebuild from the heads (a keyframe
   * load) gives the same bits. On x86 the switch has no effect.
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

    const auto checkBits = [&manager] {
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
#endif
    };

    const auto checkRebuild = [&manager, &checkBits] {
#if SCFA_ARCH_64BIT
      for (std::vector<std::uint64_t>& bits : manager.mOccupiedBits) {
        std::fill(bits.begin(), bits.end(), 0xA5A5A5A5A5A5A5A5ull); // stale bits, as before a keyframe load
      }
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
        gpg::core::FastVectorN<moho::CollisionShapeBase*, 20> walked;
        gpg::core::FastVectorN<moho::CollisionShapeBase*, 20> skipped;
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
      gpg::core::FastVectorN<moho::CollisionShapeBase*, 20> full;
      gpg::core::FastVectorN<moho::CollisionShapeBase*, 20> units;
      gpg::core::FastVectorN<moho::CollisionShapeBase*, 20> props;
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
#endif

#if defined(SCFA_OCCUPATION_DELETE_TRACE)
  // Retail allocates the three bucket arrays (0x004FCD60/82/A4) and every node
  // block (0x004FCEA5) with operator new[] (0x00A82130) and frees all four in
  // the destructor with operator delete[] (0x00A82542, 0x004FCE15..0x004FCE4C).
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
