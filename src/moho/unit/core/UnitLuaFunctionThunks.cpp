// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitLuaFunctionThunks.h"

#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardUnitLuaThunk() noexcept
  {
    return Target();
  }

  template <void (*Target)()>
  void ForwardUnitLuaThunkVoid() noexcept
  {
    Target();
  }

  struct UnitLuaFunctionThunksBootstrap
  {
    UnitLuaFunctionThunksBootstrap()
    {
      (void)moho::j_func_CUnitScriptTaskGetUnit_LuaFuncDef();
      (void)moho::j_func_CUnitScriptTaskSetAIResult_LuaFuncDef();
      (void)moho::register_LUnitMove_LuaFuncDef();
      (void)moho::register_LUnitMoveNear_LuaFuncDef();
      (void)moho::j_func_UnitGetUnitId_LuaFuncDef();
      (void)moho::register_UnitSetCreator_LuaFuncDef();
      (void)moho::register_UnitGetCargo_LuaFuncDef();
      (void)moho::j_func_UnitAlterArmor_LuaFuncDef();
      (void)moho::register_UnitGetArmorMult_LuaFuncDef();
      (void)moho::j_func_UnitClearFocusEntity_LuaFuncDef();
      (void)moho::j_func_UnitSetFocusEntity_LuaFuncDef();
      (void)moho::register_UnitGetFocusUnit_LuaFuncDef();
      (void)moho::register_UnitGetWeapon_LuaFuncDef();
      (void)moho::j_func_UnitGetWeaponCount_LuaFuncDef();
      (void)moho::register_UnitGetTargetEntity_LuaFuncDef();
      (void)moho::j_func_UnitGetHealth_LuaFuncDef();
      (void)moho::j_func_UnitGetAttacker_LuaFuncDef();
      (void)moho::register_UnitEnableManipulators_LuaFuncDef();
      (void)moho::j_func_UnitKillManipulator_LuaFuncDef();
      (void)moho::j_func_UnitKillManipulators_LuaFuncDef();
      (void)moho::register_UnitScaleGetBuiltEmitter_LuaFuncDef();
      (void)moho::register_UnitSetStrategicUnderlay_LuaFuncDef();
      (void)moho::j_func_UnitIsUnitState_LuaFuncDef();
      (void)moho::j_func_UnitIsIdleState_LuaFuncDef();
      (void)moho::register_UnitIsStunned_LuaFuncDef();
      (void)moho::register_UnitIsBeingBuilt_LuaFuncDef();
      (void)moho::register_UnitIsPaused_LuaFuncDef();
      (void)moho::j_func_UnitSetPaused_LuaFuncDef();
      (void)moho::j_func_UnitSetConsumptionActive_LuaFuncDef();
      (void)moho::register_UnitSetProductionActive_LuaFuncDef();
      (void)moho::register_UnitSetBusy_LuaFuncDef();
      (void)moho::register_UnitSetBlockCommandQueue_LuaFuncDef();
      (void)moho::register_UnitSetImmobile_LuaFuncDef();
      (void)moho::j_func_UnitSetStunned_LuaFuncDef();
      (void)moho::register_UnitSetUnSelectable_LuaFuncDef();
      (void)moho::register_UnitSetDoNotTarget_LuaFuncDef();
      (void)moho::register_UnitSetUnitState_LuaFuncDef();
      (void)moho::register_UnitStopSiloBuild_LuaFuncDef();
      (void)moho::register_UnitSetIsValidTarget_LuaFuncDef();
      (void)moho::j_func_UnitIsValidTarget_LuaFuncDef();
      (void)moho::j_func_UnitGetNumBuildOrders_LuaFuncDef();
      (void)moho::register_UnitCalculateWorldPositionFromRelative_LuaFuncDef();
      (void)moho::register_UnitGetScriptBit_LuaFuncDef();
      (void)moho::j_func_UnitSetScriptBit_LuaFuncDef();
      (void)moho::register_UnitToggleScriptBit_LuaFuncDef();
      (void)moho::j_func_UnitToggleFireState_LuaFuncDef();
      (void)moho::register_UnitSetFireState_LuaFuncDef();
      (void)moho::register_UnitGetFireState_LuaFuncDef();
      (void)moho::register_UnitSetAutoMode_LuaFuncDef();
      (void)moho::j_func_UnitAddBuildRestriction_LuaFuncDef();
      moho::register_UnitRemoveBuildRestriction_LuaFuncDef();
      (void)moho::register_UnitRestoreBuildRestrictions_LuaFuncDef();
      moho::register_UnitAddCommandCap_LuaFuncDef();
      (void)moho::register_UnitRemoveCommandCap_LuaFuncDef();
      (void)moho::register_UnitRestoreCommandCaps_LuaFuncDef();
      (void)moho::j_func_UnitTestCommandCaps_LuaFuncDef();
      (void)moho::register_UnitAddToggleCap_LuaFuncDef();
      (void)moho::j_func_UnitRemoveToggleCap_LuaFuncDef();
      (void)moho::j_func_UnitRestoreToggleCaps_LuaFuncDef();
      (void)moho::register_UnitTestToggleCaps_LuaFuncDef();
      (void)moho::register_UnitSetRegenRate_LuaFuncDef();
      (void)moho::j_func_UnitRevertRegenRate();
      (void)moho::register_UnitSetReclaimable_LuaFuncDef();
      (void)moho::register_UnitSetCapturable_LuaFuncDef();
      (void)moho::register_UnitIsCapturable_LuaFuncDef();
      (void)moho::j_func_UnitSetOverchargePaused_LuaFuncDef();
      (void)moho::j_func_UnitIsOverchargePaused_LuaFuncDef();
      (void)moho::register_UnitSetBuildRate_LuaFuncDef();
      (void)moho::register_UnitGetBuildRate_LuaFuncDef();
      (void)moho::register_UnitSetConsumptionPerSecondEnergy_LuaFuncDef();
      (void)moho::j_func_UnitSetConsumptionPerSecondMass_LuaFuncDef();
      (void)moho::register_UnitSetProductionPerSecondEnergy_LuaFuncDef();
      (void)moho::register_UnitSetProductionPerSecondMass_LuaFuncDef();
      (void)moho::j_func_UnitGetConsumptionPerSecondEnergy_LuaFuncDef();
      (void)moho::register_UnitGetConsumptionPerSecondMass_LuaFuncDef();
      (void)moho::j_func_UnitGetProductionPerSecondEnergy_LuaFuncDef();
      (void)moho::j_func_UnitGetProductionPerSecondMass_LuaFuncDef();
      (void)moho::register_UnitGetResourceConsumed_LuaFuncDef();
      (void)moho::register_UnitSetElevation_LuaFuncDef();
      (void)moho::register_UnitRevertElevation_LuaFuncDef();
      (void)moho::register_UnitSetSpeedMult_LuaFuncDef();
      (void)moho::register_UnitSetAccMult_LuaFuncDef();
      (void)moho::j_func_UnitSetTurnMult_LuaFuncDef();
      (void)moho::j_func_UnitSetBreakOffTriggerMult_LuaFuncDef();
      (void)moho::j_func_UnitSetBreakOffDistanceMult_LuaFuncDef();
      (void)moho::j_func_UnitRevertCollisionShape_LuaFuncDef();
      (void)moho::register_UnitRecoilImpulse_LuaFuncDef();
      (void)moho::register_UnitGetCurrentLayer_LuaFuncDef();
      (void)moho::j_func_UnitCanPathTo_LuaFuncDef();
      (void)moho::register_UnitCanPathToRect_LuaFuncDef();
      (void)moho::register_UnitIsMobile_LuaFuncDef();
      (void)moho::register_UnitIsMoving_LuaFuncDef();
      (void)moho::register_UnitGetNavigator_LuaFuncDef();
      (void)moho::j_func_UnitGetVelocity_LuaFuncDef();
      (void)moho::j_func_UnitGetStat_LuaFuncDef();
      (void)moho::register_UnitSetStat_LuaFuncDef();
      (void)moho::register_UnitSetWorkProgress_LuaFuncDef();
      (void)moho::register_UnitGetWorkProgress_LuaFuncDef();
      moho::register_NotifyUpgrade_LuaFuncDef();
      (void)moho::register_UserGetGuardedUnit_LuaFuncDef();
      (void)moho::j_func_UnitGetGuards_LuaFuncDef();
      (void)moho::register_UnitGetTransportFerryBeacon_LuaFuncDef();
      (void)moho::register_UnitHasValidTeleportDest_LuaFuncDef();
      (void)moho::j_func_UnitAddUnitToStorage_LuaFuncDef();
      (void)moho::register_UnitSetCustomName_LuaFuncDef();
      (void)moho::register_UnitHasMeleeSpaceAroundTarget_LuaFuncDef();
      (void)moho::register_UnitMeleeWarpAdjacentToTarget_LuaFuncDef();
      (void)moho::register_UnitGetCommandQueue_LuaFuncDef();
      (void)moho::register_UnitPrintCommandQueue_LuaFuncDef();
      (void)moho::j_func_UnitGetCurrentMoveLocation_LuaFuncDef();
      (void)moho::register_UnitGiveNukeSiloAmmo_LuaFuncDef();
      (void)moho::register_UnitRemoveNukeSiloAmmo_LuaFuncDef();
      (void)moho::j_func_UnitGetNukeSiloAmmoCount_LuaFuncDef();
      (void)moho::register_UnitGiveTacticalSiloAmmo_LuaFuncDef();
      (void)moho::register_UnitRemoveTacticalSiloAmmo_LuaFuncDef();
      (void)moho::j_func_UnitGetTacticalSiloAmmoCount_LuaFuncDef();
      (void)moho::j_func_CreateUnit_LuaFuncDef();
      (void)moho::j_func_CreateUnitHPR_LuaFuncDef();
      (void)moho::j_func_CreateUnit2_LuaFuncDef();
      (void)moho::register_UnitCanBuild_LuaFuncDef();
      (void)moho::j_func_UnitGetRallyPoint_LuaFuncDef();
      (void)moho::register_UserGetFuelUseTime_LuaFuncDef();
      (void)moho::register_UnitSetFuelUseTime_LuaFuncDef();
      (void)moho::register_UnitGetFuelRatio_LuaFuncDef();
      (void)moho::j_func_UnitSetFuelRatio_LuaFuncDef();
      (void)moho::j_func_UnitSetShieldRatio_LuaFuncDef();
      (void)moho::register_UnitGetShieldRatio_LuaFuncDef();
      (void)moho::j_func_UnitGetBlip_LuaFuncDef();
      (void)moho::register_UnitTransportHasSpaceFor_LuaFuncDef();
      (void)moho::register_UnitTransportHasAvailableStorage_LuaFuncDef();
      (void)moho::register_UnitTransportDetachAllUnits_LuaFuncDef();
      (void)moho::j_func_UnitShowBone_LuaFuncDef();
      (void)moho::j_func_UnitHideBone_LuaFuncDef();
    }
  };

  [[maybe_unused]] UnitLuaFunctionThunksBootstrap gUnitLuaFunctionThunksBootstrap;
} // namespace

