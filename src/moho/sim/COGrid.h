// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/BitArray2D.h"
#include "scfa/core/containers/Rect2.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/collision/CColPrimitiveBase.h"
#include "moho/sim/CollisionShape.h"
#include "moho/sim/SFootprint.h"
#include "platform/PlatformDefines.h"
#include "moho/math/Sphere3.h"
#include "moho/math/Vector3.h"
#include "moho/math/AxisAlignedBox3.h"

namespace moho
{
  class Entity;
  class Unit;
  struct SOCellPos;
  class Sim;

  enum EEntityType : std::uint32_t
  {
    ENTITYTYPE_Unit = 0x0100,
    ENTITYTYPE_Prop = 0x0200,
    // `Projectile::Projectile` passes 0x400 to the Entity ctor and
    // `CAiAttackerImpl::TrackToTarget` gathers projectiles with 0x400; the
    // script-created `Entity(LuaObject, ...)` ctor registers 0x800.
    ENTITYTYPE_Projectile = 0x0400,
    ENTITYTYPE_Entity = 0x0800,
  };

  struct EntityLineCollision
  {
    Entity* entity;
    moho::math::Vector3f direction;
    moho::math::Vector3f position;
    float distanceFromLineStart;
  };

  /**
   * The 4x4-cell collision bucket grid every entity's `CollisionShape<Entity>`
   * links into.
   */
  /// Added in our engine implementation (`sim_ParallelTargetGather`): counts what could change which units a gather
  /// finds: a unit entering or leaving a grid cell, and an entity's position advancing. Sim thread only.
  extern std::uint64_t gUnitPlacesVersion;

  /// Added in our engine implementation (64-bit builds): a target search skips grid cells whose units all belong
  /// to its army's allies.
  extern bool sim_TargetSkipAllyCells;
  /// With sim_TargetSkipAllyCells, also gather in full and log a TARGETSKIP mismatch when the non-ally units differ.
  extern bool sim_TargetSkipAllyCellsCheck;

  struct BVIntSet;
  /// Added in our engine implementation (sim_TargetSkipAllyCells): the armies of `allies` below index 63 as one bit
  /// each, the mask a target gather skips with (bit 63, armies past 62 and units without an army, never skipped).
  [[nodiscard]] std::uint64_t COGRID_AllyArmyBits(const BVIntSet& allies) noexcept;

#if SCFA_ARCH_64BIT
  /// Added in our engine implementation (`sim_PatrolCandidates`): counts the prop changes stamped into
  /// `mPropBlockStamps`.
  extern std::uint32_t gPropPlaceSerial;
  /// Added in our engine implementation (`sim_PatrolCandidates`): moves when the buckets are relinked at once
  /// or a grid goes away.
  extern std::uint32_t gPropPlaceGeneration;
  extern bool sim_PatrolCandidates;
  extern bool sim_PatrolCandidatesCheck;

  /**
   * Added in our engine implementation (`sim_PatrolCandidates`): a prop in the cells of a patrol leg's search box. It
   * can't move or change its shape without a stamp of its blocks, so its position and box test are kept with it.
   */
  struct SPatrolProp
  {
    enum class EBoxTest : std::uint8_t
    {
      Open, // not tested yet
      Hit,
      Miss,
    };

    Entity* mEntity;
    moho::math::Vector3f mPosition;
    std::uint32_t mWalk;  // the walk position of its first cell in the walked rect
    std::uint32_t mBlock; // that cell's block, counted within the walked rect
    EBoxTest mBoxTest;
  };

  /// Added in our engine implementation (`sim_PatrolCandidates`): the props one patrol task keeps, in gather order.
  struct SPatrolProps
  {
    moho::math::Box3f mBox{};
    moho::math::AxisAlignedBox3f mBounds{};
    CollisionDBRect mRect{};
    const EntityOccupationManager* mGrid = nullptr;
    std::uint32_t mGeneration = 0u;
    std::uint32_t mSerial = 0u;
    int mStartX = 0;
    int mStartZ = 0;
    int mCountX = 0;
    int mCountZ = 0;
    bool mValid = false;
    bool mHitsOnly = false; // for this box: too many props to keep untested, so only those that hit it are kept
    std::vector<SPatrolProp> mProps;
  };

  /// Added in our engine implementation (`sim_PatrolCandidates`): `CollectEntitiesInBox`'s two tests of one candidate.
  [[nodiscard]] bool
  COGRID_BoxHitsEntity(const moho::math::Box3f& box, const moho::math::AxisAlignedBox3f& bounds, const Entity& entity);

