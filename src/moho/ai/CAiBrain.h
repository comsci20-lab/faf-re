// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Map.h"
#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"
#include "moho/ai/ECompareType.h"
#include "moho/ai/SPointVector.h"
#include "moho/entity/EntityCategoryLookupResolver.h"
#include "moho/lua/CScrLuaBinderFwd.h"
#include "moho/misc/InstanceCounter.h"
#include "moho/script/CScriptObject.h"
#include "moho/serialization/SBuildReserveInfo.h"
#include "moho/sim/ESquadClass.h"
#include "moho/math/Vector2.h"
#include "moho/math/Vector3.h"

struct lua_State;

namespace LuaPlus
{
  class LuaState;
}

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
} // namespace scfa

namespace moho
{
  class CArmyImpl;
  class CAiPersonality;
  class CPlatoon;
  class CScrLuaInitForm;
  class CTaskStage;
  class Entity;
  template <class T>
  class EntitySetTemplate;
  class Sim;
  class Unit;
  enum EAlliance : std::int32_t;

  // `SBuildResourceInfoLink` (`{SBuildResourceInfoLink** mOwnerSlot;
  // SBuildResourceInfoLink* mNext;}`) and `SBuildResourceInfo` (two of them)
  // used to stand here. The first is `moho::WeakPtr<T>` field for field -- the
  // same owner-link-slot/next-in-owner node, the same head-insert on
  // bind and chain-walk on unbind -- and the second is `SBuildReserveInfo`
  // (moho/serialization/SBuildReserveInfo.h), which is what this map already
  // stores: `{WeakPtr<Unit> mUnit, WeakPtr<CUnitCommand> mCom}`.
  // CAiBrain.cpp reinterpret_cast'ed between the two at every use, and one site
  // cast the "links" straight back to `WeakPtr<Unit>`/`WeakPtr<CUnitCommand>` to
  // call `Set()` on them.

  /**
   * `CAiBrain`'s outstanding build reservations, keyed by grid cell.
   *
   * - reflection registers it under exactly that name and `Init()` declares
   * the map's size. `fa::map` is that container, so the field is the container itself rather than a
   * hand-rolled node/header pair with the red-black mechanics duplicated
   * alongside the ones in `RbTree.h`.
   */
  using SBuildStructurePositionMap = fa::map<moho::math::Vector2i, SBuildReserveInfo>;

  // `SAiAttackVectorDebug` (`{moho::math::Vector3f mOrigin, mDirection}`) used
  // to stand here too. It is `moho::SPointVector` (moho/ai/SPointVector.h)
  // under a second name: the same two `Vector3<float>` lanes -- the reflected
  // type this brain registers for
  // `mAttackVectors` is literally named `"std::vector<moho::SPointVector>"`
  // (CAiBrain.cpp's `RVectorType_SPointVector` alias table), and the Lua getter
  // already rebuilt an `SPointVector` field by field from every element before
  // handing it to `SCR_ToLua<SPointVector>`.

  class CAiBrain : public CScriptObject, public InstanceCounter<CAiBrain>
  {
  public:
    CAiBrain();

    explicit CAiBrain(CArmyImpl* army);

    /**
     * Resolves this army's plan string (or `"None"`), then dispatches either
     * `OnCreateHuman` or `OnCreateAI` on the brain script object.
     */
    void Initialize();

    [[nodiscard]]
    scfa::RType* GetClass() const override;

    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Builds a new `CAiBrain` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads CAiBrain runtime lanes from archive storage, replacing owned
     * personality/task-stage pointers with freshly deserialized instances.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves CAiBrain runtime lanes to archive storage, preserving original
     * tracked-pointer ownership states for each pointer field.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    ~CAiBrain() override;

    /**
     * Resolves a unit blueprint id through active sim rules and tests whether
     * `builder` can construct that blueprint under current build restrictions.
     */
    static bool CanBuildUnit(const char* blueprintId, CAiBrain* brain, Unit* builder);

    /**
     * Resolves one buildable blueprint id and issues `UNITCOMMAND_BuildFactory`
     * commands for `builder` `count` times.
     */
    static bool BuildUnit(const char* blueprintId, CAiBrain* brain, Unit* builder, int count);

    /**
     * Draws AI debug grid lines and per-attack-vector direction markers.
     */
    static CAiBrain* DrawDebug(CAiBrain* brain);

