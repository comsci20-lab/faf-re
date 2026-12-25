// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/Stats.h"

#include <cstdlib>
#include <cstring>

#include "moho/lua/CScrLuaClassBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"

namespace moho
{
  // Underlying Lua function-definition publishers referenced by this thunk pack.
  CScrLuaInitForm* func_CAiBrainIsOpponentAIRunning_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetArmyIndex_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetFactionIndex_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetCurrentPlan_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetPersonality_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetCurrentEnemy_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetCurrentEnemy_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetUnitBlueprint_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetArmyStat_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetArmyStat_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainAddArmyStat_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetGreaterOf_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetBlueprintStat_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetCurrentUnits_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetListOfUnits_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetArmyStatsTrigger_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGiveResource_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGiveStorage_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainTakeResource_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetResourceSharing_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainFindUnit_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainFindUpgradeBP_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainFindUnitToUpgrade_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainDecideWhatToBuild_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetArmyStartPos_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainCreateUnitNearSpot_LuaFuncDef();
  void func_CAiBrainCreateResourceBuildingNearest_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainFindPlaceToBuild_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainCanBuildStructureAt_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainBuildStructure_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainNumCurrentlyBuilding_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetAvailableFactories_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainCanBuildPlatoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainBuildPlatoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainBuildUnit_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainIsAnyEngineerBuilding_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainPlatoonExists_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetPlatoonsList_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainDisbandPlatoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainMakePlatoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainAssignUnitsToPlatoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetUnitsAroundPoint_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainFindClosestArmyWithBase_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetAttackVectors_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainPickBestAttackVector_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetEconomyStored_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetEconomyStoredRatio_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetEconomyIncome_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetEconomyUsage_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetEconomyRequested_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetEconomyTrend_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetMapWaterRatio_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainAssignThreatAtPosition_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetThreatAtPosition_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetThreatBetweenPositions_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetHighestThreatPosition_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetThreatsAroundPosition_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainCheckBlockingTerrain_LuaFuncDef();
  CScrLuaInitForm* func_CAiBrainGetNoRushTicks_LuaFuncDef();

  CScrLuaInitForm* register_sim_SimInits_mForms_resourceDepositFactoryAnchor();
} // namespace moho

namespace
{
  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardAiBrainLuaRegistrationThunk() noexcept
  {
    return Target();
  }

} // namespace

namespace moho
{
  /**
   * Forwards `register_CAiBrainIsOpponentAIRunning_LuaFuncDef` to `func_CAiBrainIsOpponentAIRunning_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainIsOpponentAIRunning_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainIsOpponentAIRunning_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainGetArmyIndex_LuaFuncDef` to `func_CAiBrainGetArmyIndex_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainGetArmyIndex_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetArmyIndex_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetFactionIndex_LuaFuncDef` to `func_CAiBrainGetFactionIndex_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetFactionIndex_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetFactionIndex_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetCurrentPlan_LuaFuncDef` to `func_CAiBrainSetCurrentPlan_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetCurrentPlan_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetCurrentPlan_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainGetPersonality_LuaFuncDef` to `func_CAiBrainGetPersonality_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainGetPersonality_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetPersonality_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetCurrentEnemy_LuaFuncDef` to `func_CAiBrainSetCurrentEnemy_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetCurrentEnemy_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetCurrentEnemy_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetCurrentEnemy_LuaFuncDef` to `func_CAiBrainGetCurrentEnemy_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetCurrentEnemy_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetCurrentEnemy_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetUnitBlueprint_LuaFuncDef` to `func_CAiBrainGetUnitBlueprint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetUnitBlueprint_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetUnitBlueprint_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainGetArmyStat_LuaFuncDef` to `func_CAiBrainGetArmyStat_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainGetArmyStat_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetArmyStat_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetArmyStat_LuaFuncDef` to `func_CAiBrainSetArmyStat_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetArmyStat_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetArmyStat_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainAddArmyStat_LuaFuncDef` to `func_CAiBrainAddArmyStat_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainAddArmyStat_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainAddArmyStat_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetGreaterOf_LuaFuncDef` to `func_CAiBrainSetGreaterOf_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetGreaterOf_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetGreaterOf_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetBlueprintStat_LuaFuncDef` to `func_CAiBrainGetBlueprintStat_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetBlueprintStat_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetBlueprintStat_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetCurrentUnits_LuaFuncDef` to `func_CAiBrainGetCurrentUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetCurrentUnits_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetCurrentUnits_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetListOfUnits_LuaFuncDef` to `func_CAiBrainGetListOfUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetListOfUnits_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetListOfUnits_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetArmyStatsTrigger_LuaFuncDef` to `func_CAiBrainSetArmyStatsTrigger_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetArmyStatsTrigger_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetArmyStatsTrigger_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef` to `func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGiveResource_LuaFuncDef` to `func_CAiBrainGiveResource_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGiveResource_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGiveResource_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGiveStorage_LuaFuncDef` to `func_CAiBrainGiveStorage_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGiveStorage_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGiveStorage_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainTakeResource_LuaFuncDef` to `func_CAiBrainTakeResource_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainTakeResource_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainTakeResource_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetResourceSharing_LuaFuncDef` to `func_CAiBrainSetResourceSharing_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetResourceSharing_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetResourceSharing_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainFindUnit_LuaFuncDef` to `func_CAiBrainFindUnit_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainFindUnit_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainFindUnit_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainFindUpgradeBP_LuaFuncDef` to `func_CAiBrainFindUpgradeBP_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainFindUpgradeBP_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainFindUpgradeBP_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainFindUnitToUpgrade_LuaFuncDef` to `func_CAiBrainFindUnitToUpgrade_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainFindUnitToUpgrade_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainFindUnitToUpgrade_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainDecideWhatToBuild_LuaFuncDef` to `func_CAiBrainDecideWhatToBuild_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainDecideWhatToBuild_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainDecideWhatToBuild_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetArmyStartPos_LuaFuncDef` to `func_CAiBrainGetArmyStartPos_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetArmyStartPos_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetArmyStartPos_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainCreateUnitNearSpot_LuaFuncDef` to `func_CAiBrainCreateUnitNearSpot_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainCreateUnitNearSpot_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainCreateUnitNearSpot_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainCreateResourceBuildingNearest_LuaFuncDef` to
   * `func_CAiBrainCreateResourceBuildingNearest_LuaFuncDef`.
   */
  void register_CAiBrainCreateResourceBuildingNearest_LuaFuncDef()
  {
    func_CAiBrainCreateResourceBuildingNearest_LuaFuncDef();
  }