  /**
   * Added in our engine implementation (`sim_PatrolCandidates`): where a row-by-row gather of `query` (with
   * `GatherUnmarkedInRect`'s clamps) takes `shape`: the walk position of the shape's first cell inside the walked rect.
   */
  [[nodiscard]] bool COGRID_FirstCellWalkIndex(
    const EntityOccupationManager& manager,
    const CollisionDBRect& query,
    const CollisionShapeBase& shape,
    std::uint32_t& walkIndex
  ) noexcept;
#endif

  struct EntityOccupationManager
  {
    std::int32_t mWidth;
    std::int32_t mHeight;
    std::int32_t mLastIndex;
    std::int32_t mGridWidthShift;
    EntityCollisionCellNode** mUnitBuckets;
    EntityCollisionCellNode** mPropBuckets;
    EntityCollisionCellNode** mEntityBuckets;
    EntityCollisionCellNode* mFreeNodeHead;
    std::int32_t mFreeNodeCount;
    fa::vector<EntityCollisionCellNode*> mAllBlocks;
#if SCFA_ARCH_64BIT
    /**
     * Added in our engine implementation, 64-bit builds only (x64 and Apple silicon): one bit per bucket for each
     * family (units, props, entities and projectiles, in `SelectBucketArray`'s order), set while the bucket holds a
     * node. Kept by every write of a bucket head, whatever `sim_GatherOccupiedCells` says, so the switch can change
     * at any tick. `GatherUnmarkedInRect` skips the cells whose bits are clear and visits the rest in the same order.
     */
    std::vector<std::uint64_t> mOccupiedBits[3];

    /** The family slot of `mOccupiedBits` for `bucketHeads`, one of the three bucket arrays. */
    [[nodiscard]] int OccupiedFamily(const EntityCollisionCellNode* const* bucketHeads) const noexcept;

    /** Sets every bit from the bucket heads as they are now (a keyframe load relinks every bucket at once). */
    void RebuildOccupiedBits();

    /**
     * Added in our engine implementation, 64-bit builds only (`sim_TargetSkipAllyCells`): for each cell, one bit per
     * army with a node in the cell's unit bucket (bit `army index`, or bit 63 for an index past 62 and for a unit
     * without an army). Kept by every link and unlink of a unit node, whatever the switch says. A gather for units that
     * leaves out some armies' units skips the cells holding nothing else.
     */
    std::vector<std::uint64_t> mUnitArmyBits;

    /** The army bit of the unit that owns `shape` (see `mUnitArmyBits`). */
    [[nodiscard]] static std::uint64_t UnitArmyBit(const CollisionShapeBase* shape) noexcept;

    /** `mUnitArmyBits` from the unit buckets as they are now. */
    void RebuildUnitArmyBits();

    /**
     * Added in our engine implementation, 64-bit (`sim_PatrolCandidates`): for each block of 8 x 8 cells, the
     * `gPropPlaceSerial` value of the last prop node linked or unlinked there, or of a prop whose collision shape
     * changed while it kept its cells. Empty (and not kept) until a patrol search keeps candidates.
     */
    std::vector<std::uint32_t> mPropBlockStamps;
    void EnsurePropBlockStamps();
    void StampPropCell(int bucketIndex) noexcept;

    /**
     * Added in our engine implementation (`sim_PatrolCandidates`): brings `kept` up to date for its walked rect, from
     * the blocks stamped since, or whole when it isn't valid. False when a prop's cells wrap at the grid's edge.
     */
    [[nodiscard]] bool UpdatePatrolProps(SPatrolProps& kept) const;

    /**
     * Added in our engine implementation (`sim_PatrolCandidates`): `kept` as the props in the cells of `box` now. False
     * when only the full gather can answer. Sim thread only.
     */
    [[nodiscard]] bool KeepPatrolProps(SPatrolProps& kept, const moho::math::Box3f& box);
#endif

    /**
     * Quantizes world dimensions to 4x4 collision buckets and allocates/zeros
     * unit/prop/entity bucket arrays.
     */
    EntityOccupationManager(std::uint32_t width, std::uint32_t height);

    /**
     * Releases bucket arrays/chunk blocks and resets manager-owned vector lanes.
     */
    ~EntityOccupationManager();

    /**
     * Adds 0x2000-node chunks (0x10000 bytes) to the free list until at least
     * `requiredFreeNodes` are free, recording each chunk in the block vector.
     */
    void EnsureSize(int requiredFreeNodes);

    /**
     * Pops a free node, owns it to `shape` and pushes it onto bucket `bucketIndex` of the shape's family; shapes with
     * no family bits are skipped.
     */
    void AddColShapeAt(CollisionShapeBase* shape, int bucketIndex);