namespace moho
{
  /**
   * Forwards the startup thunk to `func_CUnitScriptTaskGetUnit_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CUnitScriptTaskGetUnit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_CUnitScriptTaskGetUnit_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CUnitScriptTaskSetAIResult_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CUnitScriptTaskSetAIResult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_CUnitScriptTaskSetAIResult_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_LUnitMove_LuaFuncDef`.
   */
  CScrLuaInitForm* register_LUnitMove_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_LUnitMove_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_LUnitMoveNear_LuaFuncDef`.
   */
  CScrLuaInitForm* register_LUnitMoveNear_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_LUnitMoveNear_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetUnitId_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetUnitId_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetCreator_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetCreator_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetCargo_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetCargo_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitAlterArmor_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitAlterArmor_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetArmorMult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetArmorMult_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitClearFocusEntity_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitClearFocusEntity_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetFocusEntity_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetFocusEntity_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetFocusUnit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetFocusUnit_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetWeapon_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetWeapon_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetWeaponCount_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetWeaponCount_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetTargetEntity_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetTargetEntity_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetHealth_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetHealth_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetAttacker_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetAttacker_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitEnableManipulators_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitEnableManipulators_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitKillManipulator_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitKillManipulator_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitKillManipulators_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitKillManipulators_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitScaleGetBuiltEmitter_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitScaleGetBuiltEmitter_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetStrategicUnderlay_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetStrategicUnderlay_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitIsUnitState_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsUnitState_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitIsIdleState_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsIdleState_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitIsStunned_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsStunned_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitIsBeingBuilt_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsBeingBuilt_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitIsPaused_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsPaused_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetPaused_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetPaused_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetConsumptionActive_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetConsumptionActive_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetProductionActive_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetProductionActive_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetBusy_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetBusy_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetBlockCommandQueue_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetBlockCommandQueue_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetImmobile_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetImmobile_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetStunned_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetStunned_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetUnSelectable_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetUnSelectable_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetDoNotTarget_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetDoNotTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetUnitState_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetUnitState_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitStopSiloBuild_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitStopSiloBuild_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetIsValidTarget_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetIsValidTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitIsValidTarget_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsValidTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetNumBuildOrders_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetNumBuildOrders_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitCalculateWorldPositionFromRelative_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitCalculateWorldPositionFromRelative_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetScriptBit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetScriptBit_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetScriptBit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetScriptBit_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitToggleScriptBit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitToggleScriptBit_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitToggleFireState_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitToggleFireState_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetFireState_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetFireState_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetFireState_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetFireState_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetAutoMode_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetAutoMode_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitAddBuildRestriction_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitAddBuildRestriction_LuaFuncDef>();
  }

  void register_UnitRemoveBuildRestriction_LuaFuncDef()
  {
    (void)ForwardUnitLuaThunk<&func_UnitRemoveBuildRestriction_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRestoreBuildRestrictions_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRestoreBuildRestrictions_LuaFuncDef>();
  }

  void register_UnitAddCommandCap_LuaFuncDef()
  {
    (void)ForwardUnitLuaThunk<&func_UnitAddCommandCap_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRemoveCommandCap_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRemoveCommandCap_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRestoreCommandCaps_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRestoreCommandCaps_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitTestCommandCaps_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitTestCommandCaps_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitAddToggleCap_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitAddToggleCap_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitRemoveToggleCap_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRemoveToggleCap_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitRestoreToggleCaps_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRestoreToggleCaps_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitTestToggleCaps_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitTestToggleCaps_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetRegenRate_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetRegenRate_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitRevertRegenRate()
  {
    return ForwardUnitLuaThunk<&func_UnitRevertRegenRate_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetReclaimable_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetReclaimable_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetCapturable_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetCapturable_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitIsCapturable_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsCapturable_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetOverchargePaused_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetOverchargePaused_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitIsOverchargePaused_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsOverchargePaused_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetBuildRate_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetBuildRate_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetBuildRate_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetBuildRate_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetConsumptionPerSecondEnergy_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetConsumptionPerSecondEnergy_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetConsumptionPerSecondMass_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetConsumptionPerSecondMass_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetProductionPerSecondEnergy_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetProductionPerSecondEnergy_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetProductionPerSecondMass_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetProductionPerSecondMass_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetConsumptionPerSecondEnergy_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetConsumptionPerSecondEnergy_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetConsumptionPerSecondMass_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetConsumptionPerSecondMass_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetProductionPerSecondEnergy_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetProductionPerSecondEnergy_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetProductionPerSecondMass_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetProductionPerSecondMass_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetResourceConsumed_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetResourceConsumed_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetElevation_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetElevation_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRevertElevation_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRevertElevation_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetSpeedMult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetSpeedMult_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetAccMult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetAccMult_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetTurnMult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetTurnMult_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetBreakOffTriggerMult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetBreakOffTriggerMult_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetBreakOffDistanceMult_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetBreakOffDistanceMult_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitRevertCollisionShape_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRevertCollisionShape_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRecoilImpulse_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRecoilImpulse_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetCurrentLayer_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetCurrentLayer_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitCanPathTo_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitCanPathTo_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitCanPathToRect_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitCanPathToRect_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitIsMobile_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsMobile_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitIsMoving_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitIsMoving_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetNavigator_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetNavigator_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetVelocity_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetVelocity_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetStat_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetStat_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetStat_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetStat_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetWorkProgress_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetWorkProgress_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetWorkProgress_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetWorkProgress_LuaFuncDef>();
  }

  void register_NotifyUpgrade_LuaFuncDef()
  {
    ForwardUnitLuaThunkVoid<&func_NotifyUpgrade_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UserGetGuardedUnit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetGuardedUnit_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetGuards_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetGuards_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetTransportFerryBeacon_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetTransportFerryBeacon_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitHasValidTeleportDest_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitHasValidTeleportDest_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitAddUnitToStorage_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitAddUnitToStorage_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetCustomName_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetCustomName_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitHasMeleeSpaceAroundTarget_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitHasMeleeSpaceAroundTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitMeleeWarpAdjacentToTarget_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitMeleeWarpAdjacentToTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetCommandQueue_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetCommandQueue_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitPrintCommandQueue_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitPrintCommandQueue_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetCurrentMoveLocation_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetCurrentMoveLocation_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGiveNukeSiloAmmo_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGiveNukeSiloAmmo_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRemoveNukeSiloAmmo_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRemoveNukeSiloAmmo_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetNukeSiloAmmoCount_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetNukeSiloAmmoCount_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGiveTacticalSiloAmmo_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGiveTacticalSiloAmmo_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitRemoveTacticalSiloAmmo_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitRemoveTacticalSiloAmmo_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetTacticalSiloAmmoCount_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetTacticalSiloAmmoCount_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_CreateUnit_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_CreateUnit_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_CreateUnitHPR_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_CreateUnitHPR_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_CreateUnit2_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_CreateUnit2_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitCanBuild_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitCanBuild_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetRallyPoint_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetRallyPoint_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UserGetFuelUseTime_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetFuelUseTime_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitSetFuelUseTime_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetFuelUseTime_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetFuelRatio_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetFuelRatio_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetFuelRatio_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetFuelRatio_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitSetShieldRatio_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitSetShieldRatio_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitGetShieldRatio_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetShieldRatio_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitGetBlip_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitGetBlip_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitTransportHasSpaceFor_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitTransportHasSpaceFor_LuaFuncDef>();
  }

  CScrLuaInitForm* register_UnitTransportHasAvailableStorage_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitTransportHasAvailableStorage_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_UnitTransportDetachAllUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitTransportDetachAllUnits_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitTransportDetachAllUnits_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitShowBone_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitShowBone_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_UnitHideBone_LuaFuncDef()
  {
    return ForwardUnitLuaThunk<&func_UnitHideBone_LuaFuncDef>();
  }
} // namespace moho