  /**
   * Forwards `register_CAiBrainFindPlaceToBuild_LuaFuncDef` to `func_CAiBrainFindPlaceToBuild_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainFindPlaceToBuild_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainFindPlaceToBuild_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainCanBuildStructureAt_LuaFuncDef` to `func_CAiBrainCanBuildStructureAt_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainCanBuildStructureAt_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainCanBuildStructureAt_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainBuildStructure_LuaFuncDef` to `func_CAiBrainBuildStructure_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainBuildStructure_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainBuildStructure_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainNumCurrentlyBuilding_LuaFuncDef` to `func_CAiBrainNumCurrentlyBuilding_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainNumCurrentlyBuilding_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainNumCurrentlyBuilding_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetAvailableFactories_LuaFuncDef` to `func_CAiBrainGetAvailableFactories_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetAvailableFactories_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetAvailableFactories_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainCanBuildPlatoon_LuaFuncDef` to `func_CAiBrainCanBuildPlatoon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainCanBuildPlatoon_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainCanBuildPlatoon_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainBuildPlatoon_LuaFuncDef` to `func_CAiBrainBuildPlatoon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainBuildPlatoon_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainBuildPlatoon_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainBuildUnit_LuaFuncDef` to `func_CAiBrainBuildUnit_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainBuildUnit_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainBuildUnit_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainIsAnyEngineerBuilding_LuaFuncDef` to `func_CAiBrainIsAnyEngineerBuilding_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainIsAnyEngineerBuilding_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainIsAnyEngineerBuilding_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef` to `func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef` to
   * `func_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainPlatoonExists_LuaFuncDef` to `func_CAiBrainPlatoonExists_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainPlatoonExists_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainPlatoonExists_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetPlatoonsList_LuaFuncDef` to `func_CAiBrainGetPlatoonsList_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetPlatoonsList_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetPlatoonsList_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainDisbandPlatoon_LuaFuncDef` to `func_CAiBrainDisbandPlatoon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainDisbandPlatoon_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainDisbandPlatoon_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef` to
   * `func_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainMakePlatoon_LuaFuncDef` to `func_CAiBrainMakePlatoon_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainMakePlatoon_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainMakePlatoon_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainAssignUnitsToPlatoon_LuaFuncDef` to `func_CAiBrainAssignUnitsToPlatoon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainAssignUnitsToPlatoon_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainAssignUnitsToPlatoon_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef` to
   * `func_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef` to `func_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetUnitsAroundPoint_LuaFuncDef` to `func_CAiBrainGetUnitsAroundPoint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetUnitsAroundPoint_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetUnitsAroundPoint_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainFindClosestArmyWithBase_LuaFuncDef` to
   * `func_CAiBrainFindClosestArmyWithBase_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainFindClosestArmyWithBase_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainFindClosestArmyWithBase_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef` to
   * `func_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetAttackVectors_LuaFuncDef` to `func_CAiBrainGetAttackVectors_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetAttackVectors_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetAttackVectors_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainPickBestAttackVector_LuaFuncDef` to `func_CAiBrainPickBestAttackVector_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainPickBestAttackVector_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainPickBestAttackVector_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainGetEconomyStored_LuaFuncDef` to `func_CAiBrainGetEconomyStored_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainGetEconomyStored_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetEconomyStored_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetEconomyStoredRatio_LuaFuncDef` to `func_CAiBrainGetEconomyStoredRatio_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetEconomyStoredRatio_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetEconomyStoredRatio_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetEconomyIncome_LuaFuncDef` to `func_CAiBrainGetEconomyIncome_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetEconomyIncome_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetEconomyIncome_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainGetEconomyUsage_LuaFuncDef` to `func_CAiBrainGetEconomyUsage_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainGetEconomyUsage_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetEconomyUsage_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetEconomyRequested_LuaFuncDef` to `func_CAiBrainGetEconomyRequested_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetEconomyRequested_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetEconomyRequested_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetEconomyTrend_LuaFuncDef` to `func_CAiBrainGetEconomyTrend_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetEconomyTrend_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetEconomyTrend_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetMapWaterRatio_LuaFuncDef` to `func_CAiBrainGetMapWaterRatio_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetMapWaterRatio_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetMapWaterRatio_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainAssignThreatAtPosition_LuaFuncDef` to `func_CAiBrainAssignThreatAtPosition_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainAssignThreatAtPosition_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainAssignThreatAtPosition_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetThreatAtPosition_LuaFuncDef` to `func_CAiBrainGetThreatAtPosition_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetThreatAtPosition_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetThreatAtPosition_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetThreatBetweenPositions_LuaFuncDef` to
   * `func_CAiBrainGetThreatBetweenPositions_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetThreatBetweenPositions_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetThreatBetweenPositions_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetHighestThreatPosition_LuaFuncDef` to
   * `func_CAiBrainGetHighestThreatPosition_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetHighestThreatPosition_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetHighestThreatPosition_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetThreatsAroundPosition_LuaFuncDef` to
   * `func_CAiBrainGetThreatsAroundPosition_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetThreatsAroundPosition_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetThreatsAroundPosition_LuaFuncDef>();
  }

  /**
   * Forwards `j_func_CAiBrainCheckBlockingTerrain_LuaFuncDef` to `func_CAiBrainCheckBlockingTerrain_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiBrainCheckBlockingTerrain_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainCheckBlockingTerrain_LuaFuncDef>();
  }

  /**
   * Forwards `register_CAiBrainGetNoRushTicks_LuaFuncDef` to `func_CAiBrainGetNoRushTicks_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiBrainGetNoRushTicks_LuaFuncDef()
  {
    return ForwardAiBrainLuaRegistrationThunk<&func_CAiBrainGetNoRushTicks_LuaFuncDef>();
  }

  /**
   * Saves current `sim` Lua-init form chain head and relinks it to the
   * resource-deposit startup anchor lane.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_resourceDepositFactoryAnchor()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(), "moho.aibrain_methods", &CScrLuaMetatableFactory<CAiBrain>::Instance(), "CAiBrain", ""
    );
    return &binder;
  }

} // namespace moho

namespace
{
  struct CAiBrainLuaFunctionThunksBootstrap
  {
    CAiBrainLuaFunctionThunksBootstrap()
    {
      (void)moho::register_sim_SimInits_mForms_resourceDepositFactoryAnchor();
      (void)moho::register_CAiBrainIsOpponentAIRunning_LuaFuncDef();
      (void)moho::j_func_CAiBrainGetArmyIndex_LuaFuncDef();
      (void)moho::register_CAiBrainGetFactionIndex_LuaFuncDef();
      (void)moho::register_CAiBrainSetCurrentPlan_LuaFuncDef();
      (void)moho::j_func_CAiBrainGetPersonality_LuaFuncDef();
      (void)moho::register_CAiBrainSetCurrentEnemy_LuaFuncDef();
      (void)moho::register_CAiBrainGetCurrentEnemy_LuaFuncDef();
      (void)moho::register_CAiBrainGetUnitBlueprint_LuaFuncDef();
      (void)moho::j_func_CAiBrainGetArmyStat_LuaFuncDef();
      (void)moho::register_CAiBrainSetArmyStat_LuaFuncDef();
      (void)moho::j_func_CAiBrainAddArmyStat_LuaFuncDef();
      (void)moho::register_CAiBrainSetGreaterOf_LuaFuncDef();
      (void)moho::register_CAiBrainGetBlueprintStat_LuaFuncDef();
      (void)moho::register_CAiBrainGetCurrentUnits_LuaFuncDef();
      (void)moho::register_CAiBrainGetListOfUnits_LuaFuncDef();
      (void)moho::register_CAiBrainSetArmyStatsTrigger_LuaFuncDef();
      (void)moho::j_func_CAiBrainRemoveArmyStatsTrigger_LuaFuncDef();
      (void)moho::register_CAiBrainGiveResource_LuaFuncDef();
      (void)moho::register_CAiBrainGiveStorage_LuaFuncDef();
      (void)moho::register_CAiBrainTakeResource_LuaFuncDef();
      (void)moho::register_CAiBrainSetResourceSharing_LuaFuncDef();
      (void)moho::register_CAiBrainFindUnit_LuaFuncDef();
      (void)moho::j_func_CAiBrainFindUpgradeBP_LuaFuncDef();
      (void)moho::register_CAiBrainFindUnitToUpgrade_LuaFuncDef();
      (void)moho::register_CAiBrainDecideWhatToBuild_LuaFuncDef();
      (void)moho::register_CAiBrainGetArmyStartPos_LuaFuncDef();
      (void)moho::register_CAiBrainCreateUnitNearSpot_LuaFuncDef();
      (void)moho::register_CAiBrainCreateResourceBuildingNearest_LuaFuncDef();
      (void)moho::register_CAiBrainFindPlaceToBuild_LuaFuncDef();
      (void)moho::j_func_CAiBrainCanBuildStructureAt_LuaFuncDef();
      (void)moho::register_CAiBrainBuildStructure_LuaFuncDef();
      (void)moho::j_func_CAiBrainNumCurrentlyBuilding_LuaFuncDef();
      (void)moho::register_CAiBrainGetAvailableFactories_LuaFuncDef();
      (void)moho::register_CAiBrainCanBuildPlatoon_LuaFuncDef();
      (void)moho::register_CAiBrainBuildPlatoon_LuaFuncDef();
      (void)moho::register_CAiBrainBuildUnit_LuaFuncDef();
      (void)moho::register_CAiBrainIsAnyEngineerBuilding_LuaFuncDef();
      (void)moho::j_func_CAiBrainGetNumPlatoonsWithAI_LuaFuncDef();
      (void)moho::register_CAiBrainGetNumPlatoonsTemplateNamed_LuaFuncDef();
      (void)moho::register_CAiBrainPlatoonExists_LuaFuncDef();
      (void)moho::register_CAiBrainGetPlatoonsList_LuaFuncDef();
      (void)moho::register_CAiBrainDisbandPlatoon_LuaFuncDef();
      (void)moho::register_CAiBrainDisbandPlatoonUniquelyNamed_LuaFuncDef();
      (void)moho::j_func_CAiBrainMakePlatoon_LuaFuncDef();
      (void)moho::register_CAiBrainAssignUnitsToPlatoon_LuaFuncDef();
      (void)moho::register_CAiBrainGetPlatoonUniquelyNamed_LuaFuncDef();
      (void)moho::register_CAiBrainGetNumUnitsAroundPoint_LuaFuncDef();
      (void)moho::register_CAiBrainGetUnitsAroundPoint_LuaFuncDef();
      (void)moho::register_CAiBrainFindClosestArmyWithBase_LuaFuncDef();
      (void)moho::register_CAiBrainSetUpAttackVectorsToArmy_LuaFuncDef();
      (void)moho::register_CAiBrainGetAttackVectors_LuaFuncDef();
      (void)moho::register_CAiBrainPickBestAttackVector_LuaFuncDef();
      (void)moho::j_func_CAiBrainGetEconomyStored_LuaFuncDef();
      (void)moho::register_CAiBrainGetEconomyStoredRatio_LuaFuncDef();
      (void)moho::register_CAiBrainGetEconomyIncome_LuaFuncDef();
      (void)moho::j_func_CAiBrainGetEconomyUsage_LuaFuncDef();
      (void)moho::register_CAiBrainGetEconomyRequested_LuaFuncDef();
      (void)moho::register_CAiBrainGetEconomyTrend_LuaFuncDef();
      (void)moho::register_CAiBrainGetMapWaterRatio_LuaFuncDef();
      (void)moho::register_CAiBrainAssignThreatAtPosition_LuaFuncDef();
      (void)moho::register_CAiBrainGetThreatAtPosition_LuaFuncDef();
      (void)moho::register_CAiBrainGetThreatBetweenPositions_LuaFuncDef();
      (void)moho::register_CAiBrainGetHighestThreatPosition_LuaFuncDef();
      (void)moho::register_CAiBrainGetThreatsAroundPosition_LuaFuncDef();
      (void)moho::j_func_CAiBrainCheckBlockingTerrain_LuaFuncDef();
      (void)moho::register_CAiBrainGetNoRushTicks_LuaFuncDef();
    }
  };

  [[maybe_unused]] CAiBrainLuaFunctionThunksBootstrap gCAiBrainLuaFunctionThunksBootstrap;
} // namespace
