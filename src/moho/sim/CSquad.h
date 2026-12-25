// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/entity/EntityCategoryReflection.h"
#include "moho/entity/Entity.h"
#include "moho/sim/ESquadClass.h"
#include "moho/math/Vector3.h"

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
} // namespace scfa

namespace moho
{
  class Sim;
  class CPlatoon;

  /**
   * `CSquad` runtime object.
   *
   * Address context (allocator/ctor lanes):
   * - — heap allocates the squad object on a parent platoon.
   * - — initializes the unit storage lane, copies in the squad-class tag and
   *   optional name, and intrusively links the unit-set onto the sim's
   *   entity-DB list.
   * - — releases dynamic unit storage, destroys category list, unlinks from
   *   the entity-DB list.
   *
   * Each squad owns one `EntitySetTemplate<Unit>` (its intrusive ring-list
   * head and the inline 4-entity buffer) and a category
   * vector. Squads belong to a `CPlatoon` and are stored in the platoon's
   * `mSquadList` fastvector.
   */
  class CSquad
  {
  public:
    static scfa::RType* sType;

    /**
     * Default construction for the serializer: null sim, unassigned class, empty unit set (self-linked ring, inline
     * storage), empty name and category vector.
     */
    CSquad();

    /**
     * Initializes the unit storage lane to its inline state, captures the squad-class tag, copies the optional name
     * into `mName`, and links the intrusive unit-set node into the sim's entity-DB list at the third (per-squad) slot.
     */
    CSquad(ESquadClass squadClass, Sim* sim, const char* name);

    /**
     * Releases any heap-backed unit storage, destroys the per-category filter vector, restores `mName` to the empty SSO
     * state, and unlinks the unit-set node from its intrusive ring.
     */
    ~CSquad();

    /**
     * Heap-allocates one squad on the supplied parent platoon, runs the squad constructor, and pushes the new
     * squad pointer onto the platoon's `mSquadList` fastvector (growing it if needed).
     */
    [[nodiscard]] static CSquad* AllocateOnPlatoon(CPlatoon* parentPlatoon, ESquadClass squadClass, const char* name);

    /**
     * Returns a copy of `mUnits` in the caller's return slot. The platoon's order functions take one before commanding
     * a squad; `CPlatoon::GetPlatoonUnits` takes one per squad.
     */
    [[nodiscard]] EntitySetTemplate<Unit> GetUnitSet() const
    {
      return mUnits;
    }

    /**
     * Returns whether `unit` is one of this squad's units, by a linear scan
     * (`p ? p - 8: 0` per entry).
     */
    [[nodiscard]] bool HasUnit(const Unit* unit) const;

    /**
     * Erases the first entry that is `unit`, closing the gap with `memmove`.
     */
    void RemoveUnit(Unit* unit);

    /**
     * `RemoveUnit` for every unit in `units`.
     */
    void RemoveUnits(const EntitySetTemplate<Unit>& units);

    /**
     * Counts live squad units whose blueprint id matches `blueprintId`
     * case-insensitively.
     */
    [[nodiscard]] int CountUnitsWithBP(const char* blueprintId) const;

    /**
     * Counts live squad units whose blueprint category bit belongs to
     * `categorySet`.
     */
    [[nodiscard]] int CountUnitsInCategory(const EntityCategorySet* categorySet) const;

    /**
     * Scans live squad units and returns true as soon as any unit attacker can pick the supplied target entity. Empty
     * slots, dead units, and units without attackers are skipped.
     */
    [[nodiscard]] bool CanAttackTarget(Unit* target);

    /**
     * Returns true when any live unit in this squad is in `state`.
     */
    [[nodiscard]] bool HasUnitWithState(EUnitState state) const;

    /**
     * Returns true unless some live unit has a command at the head of its
     * queue. The IDB name reads the result backwards.
     */
    [[nodiscard]] bool IsIdle() const;

    /**
     * Clears every live unit's command queue (no null test on the queue) and
     * stops its attacker, when it has one.
     */
    void Stop();

    /**
     * Fills `outTable` with this squad's member units as a Lua array, in
     * storage order. Returns `outTable`.
     */
    LuaPlus::LuaObject* GetUnits(LuaPlus::LuaObject* outTable, LuaPlus::LuaState* state) const;

    /**
     * Walks this squad's unit list and appends every live (not dead, not destroying, not under-construction) unit whose
     * blueprint id matches `blueprintId` (case-insensitive) into `outUnits`.
     */
    void AppendUnitsWithBP(const char* blueprintId, int maxCount, EntitySetTemplate<Unit>& outUnits);

    /**
     * Walks this squad's unit list and appends every live (not dead, not destroying, not under-construction) unit whose
     * blueprint category bit is present in `categorySet`, stopping once `maxCount` matches are added.
     */
    void AppendUnitsInCategory(const EntityCategorySet* categorySet, int maxCount, EntitySetTemplate<Unit>& outUnits);

    /**
     * Tests whether every live squad unit can fit its footprint at `position`
     * against terrain occupancy using per-motion-type layer checks.
     */
    [[nodiscard]] bool FitsAt(const moho::math::Vector3f& position) const;

    /**
     * Zeros the output vector, accumulates every unit position in this squad, and returns the averaged center pointer.
     * Empty squads return the zero vector immediately.
     */
    [[nodiscard]] moho::math::Vector3f* GetCenter(moho::math::Vector3f* outPos) const;

    void SetPrioritizedTargetList(const fa::vector<EntityCategorySet>& categories);

    /**
     * Builds a new `CSquad` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads `mSim`, `mUnits`, `mSquadClass`, `mName`, then `mCats` in binary
     * archive order.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves `mSim`, `mUnits`, `mSquadClass`, `mName`, then `mCats` in binary
     * archive order.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    Sim* mSim;
    EntitySetTemplate<Unit> mUnits;
    ESquadClass mSquadClass;
    fa::string mName;
    fa::vector<EntityCategorySet> mCats;
  };
} // namespace moho