    /**
     * Added in our engine implementation (replay keyframes): every entity's rect and each bucket's list, as entity ids.
     * A bucket is a list in the order its entities last entered it, and area queries report them in that order.
     */
    void SaveBucketOrder(scfa::WriteArchive* archive, const class EntityDB& entities) const;
    void LoadBucketOrder(scfa::ReadArchive* archive, const class EntityDB& entities);

    /**
     * Finds `shape`'s node in bucket `bucketIndex`, unlinks it and returns it
     * to the free list.
     */
    void RemoveColShapeAt(int bucketIndex, CollisionShapeBase* shape);

    /**
     * Gathers unmarked collision-span owners from selected bucket classes in `rect`, marks while collecting, then
     * clears marks before returning. Takes the inline-backed head so callers may size the inline window.
     */
    int GatherUnmarkedUnitsInRect(
      scfa::core::FastVectorInline<CollisionShapeBase*>& outSpans,
      const CollisionDBRect& rect,
      EEntityType flags,
      std::uint64_t skipArmies = 0u
    );

    /**
     * Calls `GatherUnmarkedUnitsInRect`, then maps each shape to its owning
     * `Entity` (`CollisionShape<Entity>::OwnerOf`).
     */
    int GatherUnmarkedEntities(
      scfa::core::FastVectorInline<Entity*>& outEntities,
      const CollisionDBRect& rect,
      EEntityType flags,
      std::uint64_t skipArmies = 0u
    );
  };

  class COGrid
  {
  public:
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<COGrid>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive);

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<COGrid>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    inline static scfa::RType* sType = nullptr;

    /**
     * Binds owner sim and initializes occupation managers/bitmaps from map
     * heightfield dimensions.
     */
    explicit COGrid(Sim* sim);

    Sim* sim;
    EntityOccupationManager mEntityOccupationManager;
    scfa::BitArray2D terrainOccupation;
    scfa::BitArray2D waterOccupation;
    scfa::BitArray2D mOccupation;

    /**
     * Releases the three occupancy bit-arrays and the embedded occupation
     * manager in reverse construction order.
     */
    ~COGrid();

    /**
     * Marks `mOccupation` bits set for the provided grid-space rectangle.
     */
    void OccupyRect(const scfa::Rect2i& rect);

    /**
     * Clears `mOccupation` bits over `rect`; `OccupyRect`'s counterpart.
     */
    void VacateRect(const scfa::Rect2i& rect);

    /**
     * True when any `mOccupation` bit inside `rect` is set (`GetRectOr` with out-of-range cells counted as occupied).
     * Inlined into `Unit::CanReserveOgridRect`.
     */
    [[nodiscard]] bool IsRectOccupied(const scfa::Rect2i& rect) const;

    /**
     * Marks the requested bits set in the terrain and/or water occupancy bitmaps over `rect`, then dirties the owning
     * sim's path cluster cache.
     */
    void ExecuteOccupy(EOccupancyCaps caps, const scfa::Rect2i& rect);

    /**
     * Mirror of `ExecuteOccupy`: clears the same occupancy bits and dirties the sim path cluster cache so the
     * newly-freed cells re-enter pathing consideration.
     */
    void ReleaseOccupy(EOccupancyCaps caps, const scfa::Rect2i& rect);

    /**
     * `ExecuteOccupy` over the footprint's cells at `origin`, with the footprint's own occupancy caps: rect (origin.x,
     * origin.z, origin.x + mSizeX, origin.z + mSizeZ).
     */
    void ExecuteOccupy(const SOCellPos& origin, const SFootprint& footprint);

    /**
     * `ReleaseOccupy` over the same footprint rectangle. Inlined into `~Prop`
     * and `Unit::ReleaseOccupyGround`; no out-of-line callers.
     */
    void ReleaseOccupy(const SOCellPos& origin, const SFootprint& footprint);

    /**
     * Walks occupation buckets along one world-space segment, gathers unique entity owners for visited collision spans,
     * and appends per-entity line-hit payloads for primitives whose `CollideLine` test succeeds.
     */
    void GetEntityCollisionsInLine(
      scfa::core::FastVectorN<EntityLineCollision, 10>& outCollisions,
      const moho::math::Vector3f& lineStart,
      const moho::math::Vector3f& lineEnd
    );

    /** Quantizes `bounds` to collision cells and gathers the unmarked entities of `flags` in them. */
    int GatherUnmarkedEntities(
      const moho::math::AxisAlignedBox3f& bounds,
      EEntityType flags,
      scfa::core::FastVectorInline<Entity*>& outEntities
    );