    /**
     * Computes the average position of all live, non-destroying structures (`STRUCTURE - MOBILE` category) belonging to
     * this brain's army and writes the result into `outPosition`.
     */
    moho::math::Vector3f* CenterOfArmy(moho::math::Vector3f* outPosition);

    /**
     * Rebuilds debug attack-vector lanes from current enemy unit positions.
     */
    void ProcessAttackVectors();

    /**
     * Scans this brain's non-mobile factory units and appends currently
     * available entries to `outSet`, optionally filtering by XZ range.
     */
    EntitySetTemplate<Unit>* GetAvailableFactories(
      EntitySetTemplate<Unit>* outSet,
      const moho::math::Vector3f* referencePosition,
      float maxDistance
    );

    /**
     * Tests whether `structureBp` can legally be placed at `pos`: grid placement check + same-alliance rescue +
     * nearby-enemy-unit skirt overlap + outstanding build-reservation skirt overlap (erasing dead reservations along.
     */
    [[nodiscard]] bool CanBuildStructureAt(
      const moho::math::Vector3f& pos,
      RUnitBlueprint* structureBp,
      EAlliance alliance,
      int cellX,
      int cellZ
    );

    /**
     * Finds the squad of class `squadClass` in `platoon`, then scores every one of this brain's debug attack vectors by
     * projecting the vector's `origin + direction` candidate point.
     */
    SPointVector* PickBestAttackVector(
      SPointVector* outResult,
      CPlatoon* platoon,
      ESquadClass squadClass,
      EAlliance alliance,
      ECompareType compareType,
      const EntityCategorySet* category,
      const char* scoreScript,
      const char* scoreFunc
    );

  public:
    static scfa::RType* sType;

    CArmyImpl* mArmy;
    SBuildStructurePositionMap mBuildStructureMap;
    Sim* mSim;
    CTaskStage* mAiThreadStage;
    CTaskStage* mAttackerThreadStage;
    CTaskStage* mReservedThreadStage;
    CArmyImpl* mCurrentEnemy;
    CAiPersonality* mPersonality;
    fa::string mCurrentPlan;
    fa::vector<SPointVector> mAttackVectors;
    std::uint32_t mAttackVectorMeta6C; // unknown; written/used outside scope
    EntityCategorySet mBuildCategoryRange;
    std::uint32_t mTailWord;
  };

  /**
   * Allocates the next Lua metatable-factory object index for the CAiBrain startup lane.
   */
  int register_CScrLuaMetatableFactory_CAiBrain_Index();

  /**
   * Resets `outUnits`, gathers unit entities within `dist` of `position`, and appends those passing liveness /
   * destroy-queue / alliance / recon-visibility / category filters. Returns `outUnits`.
   */
  EntitySetTemplate<Unit>* CollectUnitsAroundPointFiltered(
    CAiBrain* brain,
    EntitySetTemplate<Unit>* outUnits,
    const EntityCategorySet* categorySet,
    const moho::math::Vector3f& position,
    float dist,
    EAlliance alliance
  );

  /**
   * Initializes `outTable` as a Lua array sized to `entities` and fills slots `1..N` with each entity's script object
   * lane in storage order. Shared by `CAiBrain:GetAvailableFactories()` and `CSquad::GetUnits`.
   */
  LuaPlus::LuaObject* FillLuaTableWithEntities(
    const EntitySetTemplate<Unit>& entities,
    LuaPlus::LuaObject* outTable,
    LuaPlus::LuaState* state
  );

  /**
   * Counting twin of `CollectUnitsAroundPointFiltered`: gathers unit entities within `dist` of `position` and returns
   * how many pass the liveness / destroy-queue / alliance / recon-visibility / category filters.
   */
  int CountUnitsAroundPointFiltered(
    CAiBrain* brain,
    const EntityCategorySet* categorySet,
    const moho::math::Vector3f& position,
    float dist,
    EAlliance alliance
  );
} // namespace moho

using CAiBrainIsOpponentAIRunning_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetArmyIndex_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetFactionIndex_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetCurrentPlan_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetPersonality_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetCurrentEnemy_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetCurrentEnemy_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetUnitBlueprint_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetArmyStat_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetArmyStat_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainAddArmyStat_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetGreaterOf_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetBlueprintStat_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetCurrentUnits_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetListOfUnits_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetArmyStatsTrigger_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainRemoveArmyStatsTrigger_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGiveResource_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGiveStorage_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainTakeResource_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetResourceSharing_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainFindUnit_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainFindUpgradeBP_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainFindUnitToUpgrade_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainDecideWhatToBuild_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetArmyStartPos_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainCreateUnitNearSpot_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainCreateResourceBuildingNearest_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainFindPlaceToBuild_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainCanBuildStructureAt_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainBuildStructure_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainNumCurrentlyBuilding_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetAvailableFactories_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainCanBuildPlatoon_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainBuildPlatoon_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainBuildUnit_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainIsAnyEngineerBuilding_LuaFuncDef = ::moho::CScrLuaBinder;

