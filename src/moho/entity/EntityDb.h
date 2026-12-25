// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Map.h"
#include "legacy/containers/Tree.h"
#include "legacy/containers/Vector.h"
#include "moho/containers/TDatList.h"
#include "moho/sim/IdPool.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Entity;
  class EntitySetBase;
  template <class T>
  class EntitySetTemplate;
  struct BVIntSetAddResult;
  class Prop;
  class CArmyImpl;
  class Sim;
  class Unit;
  struct CEntityDbBoundedPropQueueNode;

  struct CEntityDbAllUnitsNode : fa::Tree<CEntityDbAllUnitsNode>
  {
    std::uint32_t key;
    void* unitListNode; // points to intrusive unit list node
    std::uint8_t color;
    std::uint8_t isNil;
  };

  /**
   * Binary layout of
   * `scfa::PriorityQueue<moho::SPropPriorityInfo, moho::WeakPtr<moho::Prop>>` as
   * used by `EntityDB::mBoundedProps`: a min-heap of
   * `CEntityDbBoundedPropQueueNode` ordered by `(mPriority, mBoundedTick)`,
   * plus a stable-id -> heap-index map (`handleSlots`, doubling as a free list
   * via `lastHandle`) that lets a `Handle` returned by `Insert` keep resolving
   * to the right node across heap reorders.
   */
  struct CEntityDbBoundedPropQueue
  {
    fa::vector<CEntityDbBoundedPropQueueNode> heap;
    fa::vector<std::int32_t> handleSlots;
    std::int32_t lastHandle = -1;

    CEntityDbBoundedPropQueue() noexcept = default;

    ~CEntityDbBoundedPropQueue() = default;

    /**
     * Inserts one (priority, boundedTick, prop) entry into the bounded reclaim-priority queue: acquires a handle id,
     * links a temporary weak pointer to `prop` at the head of its owner observer chain.
     */
    [[nodiscard]] std::int32_t Insert(std::int32_t priority, std::int32_t boundedTick, Prop* prop) noexcept;

    /**
     * Removes the queue node at `index`: swaps it with the tail node (unless already the tail) and sifts the moved node
     * back down to restore the heap invariant, releases the removed node's handle id back to the free-handle list.
     */
    void PopAt(std::int32_t index) noexcept;

  private:
    /**
     * Acquires one handle slot from the free-list lane when available; otherwise appends one new handle slot via
     * `handleSlots.push_back` and returns its index. See definition for full evidence.
     */
    [[nodiscard]] std::int32_t AcquireHandle(std::int32_t payload) noexcept;

    /**
     * Sifts one priority-queue entry up toward the root using
     * `(priority, boundedTick)` ordering. See definition for full evidence.
     */
    [[nodiscard]] std::int32_t SiftUp(std::int32_t index) noexcept;

    /**
     * Sifts the node at `index` down toward the leaves using `(priority, boundedTick)` ordering -- at each level, swaps
     * with whichever child sorts lower -- until the heap invariant is restored or a leaf is reached.
     */
    void SiftDown(std::int32_t index, std::int32_t count) noexcept;

    /**
     * Exchanges two heap slots (owner-chain relink + position-map rewrite
     * for both). See definition for full evidence.
     */
    void Swap(std::int32_t lhs, std::int32_t rhs) noexcept;
  };

  /**
   * Iterator payload used by all-army unit scans against `EntityDB::mAllUnits`.
   */
  class CUnitIterAllArmies
  {
  public:
    /**
     * Initializes one all-armies iterator lane for a specific army source id
     * by taking `[source, source + 1)` bounds inside `EntityDB::mAllUnits`.
     */
    explicit CUnitIterAllArmies(CArmyImpl* army);

    /**
     * Initializes one all-armies unit iterator from `sim->mEntityDB` by capturing the leftmost all-units tree node,
     * iterator end sentinel, and current decoded unit payload.
     */
    explicit CUnitIterAllArmies(Sim* sim);

    /**
     * Advances to the next all-units tree node and refreshes `mCur`.
     */
    void Next() noexcept;

  public:
    CEntityDbAllUnitsNode* mItr;
    CEntityDbAllUnitsNode* mEnd;
    Unit* mCur;
  };

  extern bool sim_EntityFlatLists;

  /**
   * Added in our engine implementation (`sim_EntityFlatLists`): the entries of one id family of
   * `EntityDB::mAllUnits` in id order, so a walk reads consecutive memory instead of a tree node per entity.
   * EntityDB keeps it equal to the tree.
   */
  class CEntityFlatList
  {
  public:
    void Insert(std::uint32_t id, Entity* entity);
    void Assign(std::uint32_t id, Entity* entity);
    void Erase(std::uint32_t id);

    /**
     * Calls `visit(entity)` for each entry in id order until it returns false. Entries the visits add behind the
     * current one are visited too, as a walk of the tree does.
     */
    template <class TVisit>
    void Walk(
      TVisit&& visit
    ) const
    {
      std::size_t i = 0u;
      while (i < mEntries.size()) {
        const std::uint32_t id = mEntries[i].mId;
        const std::uint32_t version = mVersion;
        if (!visit(mEntries[i].mEntity)) {
          return;
        }
        i = version == mVersion ? i + 1u : PlaceAfter(id);
      }
    }

    /**
     * Walk, and before each visit hands `peekFar` and `peekNear` the entities `farAhead` and `nearAhead` places
     * further on (listed ones: an erase takes an entity out of the list at once).
     */
    template <class TVisit, class TPeekFar, class TPeekNear>
    void WalkPeek(
      const std::size_t farAhead,
      const std::size_t nearAhead,
      TVisit&& visit,
      TPeekFar&& peekFar,
      TPeekNear&& peekNear
    ) const
    {
      std::size_t i = 0u;
      while (i < mEntries.size()) {
        if (i + farAhead < mEntries.size()) {
          peekFar(mEntries[i + farAhead].mEntity);
        }
        if (i + nearAhead < mEntries.size()) {
          peekNear(mEntries[i + nearAhead].mEntity);
        }
        const std::uint32_t id = mEntries[i].mId;
        const std::uint32_t version = mVersion;
        if (!visit(mEntries[i].mEntity)) {
          return;
        }
        i = version == mVersion ? i + 1u : PlaceAfter(id);
      }
    }

    /// The entity with id `id`, or null; reads only, so sim workers may call it while nothing inserts or erases.
    [[nodiscard]] Entity* Find(std::uint32_t id) const;

    /// Appends the entries behind id `id`, in id order.
    void CollectAfter(
      const std::uint32_t id,
      std::vector<std::pair<std::uint32_t, Entity*>>& out
    ) const
    {
      for (std::size_t i = PlaceAfter(id); i < mEntries.size(); ++i) {
        out.emplace_back(mEntries[i].mId, mEntries[i].mEntity);
      }
    }

  private:
    struct SEntry
    {
      std::uint32_t mId;
      Entity* mEntity;
    };

    [[nodiscard]] std::size_t PlaceOf(std::uint32_t id) const;
    [[nodiscard]] std::size_t PlaceAfter(std::uint32_t id) const;

    std::vector<SEntry> mEntries;
    std::uint32_t mVersion = 0u; // counts inserts and erases
  };

