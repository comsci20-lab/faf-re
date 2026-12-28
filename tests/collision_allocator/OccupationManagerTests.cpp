// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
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
#endif
    };

    const auto checkRebuild = [&] {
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

  /// A patrol sweep without a sim: units belong to one of four made-up armies, and some entities never count.
  struct TestPatrolSweep
  {
    moho::math::Vector3f self{};
    std::uint32_t refusedArmies = 0u;
    bool countsProps = true;

    [[nodiscard]] bool CountsProps() const
    {
      return countsProps;
    }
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
    [[nodiscard]] bool Accepts(
      moho::Entity* const entity,
      float& weight
    ) const
    {
      const auto id = static_cast<std::uint32_t>(entity->id_);
      weight = !IsUnit(*entity) ? 1.0f : (id % 3u == 0u ? 2.0f : 0.5f);
      return id % 7u != 0u && (IsUnit(*entity) ? (ArmyBit(*entity) & refusedArmies) == 0u : countsProps);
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
   * sim_PatrolCandidates: the search with the box test last picks what the full gather with the box test first picks:
   * the first of the nearest, also when a unit ties with a prop, and never one outside the box. The places lie on a
   * coarse lattice, so ties and shapes that only touch the box are common. With many entities the boxes' cells hold
   * more props than a list keeps untested, so it keeps the hits only; it also grows past that number while it is kept.
   */
  void CheckPatrolSearch(
    const int entityCount,
    const int rounds,
    const bool expectHitsOnly
  )
  {
    moho::EntityOccupationManager manager(256, 256);
    std::mt19937 random(4242u);
    // Not a standard distribution, whose numbers differ between libraries: the cases counted below come up everywhere.
    const auto pick = [&random](const int low, const int high) {
      return low + static_cast<int>(random() % static_cast<std::uint32_t>(high - low + 1));
    };
    const auto place = [&](moho::Entity& entity) {
      moho::math::Vector3f& position = entity.mVarDat.mCurTransform.pos_;
      position = {pick(4, 60) * 4.0f, pick(0, 9) == 0 ? 160.0f : 0.0f, pick(4, 60) * 4.0f};
      entity.UpdateCollision();
    };
    std::vector<GridShapePtr> entities;
    const auto make = [&](const int id) {
      GridShapePtr entity = MakeGridShape(manager, id % 4 == 0 ? moho::ENTITYTYPE_Unit : moho::ENTITYTYPE_Prop);
      entity->id_ = static_cast<moho::EntId>(id / 4);
      moho::math::Box3f shape{};
      shape.Axis[0] = {1.0f, 0.0f, 0.0f};
      shape.Axis[1] = {0.0f, 1.0f, 0.0f};
      shape.Axis[2] = {0.0f, 0.0f, 1.0f};
      shape.Extent[0] = static_cast<float>(pick(1, 4));
      shape.Extent[1] = 1.0f;
      shape.Extent[2] = static_cast<float>(pick(1, 4));
      entity->CollisionExtents = new moho::CColPrimitive<moho::math::Box3f>(shape);
      place(*entity);
      return entity;
    };
    for (int id = 0; id < entityCount; ++id) {
      entities.push_back(make(id));
    }

    moho::SPatrolProps kept;
    moho::math::Box3f box{};
    TestPatrolSweep sweep;
    int compared = 0;
    int tiesUnitFirst = 0;
    int tiesPropFirst = 0;
    int nearerOutside = 0;
    int found = 0;
    int hitsOnly = 0;
    int becameHitsOnly = 0;
    for (int round = 0; round < rounds; ++round) {
      if (round % 6 == 0) {
        const float yaw = static_cast<float>(pick(0, 7)) * 0.78539816f;
        box.Center = {pick(8, 56) * 4.0f, 0.0f, pick(8, 56) * 4.0f};
        box.Axis[0] = {std::cos(yaw), 0.0f, -std::sin(yaw)};
        box.Axis[1] = {0.0f, 1.0f, 0.0f};
        box.Axis[2] = {std::sin(yaw), 0.0f, std::cos(yaw)};
        box.Extent[0] = static_cast<float>(pick(2, 6) * 4);
        box.Extent[1] = 100.0f;
        box.Extent[2] = static_cast<float>(pick(4, 14) * 4);
      }
      for (int i = pick(0, 8); i > 0; --i) {
        const int id = pick(0, static_cast<int>(entities.size()) - 1);
        if (pick(0, 3) == 0) {
          entities[static_cast<std::size_t>(id)] = make(id); // the old one leaves the grid and is freed
        } else {
          place(*entities[static_cast<std::size_t>(id)]);
        }
      }
      if (expectHitsOnly && round % 6 == 3) {
        for (int i = 0; i < entityCount / 20; ++i) { // many props come to where the box is
          moho::Entity& entity = *entities[static_cast<std::size_t>(pick(0, entityCount - 1))];
          entity.mVarDat.mCurTransform.pos_ = {
            box.Center.x + static_cast<float>(pick(-3, 3) * 4), 0.0f, box.Center.z + static_cast<float>(pick(-3, 3) * 4)
          };
          entity.UpdateCollision();
        }
      }
      std::fill(manager.mUnitArmyBits.begin(), manager.mUnitArmyBits.end(), 0u);
      for (std::size_t cell = 0; cell < manager.mUnitArmyBits.size(); ++cell) {
        for (const auto* node = manager.mUnitBuckets[cell]; node != nullptr; node = node->next) {
          manager.mUnitArmyBits[cell] |=
            TestPatrolSweep::ArmyBit(*moho::CollisionShape<moho::Entity>::OwnerOf(node->owner));
        }
      }
      sweep.self = {pick(0, 64) * 4.0f, 0.0f, pick(0, 64) * 4.0f};
      sweep.refusedArmies = static_cast<std::uint32_t>(pick(0, 15));
      sweep.countsProps = pick(0, 9) != 0;

      moho::Entity* best = nullptr;
      const bool keptAll = round % 6 != 0 && kept.mValid && !kept.mHitsOnly;
      if (!manager.KeepPatrolProps(kept, box) || !moho::PATROL_FindNearest(sweep, manager, kept, best)) {
        continue; // the search takes the full gather there
      }
      ++compared;
      hitsOnly += kept.mHitsOnly ? 1 : 0;
      becameHitsOnly += keptAll && kept.mHitsOnly ? 1 : 0;

      scfa::core::FastVectorN<moho::CollisionShapeBase*, 20> all;
      const int count = manager.GatherUnmarkedUnitsInRect(
        all, kept.mRect, static_cast<moho::EEntityType>(moho::ENTITYTYPE_Unit | moho::ENTITYTYPE_Prop)
      );
      moho::Entity* expected = nullptr;
      float expectedDistance = std::numeric_limits<float>::infinity();
      float outsideDistance = std::numeric_limits<float>::infinity();
      bool tied = false;
      std::size_t props = 0;
      for (int i = 0; i < count; ++i) {
        moho::Entity* const entity = moho::CollisionShape<moho::Entity>::OwnerOf(all.start_[i]);
        // The list holds the gather's props in its order: every one of them, or only those that hit the box.
        if (
          !TestPatrolSweep::IsUnit(*entity) &&
          (!kept.mHitsOnly || moho::COGRID_BoxHitsEntity(box, kept.mBounds, *entity))
        ) {
          ASSERT_LT(props, kept.mProps.size()) << "round " << round;
          ASSERT_EQ(kept.mProps[props].mEntity, entity) << "round " << round;
          ++props;
        }
        float weight = 1.0f;
        if (!sweep.Accepts(entity, weight)) {
          continue;
        }
        const float distance = sweep.WeightedDistanceSq(entity->mVarDat.mCurTransform.pos_, weight);
        if (!moho::COGRID_BoxHitsEntity(box, kept.mBounds, *entity)) {
          outsideDistance = std::min(outsideDistance, distance);
          continue;
        }
        if (expectedDistance > distance) {
          expectedDistance = distance;
          expected = entity;
          tied = false;
        } else if (expectedDistance == distance) {
          tied = tied || TestPatrolSweep::IsUnit(*entity) != TestPatrolSweep::IsUnit(*expected);
        }
      }
      ASSERT_EQ(props, kept.mProps.size()) << "round " << round;
      ASSERT_EQ(best, expected) << "round " << round;
      found += expected != nullptr ? 1 : 0;
      nearerOutside += expected != nullptr && outsideDistance < expectedDistance ? 1 : 0;
      if (tied) {
        ++(TestPatrolSweep::IsUnit(*expected) ? tiesUnitFirst : tiesPropFirst);
      }
    }
    // Every case the search treats on its own came up.
    EXPECT_GT(compared, rounds * 5 / 6);
    EXPECT_GT(found, rounds / 2);
    EXPECT_GT(nearerOutside, rounds / 12);
    EXPECT_GT(tiesUnitFirst, 10);
    EXPECT_GT(tiesPropFirst, rounds / 1200);
    if (expectHitsOnly) {
      EXPECT_GT(hitsOnly, rounds / 10);
      EXPECT_LT(hitsOnly, compared * 9 / 10);
      EXPECT_GT(becameHitsOnly, 0);
    } else {
      EXPECT_EQ(hitsOnly, 0);
    }
  }

  TEST(
    OccupationManagerGather,
    PatrolSearchPicksTheFullGathersFirstNearest
  )
  {
    CheckPatrolSearch(900, 6000, false);
  }

  TEST(
    OccupationManagerGather,
    PatrolSearchWithManyPropsPicksTheFullGathersFirstNearest
  )
  {
    CheckPatrolSearch(24000, 1200, true);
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