namespace moho
{
  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainIsOpponentAIRunningL`.
   */
  int cfunc_CAiBrainIsOpponentAIRunning(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:IsOpponentAIRunning()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainIsOpponentAIRunning_LuaFuncDef();

  /**
   * Returns whether opponent AI should run for one brain, honoring `/noai`
   * override and sim-convar state.
   */
  int cfunc_CAiBrainIsOpponentAIRunningL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetArmyIndexL`.
   */
  int cfunc_CAiBrainGetArmyIndex(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetArmyIndex()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetArmyIndex_LuaFuncDef();

  /**
   * Returns one-based army index for the brain's owning army.
   */
  int cfunc_CAiBrainGetArmyIndexL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetFactionIndexL`.
   */
  int cfunc_CAiBrainGetFactionIndex(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetFactionIndex()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetFactionIndex_LuaFuncDef();

  /**
   * Returns one-based faction index for the brain's owning army.
   */
  int cfunc_CAiBrainGetFactionIndexL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainSetCurrentPlanL`.
   */
  int cfunc_CAiBrainSetCurrentPlan(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetCurrentPlan(planName)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetCurrentPlan_LuaFuncDef();

  /**
   * Updates the brain current-plan string from Lua arg #2 when it is a string.
   */
  int cfunc_CAiBrainSetCurrentPlanL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetPersonalityL`.
   */
  int cfunc_CAiBrainGetPersonality(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetPersonality()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetPersonality_LuaFuncDef();

  /**
   * Returns personality Lua object for this brain, or `nil` when unavailable.
   */
  int cfunc_CAiBrainGetPersonalityL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainSetCurrentEnemyL`.
   */
  int cfunc_CAiBrainSetCurrentEnemy(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetCurrentEnemy(enemyBrain)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetCurrentEnemy_LuaFuncDef();

  /**
   * Stores enemy army pointer from Lua arg #2 brain (or clears it on nil/invalid).
   */
  int cfunc_CAiBrainSetCurrentEnemyL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetCurrentEnemyL`.
   */
  int cfunc_CAiBrainGetCurrentEnemy(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetCurrentEnemy()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetCurrentEnemy_LuaFuncDef();

  /**
   * Returns current enemy brain Lua object for this brain, or `nil` when none.
   */
  int cfunc_CAiBrainGetCurrentEnemyL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetUnitBlueprintL`.
   */
  int cfunc_CAiBrainGetUnitBlueprint(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetUnitBlueprint(bpName)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetUnitBlueprint_LuaFuncDef();

  /**
   * Resolves one unit blueprint id string for the given AI brain and returns
   * the corresponding Lua blueprint table/object, or `nil` when missing.
   */
  int cfunc_CAiBrainGetUnitBlueprintL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetArmyStatL`.
   */
  int cfunc_CAiBrainGetArmyStat(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetArmyStat(statName, defaultValue)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetArmyStat_LuaFuncDef();

  /**
   * Resolves one army stat by path and returns its Lua table representation.
   */
  int cfunc_CAiBrainGetArmyStatL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainSetArmyStatL`.
   */
  int cfunc_CAiBrainSetArmyStat(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetArmyStat(statName, value)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetArmyStat_LuaFuncDef();

  /**
   * Writes one army stat lane from Lua number input.
   */
  int cfunc_CAiBrainSetArmyStatL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainAddArmyStatL`.
   */
  int cfunc_CAiBrainAddArmyStat(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:AddArmyStat(statName, value)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainAddArmyStat_LuaFuncDef();

  /**
   * Adds one Lua numeric delta into one army stat lane.
   */
  int cfunc_CAiBrainAddArmyStatL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainSetGreaterOfL`.
   */
  int cfunc_CAiBrainSetGreaterOf(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetGreaterOf(statName, value)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetGreaterOf_LuaFuncDef();

  /**
   * Updates one army stat only when the incoming value is greater than the
   * stored stat lane.
   */
  int cfunc_CAiBrainSetGreaterOfL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetBlueprintStatL`.
   */
  int cfunc_CAiBrainGetBlueprintStat(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetBlueprintStat(statName, category)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetBlueprintStat_LuaFuncDef();

  /**
   * Returns one blueprint-filtered aggregate value for the selected stat path.
   */
  int cfunc_CAiBrainGetBlueprintStatL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetCurrentUnitsL`.
   */
  int cfunc_CAiBrainGetCurrentUnits(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetCurrentUnits(category)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetCurrentUnits_LuaFuncDef();

  /**
   * Returns the active-unit count for one category set, truncated to integer.
   */
  int cfunc_CAiBrainGetCurrentUnitsL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainSetArmyStatsTriggerL`.
   */
  int cfunc_CAiBrainSetArmyStatsTrigger(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetArmyStatsTrigger(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetArmyStatsTrigger_LuaFuncDef();

  /**
   * Adds one army-stat trigger condition with optional category filtering.
   */
  int cfunc_CAiBrainSetArmyStatsTriggerL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainRemoveArmyStatsTriggerL`.
   */
  int cfunc_CAiBrainRemoveArmyStatsTrigger(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:RemoveArmyStatsTrigger(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef();

  /**
   * Removes one named trigger from the owning army stats trigger list.
   */
  int cfunc_CAiBrainRemoveArmyStatsTriggerL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetListOfUnitsL`.
   */
  int cfunc_CAiBrainGetListOfUnits(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetListOfUnits(entityCategory, needToBeIdle, requireBuilt)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetListOfUnits_LuaFuncDef();

  /**
   * Builds and returns a Lua array of army units matching category + optional
   * idle/build filters.
   */
  int cfunc_CAiBrainGetListOfUnitsL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainSetResourceSharingL`.
   */
  int cfunc_CAiBrainSetResourceSharing(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetResourceSharing(bool)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetResourceSharing_LuaFuncDef();

  /**
   * Sets per-army economy resource-sharing enable flag from Lua arg #2.
   */
  int cfunc_CAiBrainSetResourceSharingL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetArmyStartPosL`.
   */
  int cfunc_CAiBrainGetArmyStartPos(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetArmyStartPos()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetArmyStartPos_LuaFuncDef();

  /**
   * Returns army start position as two Lua numbers: `x`, `y`.
   */
  int cfunc_CAiBrainGetArmyStartPosL(LuaPlus::LuaState* state);

  /**
   * Publishes the `brain:CreateUnitNearSpot(unitName, posX, posY)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainCreateUnitNearSpot_LuaFuncDef();

  /**
   * Publishes the `brain:CreateResourceBuildingNearest(structureName, posX, posY)` Lua binder.
   */
  void func_CAiBrainCreateResourceBuildingNearest_LuaFuncDef();

  /**
   * Publishes the `brain:FindPlaceToBuild(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainFindPlaceToBuild_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetAttackVectorsL`.
   */
  int cfunc_CAiBrainGetAttackVectors(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetAttackVectors()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetAttackVectors_LuaFuncDef();

  /**
   * Returns the brain's current attack vectors as a Lua table of
   * `SPointVector` objects, or `nil` when none are available.
   */
  int cfunc_CAiBrainGetAttackVectorsL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetEconomyStored()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetEconomyStored_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetEconomyStoredL`.
   */
  int cfunc_CAiBrainGetEconomyStored(lua_State* luaContext);

  /**
   * Returns stored economy amount for one requested resource lane.
   */
  int cfunc_CAiBrainGetEconomyStoredL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetEconomyIncome()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetEconomyIncome_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetEconomyIncomeL`.
   */
  int cfunc_CAiBrainGetEconomyIncome(lua_State* luaContext);

  /**
   * Returns economy income amount for one requested resource lane.
   */
  int cfunc_CAiBrainGetEconomyIncomeL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetEconomyUsage()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetEconomyUsage_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetEconomyUsageL`.
   */
  int cfunc_CAiBrainGetEconomyUsage(lua_State* luaContext);

  /**
   * Returns last-actual usage amount for one requested resource lane.
   */
  int cfunc_CAiBrainGetEconomyUsageL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetEconomyRequested()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetEconomyRequested_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetEconomyRequestedL`.
   */
  int cfunc_CAiBrainGetEconomyRequested(lua_State* luaContext);

  /**
   * Returns last-requested amount for one requested resource lane.
   */
  int cfunc_CAiBrainGetEconomyRequestedL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetEconomyTrend()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetEconomyTrend_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetEconomyTrendL`.
   */
  int cfunc_CAiBrainGetEconomyTrend(lua_State* luaContext);

  /**
   * Returns `(income - lastActualUse)` for one requested resource lane.
   */
  int cfunc_CAiBrainGetEconomyTrendL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetEconomyStoredRatioL`.
   */
  int cfunc_CAiBrainGetEconomyStoredRatio(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetEconomyStoredRatio(resourceType)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetEconomyStoredRatio_LuaFuncDef();

  /**
   * Returns stored-to-capacity ratio for the requested economy resource lane.
   */
  int cfunc_CAiBrainGetEconomyStoredRatioL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetMapWaterRatioL`.
   */
  int cfunc_CAiBrainGetMapWaterRatio(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetMapWaterRatio()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetMapWaterRatio_LuaFuncDef();

  /**
   * Samples the owning sim-map terrain and returns the map water-coverage ratio.
   */
  int cfunc_CAiBrainGetMapWaterRatioL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGiveResourceL`.
   */
  int cfunc_CAiBrainGiveResource(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GiveResource(type,amount)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGiveResource_LuaFuncDef();

  /**
   * Adds `amount` to one stored economy-resource lane selected by `type`
   * after decoding `(brain, type, amount)` from Lua.
   */
  int cfunc_CAiBrainGiveResourceL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGiveStorageL`.
   */
  int cfunc_CAiBrainGiveStorage(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GiveStorage(type,amount)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGiveStorage_LuaFuncDef();

  /**
   * Replaces one economy extra-storage lane (`ENERGY` or `MASS`) with `amount`
   * after decoding `(brain, resourceType, amount)` from Lua.
   */
  int cfunc_CAiBrainGiveStorageL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainTakeResourceL`.
   */
  int cfunc_CAiBrainTakeResource(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:TakeResource(type,amount)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainTakeResource_LuaFuncDef();

  /**
   * Removes up to `amount` from the selected stored economy resource and
   * returns the actually removed value.
   */
  int cfunc_CAiBrainTakeResourceL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainFindUnitL`.
   */
  int cfunc_CAiBrainFindUnit(lua_State* luaContext);

  /**
   * Returns the first live army unit matching category arg #2, optionally
   * requiring idle-state when arg #3 is true.
   */
  int cfunc_CAiBrainFindUnitL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:FindUnit(unitCategory, needToBeIdle)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainFindUnit_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainFindUpgradeBPL`.
   */
  int cfunc_CAiBrainFindUpgradeBP(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:FindUpgradeBP(unitName, upgradeList)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainFindUpgradeBP_LuaFuncDef();

  /**
   * Finds one matching `unitName` entry in `upgradeList` and returns its
   * upgrade blueprint id string, or `nil` when no match exists.
   */
  int cfunc_CAiBrainFindUpgradeBPL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainFindUnitToUpgradeL`.
   */
  int cfunc_CAiBrainFindUnitToUpgrade(lua_State* luaContext);

  /**
   * Scans one `(fromBlueprintId, toBlueprintId)` candidate list and returns the
   * first eligible unit Lua object plus the upgrade blueprint id.
   */
  int cfunc_CAiBrainFindUnitToUpgradeL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:FindUnitToUpgrade(upgradeList)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainFindUnitToUpgrade_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainDecideWhatToBuildL`.
   */
  int cfunc_CAiBrainDecideWhatToBuild(lua_State* luaContext);

  /**
   * Selects and returns the first buildable blueprint id from a typed
   * candidate table (`buildingTypes`) for the requested builder/type pair.
   */
  int cfunc_CAiBrainDecideWhatToBuildL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:DecideWhatToBuild(builder, type, buildingTypes)`
   * Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainDecideWhatToBuild_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainBuildStructureL`.
   */
  int cfunc_CAiBrainBuildStructure(lua_State* luaContext);

  /**
   * Orders one structure build from `(brain, builder, blueprintId, locationInfo,
   * [relativeToArmyStart])` and schedules build-structure bookkeeping.
   */
  int cfunc_CAiBrainBuildStructureL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:BuildStructure(builder, structureName, locationInfo)`
   * Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainBuildStructure_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetAvailableFactoriesL`.
   */
  int cfunc_CAiBrainGetAvailableFactories(lua_State* luaContext);

  /**
   * Reads `(brain[, referencePosition, maxDistance])` from the Lua stack, collects this brain's available factory units
   * (filtered by XZ distance when supplied), and returns them as a Lua table.
   */
  int cfunc_CAiBrainGetAvailableFactoriesL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetAvailableFactories([referencePosition[, maxDistance]])`
   * Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetAvailableFactories_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetThreatAtPositionL`.
   */
  int cfunc_CAiBrainGetThreatAtPosition(lua_State* luaContext);

  /**
   * Reads `(brain, position, ringRadius, restrictToOnMap[, threatType, armyIndex])` from the Lua stack, samples the
   * army influence map around `position`, and pushes the aggregated threat value back on the stack.
   */
  int cfunc_CAiBrainGetThreatAtPositionL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetThreatAtPosition(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetThreatAtPosition_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetThreatBetweenPositionsL`.
   */
  int cfunc_CAiBrainGetThreatBetweenPositions(lua_State* luaContext);

  /**
   * Reads `(brain, positionA, positionB, useRingMode[, threatType, armyIndex])` from the Lua stack and returns the
   * aggregated threat along the grid-aligned path between the two positions.
   */
  int cfunc_CAiBrainGetThreatBetweenPositionsL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetThreatBetweenPositions(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetThreatBetweenPositions_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetThreatsAroundPositionL`.
   */
  int cfunc_CAiBrainGetThreatsAroundPosition(lua_State* luaContext);

  /**
   * Reads `(brain, position, ring, restriction[, threatType, armyIndex])` from the Lua stack, fills a
   * `fa::vector<SPositionThreat>` via `CInfluenceMap::GetThreatsAroundPosition`.
   */
  int cfunc_CAiBrainGetThreatsAroundPositionL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:GetThreatsAroundPosition(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetThreatsAroundPosition_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainCanBuildStructureAtL`.
   */
  int cfunc_CAiBrainCanBuildStructureAt(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:CanBuildStructureAt(blueprint, location)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainCanBuildStructureAt_LuaFuncDef();

  /**
   * Reads `(brain, blueprintName, location)` from the Lua stack, resolves the unit
   * blueprint, and pushes the boolean result of `CAiBrain::CanBuildStructureAt`.
   */
  int cfunc_CAiBrainCanBuildStructureAtL(LuaPlus::LuaState* state);

  int cfunc_CAiBrainAssignThreatAtPosition(lua_State* luaContext);

  /**
   * Reads `(brain, position, threatValue[, decayRate, threatType])` from the Lua stack and assigns the resulting threat
   * through `CInfluenceMap::AssignThreatAtPosition`.
   */
  int cfunc_CAiBrainAssignThreatAtPositionL(LuaPlus::LuaState* state);

  CScrLuaInitForm* func_CAiBrainAssignThreatAtPosition_LuaFuncDef();

  int cfunc_CAiBrainGetHighestThreatPosition(lua_State* luaContext);

  /**
   * Reads `(brain, radius, restrictToOnMap[, threatType, armyIndex])`, scans the influence map for the highest-threat
   * cell, and pushes `(position, threatValue)` back onto the Lua stack.
   */
  int cfunc_CAiBrainGetHighestThreatPositionL(LuaPlus::LuaState* state);

  CScrLuaInitForm* func_CAiBrainGetHighestThreatPosition_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainNumCurrentlyBuildingL`.
   */
  int cfunc_CAiBrainNumCurrentlyBuilding(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:NumCurrentlyBuilding(entityCategoryOfBuildee,entityCategoryOfBuilder)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainNumCurrentlyBuilding_LuaFuncDef();

  /**
   * Counts live non-destroy-queued builder-category units in `Building`/`Upgrading`
   * state whose focused build target blueprint matches the requested buildee category.
   */
  int cfunc_CAiBrainNumCurrentlyBuildingL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainBuildUnitL`.
   */
  int cfunc_CAiBrainBuildUnit(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:BuildUnit()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainBuildUnit_LuaFuncDef();

  /**
   * Reads `(brain, builder, blueprintId, count)` from Lua and dispatches
   * `CAiBrain::BuildUnit` when arg #3 is a string.
   */
  int cfunc_CAiBrainBuildUnitL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainIsAnyEngineerBuildingL`.
   */
  int cfunc_CAiBrainIsAnyEngineerBuilding(lua_State* luaContext);

  /**
   * Returns whether any engineer currently in a build state has a blueprint
   * that matches the requested category set.
   */
  int cfunc_CAiBrainIsAnyEngineerBuildingL(LuaPlus::LuaState* state);

  /**
   * Publishes the `CAiBrain:IsAnyEngineerBuilding(category)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainIsAnyEngineerBuilding_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetNumPlatoonsWithAIL`.
   */
  int cfunc_CAiBrainGetNumPlatoonsWithAI(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetNumPlatoonsWithAI(planName)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef();

  /**
   * Resolves `(brain, planName)` and returns matching platoon count.
   */
  int cfunc_CAiBrainGetNumPlatoonsWithAIL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetNumPlatoonsTemplateNamedL`.
   */
  int cfunc_CAiBrainGetNumPlatoonsTemplateNamed(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetNumPlatoonsTemplateNamed(templateName)`
   * Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef();

  /**
   * Resolves `(brain, templateName)` and returns matching platoon count.
   */
  int cfunc_CAiBrainGetNumPlatoonsTemplateNamedL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainPlatoonExistsL`.
   */
  int cfunc_CAiBrainPlatoonExists(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:PlatoonExists()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainPlatoonExists_LuaFuncDef();

  /**
   * Returns whether arg #2 resolves to a live platoon object.
   */
  int cfunc_CAiBrainPlatoonExistsL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetPlatoonsListL`.
   */
  int cfunc_CAiBrainGetPlatoonsList(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetPlatoonsList()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetPlatoonsList_LuaFuncDef();

  /**
   * Returns a Lua array of non-empty platoons, excluding `ArmyPool`.
   */
  int cfunc_CAiBrainGetPlatoonsListL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainDisbandPlatoonL`.
   */
  int cfunc_CAiBrainDisbandPlatoon(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:DisbandPlatoon()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainDisbandPlatoon_LuaFuncDef();

  /**
   * Resolves `(brain, platoon)` from Lua and disbands the platoon via army
   * ownership.
   */
  int cfunc_CAiBrainDisbandPlatoonL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainDisbandPlatoonUniquelyNamedL`.
   */
  int cfunc_CAiBrainDisbandPlatoonUniquelyNamed(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:DisbandPlatoonUniquelyNamed()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef();

  /**
   * Resolves `(brain, uniqueName)` and disbands one uniquely named platoon.
   */
  int cfunc_CAiBrainDisbandPlatoonUniquelyNamedL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetPlatoonUniquelyNamedL`.
   */
  int cfunc_CAiBrainGetPlatoonUniquelyNamed(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetPlatoonUniquelyNamed()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef();

  /**
   * Resolves `(brain, platoonName)` and returns the matching platoon Lua object
   * or `nil` when no matching platoon exists.
   */
  int cfunc_CAiBrainGetPlatoonUniquelyNamedL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainGetNoRushTicksL`.
   */
  int cfunc_CAiBrainGetNoRushTicks(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetNoRushTicks()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetNoRushTicks_LuaFuncDef();

  /**
   * Returns current no-rush timer ticks for the brain owning army.
   */
  int cfunc_CAiBrainGetNoRushTicksL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainSetUpAttackVectorsToArmyL`.
   */
  int cfunc_CAiBrainSetUpAttackVectorsToArmy(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:SetUpAttackVectorsToArmy()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef();

  /**
   * Sets the brain's attack-vector category filter (defaulting to
   * `MOBILE - STRUCTURE`) and rebuilds attack vectors.
   */
  int cfunc_CAiBrainSetUpAttackVectorsToArmyL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainPickBestAttackVectorL`.
   */
  int cfunc_CAiBrainPickBestAttackVector(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:PickBestAttackVector(...)` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainPickBestAttackVector_LuaFuncDef();

  /**
   * Reads `(brain, platoon, squadClass, alliance, compareType, category [, scoreScript, scoreFunc])` from the Lua
   * stack, calls `CAiBrain::PickBestAttackVector`.
   */
  int cfunc_CAiBrainPickBestAttackVectorL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainFindClosestArmyWithBaseL`.
   */
  int cfunc_CAiBrainFindClosestArmyWithBase(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:FindClosestArmyWithBase()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainFindClosestArmyWithBase_LuaFuncDef();

  /**
   * Returns the brain of the closest enemy/allied/neutral army that owns at
   * least one structure, or nil when no such army exists.
   */
  int cfunc_CAiBrainFindClosestArmyWithBaseL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetUnitsAroundPointL`.
   */
  int cfunc_CAiBrainGetUnitsAroundPoint(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetUnitsAroundPoint()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetUnitsAroundPoint_LuaFuncDef();

  /**
   * Returns a Lua array of the script objects for all units within `radius`
   * of a point that match a category (and optionally an alliance state).
   */
  int cfunc_CAiBrainGetUnitsAroundPointL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainGetNumUnitsAroundPointL`.
   */
  int cfunc_CAiBrainGetNumUnitsAroundPoint(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:GetNumUnitsAroundPoint()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef();

  /**
   * Returns the number of units within `radius` of a point that match a
   * category (and optionally an alliance state).
   */
  int cfunc_CAiBrainGetNumUnitsAroundPointL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainCheckBlockingTerrainL`.
   */
  int cfunc_CAiBrainCheckBlockingTerrain(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:CheckBlockingTerrain()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainCheckBlockingTerrain_LuaFuncDef();

  /**
   * Returns whether terrain blocks a straight or arced trajectory between two
   * points, raycasting the map height field per sub-segment.
   */
  int cfunc_CAiBrainCheckBlockingTerrainL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CAiBrainBuildPlatoonL`.
   */
  int cfunc_CAiBrainBuildPlatoon(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:BuildPlatoon()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainBuildPlatoon_LuaFuncDef();

  /**
   * Issues `BuildUnit` for each row in the build-plan table, scaling the row's base count by the supplied multiplier
   * and rotating across the builder table.
   */
  int cfunc_CAiBrainBuildPlatoonL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CAiBrainAssignUnitsToPlatoonL`.
   */
  int cfunc_CAiBrainAssignUnitsToPlatoon(lua_State* luaContext);

  /**
   * Publishes the `CAiBrain:AssignUnitsToPlatoon()` Lua binder.
   */
  CScrLuaInitForm* func_CAiBrainAssignUnitsToPlatoon_LuaFuncDef();

  /**
   * Moves units from a Lua list into a platoon's named squad, removing them
   * from any prior platoon assignment, then dispatches `OnUnitsAddedToPlatoon`.
   */
  int cfunc_CAiBrainAssignUnitsToPlatoonL(LuaPlus::LuaState* state);

  int cfunc_CAiBrainMakePlatoon(lua_State* luaContext);

  CScrLuaInitForm* func_CAiBrainMakePlatoon_LuaFuncDef();

  /**
   * Two-mode `(brain, name|configTable, plan?)` platoon constructor: string form passes through to
   * `IArmy::MakePlatoon`.
   */
  int cfunc_CAiBrainMakePlatoonL(LuaPlus::LuaState* state);

  int cfunc_CAiBrainCanBuildPlatoon(lua_State* luaContext);

  CScrLuaInitForm* func_CAiBrainCanBuildPlatoon_LuaFuncDef();

  /**
   * Returns either a Lua array of factory units or nil, answering "can this
   * brain's army currently build every row of a platoon template".
   */
  int cfunc_CAiBrainCanBuildPlatoonL(LuaPlus::LuaState* state);

  /**
   * Returns the first builder in `candidateList` (or, when that list is empty, any of the brain's army static
   * factories) that is live, idle, fully built, and capable of building the blueprint identified by `blueprintId`.
   */
  [[nodiscard]] Unit*
  FindAvailableFactory(const fa::vector<Unit*>& candidateList, const char* blueprintId, CAiBrain* brain);

  class STIMap;

  /**
   * Samples the map height field at an 8x8 grid step and returns the ratio of sampled cells where water elevation is
   * above sampled terrain elevation (`AIBrain:GetMapWaterRatio`).
   */
  [[nodiscard]] float CalculateMapWaterRatio(const STIMap& map);
} // namespace moho

using CAiBrainGetNumPlatoonsWithAI_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainPlatoonExists_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetPlatoonsList_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainDisbandPlatoon_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainMakePlatoon_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainAssignUnitsToPlatoon_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetNumUnitsAroundPoint_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetUnitsAroundPoint_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainFindClosestArmyWithBase_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetAttackVectors_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainPickBestAttackVector_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetEconomyStored_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetEconomyStoredRatio_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetEconomyIncome_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetEconomyUsage_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetEconomyRequested_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetEconomyTrend_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetMapWaterRatio_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainAssignThreatAtPosition_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetThreatAtPosition_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetThreatBetweenPositions_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetHighestThreatPosition_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetThreatsAroundPosition_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainCheckBlockingTerrain_LuaFuncDef = ::moho::CScrLuaBinder;

using CAiBrainGetNoRushTicks_LuaFuncDef = ::moho::CScrLuaBinder;