#if SCFA_ARCH_64BIT
  extern bool sim_SubsetUnitCap;

  /**
   * Added in our engine implementation (sim_SubsetUnitCap, 64-bit): per army, the entries of its unit id range in id
   * order, each with the unit's cap cost and whether it counts (not UNITSTATE_NoCost), so the army's unit-cap total
   * (CArmyImpl::GetArmyUnitCostTotal, walked by every army every tick) is the same sum in the same order without
   * reading every unit. A unit is read once, when first summed after it is stored or its NoCost state is written
   * (`NoteCostState`). Kept whether or not the switch is on, so turning it on finds it current.
   */
  class CUnitCapLists
  {
  public:
    void Insert(std::uint32_t id, Entity* entity);
    void Assign(std::uint32_t id, Entity* entity);
    void Erase(std::uint32_t id);
    /// The unit's UNITSTATE_NoCost bit may have changed: it is read again at the next sum.
    void NoteCostState(std::uint32_t id) noexcept;

    /**
     * Defined beside the walk (CArmyImpl.cpp).
     */
    [[nodiscard]] float Total(std::uint32_t armyIndex);

  private:
    struct SEntry
    {
      std::uint32_t mId;
      std::uint8_t mState; // 0 not read since stored or written, 1 counts, 2 NoCost
      float mCost;
      Entity* mEntity;
    };
    struct SArmy
    {
      std::vector<SEntry> mEntries;
      float mTotal = 0.0f;
      bool mDirty = true;
    };

    [[nodiscard]] SArmy* ArmyOf(std::uint32_t id) noexcept;
    [[nodiscard]] static std::size_t PlaceOf(const SArmy& army, std::uint32_t id) noexcept;

    std::vector<SArmy> mArmies; // by the id's army bits
  };
