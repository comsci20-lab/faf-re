// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class CScrLuaInitForm;

  // Underlying Lua function-definition publishers referenced by this thunk pack.
  CScrLuaInitForm* func_UnitSetBusy_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetProductionActive_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetConsumptionActive_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetPaused_LuaFuncDef();
  CScrLuaInitForm* func_UnitIsPaused_LuaFuncDef();
  CScrLuaInitForm* func_UnitIsBeingBuilt_LuaFuncDef();
  CScrLuaInitForm* func_UnitIsStunned_LuaFuncDef();
  CScrLuaInitForm* func_UnitIsIdleState_LuaFuncDef();
  CScrLuaInitForm* func_UnitIsUnitState_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetStrategicUnderlay_LuaFuncDef();
  CScrLuaInitForm* func_UnitScaleGetBuiltEmitter_LuaFuncDef();
  CScrLuaInitForm* func_UnitKillManipulators_LuaFuncDef();
  CScrLuaInitForm* func_UnitKillManipulator_LuaFuncDef();
  CScrLuaInitForm* func_UnitEnableManipulators_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetAttacker_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetHealth_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetTargetEntity_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetWeaponCount_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetWeapon_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetFocusUnit_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetFocusEntity_LuaFuncDef();
  CScrLuaInitForm* func_UnitClearFocusEntity_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetArmorMult_LuaFuncDef();
  CScrLuaInitForm* func_UnitAlterArmor_LuaFuncDef();

  /**
   * Publishes the `Unit:GetCargo()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetCargo_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetCreator_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetUnitId_LuaFuncDef();

  /**
   * Publishes the `Unit:SetFireState(stateName)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitSetFireState_LuaFuncDef();
  CScrLuaInitForm* func_UnitToggleFireState_LuaFuncDef();
  CScrLuaInitForm* func_UnitToggleScriptBit_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetScriptBit_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetScriptBit_LuaFuncDef();
  CScrLuaInitForm* func_UnitCalculateWorldPositionFromRelative_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetNumBuildOrders_LuaFuncDef();
  CScrLuaInitForm* func_UnitIsValidTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetIsValidTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitStopSiloBuild_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetUnitState_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetDoNotTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetUnSelectable_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetStunned_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetImmobile_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetBlockCommandQueue_LuaFuncDef();

  /**
   * Publishes `Unit:SetReclaimable(flag)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitSetReclaimable_LuaFuncDef();
  CScrLuaInitForm* func_UnitRevertRegenRate_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetRegenRate_LuaFuncDef();
  CScrLuaInitForm* func_UnitTestToggleCaps_LuaFuncDef();
  CScrLuaInitForm* func_UnitRestoreToggleCaps_LuaFuncDef();
  CScrLuaInitForm* func_UnitRemoveToggleCap_LuaFuncDef();
  CScrLuaInitForm* func_UnitAddToggleCap_LuaFuncDef();
  CScrLuaInitForm* func_UnitTestCommandCaps_LuaFuncDef();
  CScrLuaInitForm* func_UnitRestoreCommandCaps_LuaFuncDef();
  CScrLuaInitForm* func_UnitRemoveCommandCap_LuaFuncDef();
  CScrLuaInitForm* func_UnitAddCommandCap_LuaFuncDef();
  CScrLuaInitForm* func_UnitRestoreBuildRestrictions_LuaFuncDef();
  CScrLuaInitForm* func_UnitRemoveBuildRestriction_LuaFuncDef();
  CScrLuaInitForm* func_UnitAddBuildRestriction_LuaFuncDef();

  /**
   * Publishes the `Unit:SetAutoMode(enabled)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitSetAutoMode_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetFireState_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetElevation_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetResourceConsumed_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetProductionPerSecondMass_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetProductionPerSecondEnergy_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetConsumptionPerSecondMass_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetConsumptionPerSecondEnergy_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetProductionPerSecondMass_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetProductionPerSecondEnergy_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetConsumptionPerSecondMass_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetConsumptionPerSecondEnergy_LuaFuncDef();
  CScrLuaInitForm* func_UnitGetBuildRate_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetBuildRate_LuaFuncDef();

  /**
   * Publishes `Unit:IsOverchargePaused()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitIsOverchargePaused_LuaFuncDef();

  /**
   * Publishes `Unit:SetOverchargePaused(flag)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitSetOverchargePaused_LuaFuncDef();

  /**
   * Publishes `Unit:IsCapturable()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitIsCapturable_LuaFuncDef();

  /**
   * Publishes `Unit:SetCapturable(flag)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitSetCapturable_LuaFuncDef();

  /**
   * Publishes `Unit:GetVelocity() -> x,y,z` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetVelocity_LuaFuncDef();

  /**
   * Publishes `Unit:GetStat(name[, defaultValue])` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetStat_LuaFuncDef();

  /**
   * Publishes `Unit:GetNavigator()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetNavigator_LuaFuncDef();

  /**
   * Publishes `Unit:IsMoving()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitIsMoving_LuaFuncDef();

  /**
   * Publishes `Unit:IsMobile()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitIsMobile_LuaFuncDef();
  CScrLuaInitForm* func_UnitCanPathToRect_LuaFuncDef();

  /**
   * Publishes `Unit:CanPathTo(goal)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitCanPathTo_LuaFuncDef();

  /**
   * Publishes `Unit:GetCurrentLayer()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetCurrentLayer_LuaFuncDef();

  /**
   * Publishes the `Unit:RecoilImpulse(x, y, z)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitRecoilImpulse_LuaFuncDef();

  /**
   * Publishes `Unit:RevertCollisionShape()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitRevertCollisionShape_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetBreakOffDistanceMult_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetBreakOffTriggerMult_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetTurnMult_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetAccMult_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetSpeedMult_LuaFuncDef();
  CScrLuaInitForm* func_UnitRevertElevation_LuaFuncDef();

  /**
   * Publishes the `Unit:GiveNukeSiloAmmo(num)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGiveNukeSiloAmmo_LuaFuncDef();

  /**
   * Publishes the `Unit:GetCurrentMoveLocation()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetCurrentMoveLocation_LuaFuncDef();

  /**
   * Publishes the `Unit:PrintCommandQueue()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitPrintCommandQueue_LuaFuncDef();

  /**
   * Publishes the `Unit:GetCommandQueue()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetCommandQueue_LuaFuncDef();

  /**
   * Publishes the `Unit:MeleeWarpAdjacentToTarget(target)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitMeleeWarpAdjacentToTarget_LuaFuncDef();

  /**
   * Publishes the `Unit:HasMeleeSpaceAroundTarget(target)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitHasMeleeSpaceAroundTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetCustomName_LuaFuncDef();

  /**
   * Publishes the `Unit:AddUnitToStorage(storedUnit)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitAddUnitToStorage_LuaFuncDef();

  /**
   * Publishes the `Unit:HasValidTeleportDest()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitHasValidTeleportDest_LuaFuncDef();

  /**
   * Publishes the `Unit:GetTransportFerryBeacon()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetTransportFerryBeacon_LuaFuncDef();

  /**
   * Publishes the `Unit:GetGuards()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetGuards_LuaFuncDef();

  /**
   * Publishes the `Unit:GetGuardedUnit()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetGuardedUnit_LuaFuncDef();
  void func_NotifyUpgrade_LuaFuncDef();

  /**
   * Publishes `Unit:GetWorkProgress()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetWorkProgress_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetWorkProgress_LuaFuncDef();

  /**
   * Publishes `Unit:SetStat(name, value)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitSetStat_LuaFuncDef();

  /**
   * Publishes the `Unit:RemoveNukeSiloAmmo(num)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitRemoveNukeSiloAmmo_LuaFuncDef();

  /**
   * Publishes the `Unit:GetNukeSiloAmmoCount()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetNukeSiloAmmoCount_LuaFuncDef();

  /**
   * Publishes the `Unit:GiveTacticalSiloAmmo(num)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGiveTacticalSiloAmmo_LuaFuncDef();

  /**
   * Publishes the `Unit:RemoveTacticalSiloAmmo(num)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitRemoveTacticalSiloAmmo_LuaFuncDef();

  /**
   * Publishes the `Unit:GetTacticalSiloAmmoCount()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetTacticalSiloAmmoCount_LuaFuncDef();
  CScrLuaInitForm* func_CreateUnit_LuaFuncDef();
  CScrLuaInitForm* func_CreateUnitHPR_LuaFuncDef();
  CScrLuaInitForm* func_CreateUnit2_LuaFuncDef();
  CScrLuaInitForm* func_UnitCanBuild_LuaFuncDef();

  /**
   * Publishes `Unit:GetRallyPoint()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetRallyPoint_LuaFuncDef();

  /**
   * Publishes `Unit:GetFuelUseTime()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetFuelUseTime_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetFuelUseTime_LuaFuncDef();

  /**
   * Publishes `Unit:GetFuelRatio()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetFuelRatio_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetFuelRatio_LuaFuncDef();
  CScrLuaInitForm* func_UnitSetShieldRatio_LuaFuncDef();

  /**
   * Publishes `Unit:GetShieldRatio()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetShieldRatio_LuaFuncDef();

  /**
   * Publishes `Unit:GetBlip(armyIndex)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitGetBlip_LuaFuncDef();

  /**
   * Publishes `Unit:TransportHasSpaceFor(target)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitTransportHasSpaceFor_LuaFuncDef();

  /**
   * Publishes `Unit:TransportHasAvailableStorage()` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitTransportHasAvailableStorage_LuaFuncDef();

  /**
   * Publishes `Unit:TransportDetachAllUnits(destroySomeUnits)` Lua binder
   * definition.
   */
  CScrLuaInitForm* func_UnitTransportDetachAllUnits_LuaFuncDef();

  /**
   * Publishes `Unit:ShowBone(self,bone,affectChildren)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitShowBone_LuaFuncDef();

  /**
   * Publishes `Unit:HideBone(self,bone,affectChildren)` Lua binder definition.
   */
  CScrLuaInitForm* func_UnitHideBone_LuaFuncDef();
  CScrLuaInitForm* func_CUnitScriptTaskGetUnit_LuaFuncDef();
  CScrLuaInitForm* func_CUnitScriptTaskSetAIResult_LuaFuncDef();
  CScrLuaInitForm* func_LUnitMove_LuaFuncDef();
  CScrLuaInitForm* func_LUnitMoveNear_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CUnitScriptTaskGetUnit_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CUnitScriptTaskGetUnit_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CUnitScriptTaskSetAIResult_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CUnitScriptTaskSetAIResult_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_LUnitMove_LuaFuncDef`.
   */
  CScrLuaInitForm* register_LUnitMove_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_LUnitMoveNear_LuaFuncDef`.
   */
  CScrLuaInitForm* register_LUnitMoveNear_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetUnitId_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetCreator_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetCargo_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitAlterArmor_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetArmorMult_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitClearFocusEntity_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetFocusEntity_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetFocusUnit_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetWeapon_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetWeaponCount_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetTargetEntity_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetHealth_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetAttacker_LuaFuncDef();

  CScrLuaInitForm* register_UnitEnableManipulators_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitKillManipulator_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitKillManipulators_LuaFuncDef();

  CScrLuaInitForm* register_UnitScaleGetBuiltEmitter_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetStrategicUnderlay_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitIsUnitState_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitIsIdleState_LuaFuncDef();

  CScrLuaInitForm* register_UnitIsStunned_LuaFuncDef();

  CScrLuaInitForm* register_UnitIsBeingBuilt_LuaFuncDef();

  CScrLuaInitForm* register_UnitIsPaused_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetPaused_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetConsumptionActive_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetProductionActive_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetBusy_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetBlockCommandQueue_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetImmobile_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetStunned_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetUnSelectable_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetDoNotTarget_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetUnitState_LuaFuncDef();

  CScrLuaInitForm* register_UnitStopSiloBuild_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetIsValidTarget_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitIsValidTarget_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetNumBuildOrders_LuaFuncDef();

  CScrLuaInitForm* register_UnitCalculateWorldPositionFromRelative_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetScriptBit_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetScriptBit_LuaFuncDef();

  CScrLuaInitForm* register_UnitToggleScriptBit_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitToggleFireState_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetFireState_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetFireState_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetAutoMode_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitAddBuildRestriction_LuaFuncDef();

  void register_UnitRemoveBuildRestriction_LuaFuncDef();

  CScrLuaInitForm* register_UnitRestoreBuildRestrictions_LuaFuncDef();

  void register_UnitAddCommandCap_LuaFuncDef();

  CScrLuaInitForm* register_UnitRemoveCommandCap_LuaFuncDef();

  CScrLuaInitForm* register_UnitRestoreCommandCaps_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitTestCommandCaps_LuaFuncDef();

  CScrLuaInitForm* register_UnitAddToggleCap_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitRemoveToggleCap_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitRestoreToggleCaps_LuaFuncDef();

  CScrLuaInitForm* register_UnitTestToggleCaps_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetRegenRate_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitRevertRegenRate();

  CScrLuaInitForm* register_UnitSetReclaimable_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetCapturable_LuaFuncDef();

  CScrLuaInitForm* register_UnitIsCapturable_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetOverchargePaused_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitIsOverchargePaused_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetBuildRate_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetBuildRate_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetConsumptionPerSecondEnergy_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetConsumptionPerSecondMass_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetProductionPerSecondEnergy_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetProductionPerSecondMass_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetConsumptionPerSecondEnergy_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetConsumptionPerSecondMass_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetProductionPerSecondEnergy_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetProductionPerSecondMass_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetResourceConsumed_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetElevation_LuaFuncDef();

  CScrLuaInitForm* register_UnitRevertElevation_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetSpeedMult_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetAccMult_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetTurnMult_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetBreakOffTriggerMult_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetBreakOffDistanceMult_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitRevertCollisionShape_LuaFuncDef();

  CScrLuaInitForm* register_UnitRecoilImpulse_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetCurrentLayer_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitCanPathTo_LuaFuncDef();

  CScrLuaInitForm* register_UnitCanPathToRect_LuaFuncDef();

  CScrLuaInitForm* register_UnitIsMobile_LuaFuncDef();

  CScrLuaInitForm* register_UnitIsMoving_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetNavigator_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetVelocity_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetStat_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetStat_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetWorkProgress_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetWorkProgress_LuaFuncDef();

  void register_NotifyUpgrade_LuaFuncDef();

  CScrLuaInitForm* register_UserGetGuardedUnit_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetGuards_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetTransportFerryBeacon_LuaFuncDef();

  CScrLuaInitForm* register_UnitHasValidTeleportDest_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitAddUnitToStorage_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetCustomName_LuaFuncDef();

  CScrLuaInitForm* register_UnitHasMeleeSpaceAroundTarget_LuaFuncDef();

  CScrLuaInitForm* register_UnitMeleeWarpAdjacentToTarget_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetCommandQueue_LuaFuncDef();

  CScrLuaInitForm* register_UnitPrintCommandQueue_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetCurrentMoveLocation_LuaFuncDef();

  CScrLuaInitForm* register_UnitGiveNukeSiloAmmo_LuaFuncDef();

  CScrLuaInitForm* register_UnitRemoveNukeSiloAmmo_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetNukeSiloAmmoCount_LuaFuncDef();

  CScrLuaInitForm* register_UnitGiveTacticalSiloAmmo_LuaFuncDef();

  CScrLuaInitForm* register_UnitRemoveTacticalSiloAmmo_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetTacticalSiloAmmoCount_LuaFuncDef();

  CScrLuaInitForm* j_func_CreateUnit_LuaFuncDef();

  CScrLuaInitForm* j_func_CreateUnitHPR_LuaFuncDef();

  CScrLuaInitForm* j_func_CreateUnit2_LuaFuncDef();

  CScrLuaInitForm* register_UnitCanBuild_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetRallyPoint_LuaFuncDef();

  CScrLuaInitForm* register_UserGetFuelUseTime_LuaFuncDef();

  CScrLuaInitForm* register_UnitSetFuelUseTime_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetFuelRatio_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetFuelRatio_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitSetShieldRatio_LuaFuncDef();

  CScrLuaInitForm* register_UnitGetShieldRatio_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitGetBlip_LuaFuncDef();

  CScrLuaInitForm* register_UnitTransportHasSpaceFor_LuaFuncDef();

  CScrLuaInitForm* register_UnitTransportHasAvailableStorage_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_UnitTransportDetachAllUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitTransportDetachAllUnits_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitShowBone_LuaFuncDef();

  CScrLuaInitForm* j_func_UnitHideBone_LuaFuncDef();
} // namespace moho