    /**
     * Gathers unmarked entities matching `flags` within the query box's axis-aligned cell span, then appends
     * box-collision hits into `outCollisions`.
     */
    void CollectEntitiesInBox(
      scfa::core::FastVectorN<CollisionResult, 10>& outCollisions,
      EEntityType flags,
      const moho::math::Box3f& box
    );

#if SCFA_ARCH_64BIT
    /**
     * Added in our engine implementation (`sim_PatrolCandidates`): the props in the cells of `box` that `owner` (a
     * patrol task) keeps, brought up to date; null when only the full gather can answer.
     */
    [[nodiscard]] SPatrolProps* KeepPatrolProps(const moho::math::Box3f& box, const void* owner);
    static void ReleasePatrolProps(const void* owner) noexcept;

    /**
     * Added in our engine implementation (`sim_PatrolCandidatesCheck`): compares `kept` with a full gather's hits,
     * notes whether both gave the same answer, and logs each difference.
     */
    static void CheckPatrolProps(
      const SPatrolProps& kept,
      const scfa::core::FastVectorN<CollisionResult, 10>& fullHits,
      bool sameAnswer
    );
#endif

    /**
     * Gathers unmarked entities in one sphere AABB lane, then appends per-entity sphere collision results. For larger
     * spheres, first applies a cheap containment pre-check against each entity cached collision bounds.
     */
    void ForAllEntitiesIterator(
      scfa::core::FastVectorInline<CollisionResult>& outCollisions,
      EEntityType flags,
      const moho::math::Sphere3f& sphere
    );

    /**
     * Tests whether `unit`'s footprint placed at `cellPos` on this occupation grid collides with a nearby mobile unit
     * that is not an ignorable "source" unit (per `func_IsSourceUnit(mode, ...)`).
     */
    [[nodiscard]] static bool UnitIsBlocked(const SOCellPos& cellPos, COGrid& grid, Unit* unit, int mode);
  };

  /**
   * Quantizes a world-space `scfa::Rect2f` into a 16-bit-per-axis `CollisionDBRect` (one collision cell = 4 world
   * units), clamping the start corner into `[0, 0xFFFF]` and clamping width/height to at least 1.
   */
  CollisionDBRect* func_Rect2fToInt16(CollisionDBRect* out, const scfa::Rect2f& rect);

  /**
   * Quantizes a world-space axis-aligned box's X/Z footprint into a 16-bit cell-space `CollisionDBRect` (one collision
   * cell = 4 world units).
   */
  CollisionDBRect* func_AABoxToRect(CollisionDBRect* out, const moho::math::AxisAlignedBox3f& box);

  /**
   * Returns `true` when `rect` overlaps any live non-mobile unit's skirt
   * rectangle.
   */
  [[nodiscard]] bool COGrid_RectHasBlockingUnit(const scfa::Rect2f& rect, COGrid& grid);

  /**
   * Gathers every entity of the requested `type` whose horizontal (XZ) distance from `center` is within `radius`,
   * appending one `CollisionResult` (`sourceEntity` set) per hit into `outResults`.
   */
  void EntitiesAroundPoint(
    scfa::core::FastVectorN<CollisionResult, 10>& outResults,
    float radius,
    COGrid& grid,
    EEntityType type,
    const moho::math::Vector3f& center,
    std::uint64_t skipArmies =
      0u // Added in our engine implementation (sim_TargetSkipAllyCells): armies whose units the caller drops
  );

  /**
   * Coarse AABB spatial query: gathers unmarked unit entities whose cached collision AABB overlaps `box` and appends
   * one CollisionResult (sourceEntity = entity) per hit into `into`.
   */
  void GatherUnmarkedUnitsInBox(
    COGrid& grid,
    const moho::math::AxisAlignedBox3f& box,
    scfa::core::FastVectorInline<CollisionResult>& into
  );

  /**
   * Sweeps `unit`'s footprint along the segment `fromCenter`..`toCenter` as an oriented box and reports whether any
   * nearby mobile unit of a different formation layer, that is not an ignorable source unit, lies inside it.
   */
  [[nodiscard]] bool SweptPathBlockedByUnit(
    COGrid& grid,
    Unit* unit,
    const moho::math::Vector3f& fromCenter,
    const moho::math::Vector3f& toCenter,
    int mode
  );

  /**
   * Tests whether `unit` can occupy the cell transition `fromCell`->`toCell`: same-cell defers to
   * COGrid::UnitIsBlocked, otherwise sweeps the footprint between the two cell centres.
   */
  [[nodiscard]] bool
  PathTransitionBlocked(const SOCellPos& toCell, const SOCellPos& fromCell, COGrid& grid, Unit* unit, int mode);

  class COGridTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflected RTTI ownership for `COGrid`.
     */
    COGridTypeInfo();

    ~COGridTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Materializes startup `COGridTypeInfo` storage and installs process-exit cleanup.
   */
  void register_COGridTypeInfo();
} // namespace moho