#endif

  class EntityDB
  {
  public:
    /// The flat list of the units.
    [[nodiscard]] const CEntityFlatList* FlatUnits() const noexcept
    {
      return sim_EntityFlatLists ? &mFlatUnits : nullptr;
    }

    /// The flat list of the recon blips, likewise.
    [[nodiscard]] const CEntityFlatList* FlatBlips() const noexcept
    {
      return sim_EntityFlatLists ? &mFlatBlips : nullptr;
    }

    /// Stores the entity an id was reserved for: `mAllUnits.find(id)->second = entity`.
    void StoreEntity(std::uint32_t id, Entity* entity);

    // Reflection RTTI cache slot -- confirmed against the real
    // `EntityDBSerializer::Init()` body, which reads/writes
    // `moho::EntityDB::sType` directly (not a local/file-static cache).
    inline static scfa::RType* sType = nullptr;

    /**
     * Constructs all tree/list sentinel lanes and clears bounded-prop queue
     * ranges for a fresh EntityDB instance.
     */
    EntityDB();

    /**
     * Tears down bounded-prop/entity-list/id-pool/all-units lanes and clears
     * DB-owned runtime tracking maps.
     */
    ~EntityDB();

    /**
     * Compacts registered entity-set payloads to remove destroy-dispatched entities, destroys every tracked entity, and
     * advances the DB id-pool lanes.
     */
    void Purge();

    /**
     * Inserts one Prop into the bounded reclaim-priority queue and evicts head
     * entries while queue occupancy is at least 1000.
     */
    [[nodiscard]] std::int32_t AddBoundedProp(Prop* prop);

    /**
     * Removes one bounded-prop queue lane by handle when the handle resolves
     * to a live entry.
     */
    void RemoveBoundedProp(std::int32_t handle);

    /**
     * Reserves a new entity id in the requested packed-id family/source key
     * (`[31..28]=family`, `[27..20]=source`).
     */
    [[nodiscard]] std::uint32_t DoReserveId(std::uint32_t requestedFamilySourceBits);

    /**
     * Releases one packed entity id, updates entity-count stats, removes matching runtime entity tracking entries, and
     * queues the serial lane for reuse in this family/source id pool.
     */
    [[nodiscard]] BVIntSetAddResult ReleaseId(std::uint32_t releasedId);

    /**
     * Returns the lower-bound tree iterator node for `sourceIndex << 20`.
     */
    [[nodiscard]] CEntityDbAllUnitsNode* AllUnitsEnd(std::uint32_t sourceIndex) const;

    /**
     * Returns the lower-bound tree iterator node for the first non-unit family key
     * (`EEntityIdSentinel::FirstNonUnitFamily`).
     */
    [[nodiscard]] CEntityDbAllUnitsNode* AllUnitsEnd() const;

    /**
     * Advances one all-units tree iterator node to its in-order successor.
     */
    [[nodiscard]]
    static CEntityDbAllUnitsNode* NextAllUnitsNode(CEntityDbAllUnitsNode* node) noexcept;

    /**
     * Converts one all-units tree node payload into the owning `Unit*`.
     */
    [[nodiscard]]
    static Unit* UnitFromAllUnitsNode(const CEntityDbAllUnitsNode* node) noexcept;

    /**
     * The `mAllUnits` header sentinel, typed as the node view the family-boundary iterators walk. Never null: the map
     * allocates its head in its constructor.
     */
    [[nodiscard]] CEntityDbAllUnitsNode* AllUnitsHead() const noexcept;

    /**
     * Looks one entity id up in the all-units tree and returns the entity
     * stored in that node.
     */
    [[nodiscard]] Entity* FindEntityById(std::uint32_t entityId) const noexcept;

    /**
     * Registers one intrusive entity-set node in the DB-owned set registry.
     */
    void RegisterEntitySet(EntitySetTemplate<Unit>& set) noexcept;

    /**
     * Registers one `EntitySetBase` intrusive node in the DB-owned set registry.
     */
    void RegisterEntitySet(EntitySetBase& set) noexcept;

    /**
     * Loads EntityDB-owned entity/id-pool/set payload lanes from a read archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves EntityDB-owned entity/id-pool/set payload lanes into a write archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive);

    /**
     * Reads the entity-id + owned-entity pointer stream until sentinel id `0xF0000000`.
     */
    void SerEntities(scfa::ReadArchive* archive);

    /**
     * Writes the entity-id + owned-entity pointer stream and appends sentinel id
     * `0xF0000000`.
     */
    void SerEntities(scfa::WriteArchive* archive);

    /**
     * Reads unowned `EntitySetBase` pointers and links them into the registered
     * intrusive set list.
     */
    void SerSets(scfa::ReadArchive* archive);

    /**
     * Writes registered intrusive `EntitySetBase` pointers as an unowned pointer
     * stream terminated by `nullptr`.
     */
    void SerSets(scfa::WriteArchive* archive);

  public:
    // `std::map<moho::EntId, moho::Entity*>`. The node layout is the
    // `CEntityDbAllUnitsNode` view below (`AllUnitsHead()` hands it out for the
    // family-boundary iterators).
    fa::map<std::uint32_t, Entity*> mAllUnits;
    // `std::map<unsigned int, moho::IdPool>`. Confirmed against
    // `scfa/core/containers/ArchiveSerialization.cpp` and `EntityDb.cpp`'s own
    // reflection typing, both of which read this field through
    // `typeid(std::map<unsigned int, moho::IdPool>)`.
    fa::map<std::uint32_t, IdPool> mIdPoolTree;
    // Every live entity set (`EntitySetBase` and each `EntitySetTemplate<T>`),
    // for `Purge` to drop destroyed entities from and `SerSets` to save.
    TDatList<EntitySetBase, void> mRegisteredEntitySets;
    // `std::list<moho::Entity*>` (`moho::EntityDB::mEntList`): the entities
    // waiting for `Purge` to destroy them. `Entity::OnDestroy` appends with
    // `push_back`, `Purge` drains it, and `MemberSerialize` writes it whole.
    // Every live entity is in `mAllUnits`, not here.
    fa::list<Entity*> mEntList;
    CEntityDbBoundedPropQueue mBoundedProps;
    CEntityFlatList mFlatUnits;
    CEntityFlatList mFlatBlips;
#if SCFA_ARCH_64BIT
    CUnitCapLists mUnitCaps; // Added in our engine implementation (sim_SubsetUnitCap)
#endif

  private:
    /// The flat list `id` belongs in, null for the other families.
    [[nodiscard]] CEntityFlatList* FlatListOf(std::uint32_t id) noexcept;
  };

#if SCFA_ARCH_64BIT
  /// Added in our engine implementation (sim_SubsetUnitCap): a write to the unit's UNITSTATE_NoCost bit; its army's
  /// unit-cap total reads the unit again. Every writer of that bit on a sim unit calls it.
  void SIM_NoteUnitCostState(Entity* unit) noexcept;
#endif
} // namespace moho
