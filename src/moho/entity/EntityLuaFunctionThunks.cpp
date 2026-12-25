// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardEntityLuaThunk() noexcept
  {
    return Target();
  }
} // namespace

namespace moho
{
  CScrLuaInitForm* func_EntityCreateProjectile_LuaFuncDef();
  CScrLuaInitForm* func_EntityCreateProjectileAtBone_LuaFuncDef();
  CScrLuaInitForm* func_EntityShakeCamera_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetAIBrain_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetBlueprint_LuaFuncDef();
  CScrLuaInitForm* func_GetBlueprintSim_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetArmy_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetBoneDirection_LuaFuncDef();
  CScrLuaInitForm* func_EntityIsValidBone_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetBoneCount_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetBoneName_LuaFuncDef();
  CScrLuaInitForm* func_EntityRequestRefreshUI_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetEntityId_LuaFuncDef();
  CScrLuaInitForm* func_EntityAttachTo_LuaFuncDef();
  CScrLuaInitForm* func_EntityAttachBoneTo_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetParentOffset_LuaFuncDef();
  CScrLuaInitForm* func_EntityDetachFrom_LuaFuncDef();
  CScrLuaInitForm* func_EntityDetachAll_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetParent_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetCollisionExtents_LuaFuncDef();
  CScrLuaInitForm* func_EntityPlaySound_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetAmbientSound_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetFractionComplete_LuaFuncDef();
  CScrLuaInitForm* func_EntityAdjustHealth_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetHealth_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetMaxHealth_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetHealth_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetMaxHealth_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetVizToFocusPlayer_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetVizToEnemies_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetVizToAllies_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetVizToNeutrals_LuaFuncDef();
  CScrLuaInitForm* func_EntityIsIntelEnabled_LuaFuncDef();
  CScrLuaInitForm* func_EntityEnableIntel_LuaFuncDef();
  CScrLuaInitForm* func_EntityDisableIntel_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetIntelRadius_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetIntelRadius_LuaFuncDef();
  CScrLuaInitForm* func_EntityInitIntel_LuaFuncDef();
  CScrLuaInitForm* func_EntityAddShooter_LuaFuncDef();
  CScrLuaInitForm* func_EntityRemoveShooter_LuaFuncDef();
  CScrLuaInitForm* func_EntityReachedMaxShooters_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetCollisionShape_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetOrientation_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetOrientation_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetHeading_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetPosition_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetPosition_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetPositionXYZ_LuaFuncDef();
  CScrLuaInitForm* func_EntityAddLocalImpulse_LuaFuncDef();
  CScrLuaInitForm* func_EntityAddWorldImpulse_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetMesh_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetDrawScale_LuaFuncDef();
  CScrLuaInitForm* func_EntityGetScale_LuaFuncDef();
  CScrLuaInitForm* func_EntitySetScale_LuaFuncDef();
  CScrLuaInitForm* func_EntityAddManualScroller_LuaFuncDef();
  CScrLuaInitForm* func_EntityAddThreadScroller_LuaFuncDef();
  CScrLuaInitForm* func_EntityAddPingPongScroller_LuaFuncDef();
  CScrLuaInitForm* func_EntityRemoveScroller_LuaFuncDef();
  CScrLuaInitForm* func_EntityDestroy_LuaFuncDef();
  CScrLuaInitForm* func_EntityBeenDestroyed_LuaFuncDef();
  CScrLuaInitForm* func_EntityKill_LuaFuncDef();
  CScrLuaInitForm* func__c_CreateEntity_LuaFuncDef();
  CScrLuaInitForm* func_EntityFallDown_LuaFuncDef();
  CScrLuaInitForm* func_MotorFallDownWhack_LuaFuncDef();
  CScrLuaInitForm* func_EntitySinkAway_LuaFuncDef();

  CScrLuaInitForm* register_EntityCreateProjectile_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityCreateProjectile_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityCreateProjectileAtBone_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityCreateProjectileAtBone_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityShakeCamera_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityShakeCamera_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetAIBrain_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetAIBrain_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetBlueprint_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetBlueprint_LuaFuncDef>();
  }

  CScrLuaInitForm* register_GetBlueprintSim_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_GetBlueprintSim_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetArmy_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetArmy_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetBoneDirection_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetBoneDirection_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityIsValidBone_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityIsValidBone_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetBoneCount_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetBoneCount_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetBoneName_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetBoneName_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityRequestRefreshUI_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityRequestRefreshUI_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetEntityId_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetEntityId_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAttachTo_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAttachTo_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAttachBoneTo_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAttachBoneTo_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetParentOffset_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetParentOffset_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityDetachFrom_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityDetachFrom_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityDetachAll_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityDetachAll_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetParent_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetParent_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetCollisionExtents_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetCollisionExtents_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityPlaySound_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityPlaySound_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetAmbientSound_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetAmbientSound_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetFractionComplete_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetFractionComplete_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAdjustHealth_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAdjustHealth_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetHealth_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetHealth_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetMaxHealth_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetMaxHealth_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetHealth_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetHealth_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetMaxHealth_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetMaxHealth_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetVizToFocusPlayer_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetVizToFocusPlayer_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetVizToEnemies_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetVizToEnemies_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetVizToAllies_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetVizToAllies_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetVizToNeutrals_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetVizToNeutrals_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityIsIntelEnabled_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityIsIntelEnabled_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityEnableIntel_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityEnableIntel_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityDisableIntel_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityDisableIntel_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetIntelRadius_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetIntelRadius_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetIntelRadius_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetIntelRadius_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityInitIntel_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityInitIntel_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAddShooter_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAddShooter_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityRemoveShooter_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityRemoveShooter_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityReachedMaxShooters_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityReachedMaxShooters_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetCollisionShape_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetCollisionShape_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetOrientation_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetOrientation_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetOrientation_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetOrientation_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetHeading_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetHeading_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetPosition_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetPosition_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetPosition_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetPosition_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetPositionXYZ_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetPositionXYZ_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAddLocalImpulse_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAddLocalImpulse_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAddWorldImpulse_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAddWorldImpulse_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetMesh_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetMesh_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetDrawScale_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetDrawScale_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityGetScale_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityGetScale_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntitySetScale_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySetScale_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAddManualScroller_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAddManualScroller_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAddThreadScroller_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAddThreadScroller_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityAddPingPongScroller_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityAddPingPongScroller_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityRemoveScroller_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityRemoveScroller_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityDestroy_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityDestroy_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityBeenDestroyed_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityBeenDestroyed_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityKill_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityKill_LuaFuncDef>();
  }

  CScrLuaInitForm* register__c_CreateEntity_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func__c_CreateEntity_LuaFuncDef>();
  }

  CScrLuaInitForm* register_EntityFallDown_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntityFallDown_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_MotorFallDownWhack_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_MotorFallDownWhack_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_EntitySinkAway_LuaFuncDef()
  {
    return ForwardEntityLuaThunk<&func_EntitySinkAway_LuaFuncDef>();
  }
} // namespace moho

namespace
{
  struct EntityLuaFunctionThunksBootstrap
  {
    EntityLuaFunctionThunksBootstrap()
    {
      (void)moho::register_EntityCreateProjectile_LuaFuncDef();
      (void)moho::register_EntityCreateProjectileAtBone_LuaFuncDef();
      (void)moho::register_EntityShakeCamera_LuaFuncDef();
      (void)moho::register_EntityGetAIBrain_LuaFuncDef();
      (void)moho::register_EntityGetBlueprint_LuaFuncDef();
      (void)moho::register_GetBlueprintSim_LuaFuncDef();
      (void)moho::register_EntityGetArmy_LuaFuncDef();
      (void)moho::register_EntityGetBoneDirection_LuaFuncDef();
      (void)moho::register_EntityIsValidBone_LuaFuncDef();
      (void)moho::register_EntityGetBoneCount_LuaFuncDef();
      (void)moho::register_EntityGetBoneName_LuaFuncDef();
      (void)moho::register_EntityRequestRefreshUI_LuaFuncDef();
      (void)moho::register_EntityGetEntityId_LuaFuncDef();
      (void)moho::register_EntityAttachTo_LuaFuncDef();
      (void)moho::register_EntityAttachBoneTo_LuaFuncDef();
      (void)moho::register_EntitySetParentOffset_LuaFuncDef();
      (void)moho::register_EntityDetachFrom_LuaFuncDef();
      (void)moho::register_EntityDetachAll_LuaFuncDef();
      (void)moho::register_EntityGetParent_LuaFuncDef();
      (void)moho::register_EntityGetCollisionExtents_LuaFuncDef();
      (void)moho::register_EntityPlaySound_LuaFuncDef();
      (void)moho::register_EntitySetAmbientSound_LuaFuncDef();
      (void)moho::register_EntityGetFractionComplete_LuaFuncDef();
      (void)moho::register_EntityAdjustHealth_LuaFuncDef();
      (void)moho::register_EntityGetHealth_LuaFuncDef();
      (void)moho::register_EntityGetMaxHealth_LuaFuncDef();
      (void)moho::register_EntitySetHealth_LuaFuncDef();
      (void)moho::register_EntitySetMaxHealth_LuaFuncDef();
      (void)moho::register_EntitySetVizToFocusPlayer_LuaFuncDef();
      (void)moho::register_EntitySetVizToEnemies_LuaFuncDef();
      (void)moho::register_EntitySetVizToAllies_LuaFuncDef();
      (void)moho::register_EntitySetVizToNeutrals_LuaFuncDef();
      (void)moho::register_EntityIsIntelEnabled_LuaFuncDef();
      (void)moho::register_EntityEnableIntel_LuaFuncDef();
      (void)moho::register_EntityDisableIntel_LuaFuncDef();
      (void)moho::register_EntitySetIntelRadius_LuaFuncDef();
      (void)moho::register_EntityGetIntelRadius_LuaFuncDef();
      (void)moho::register_EntityInitIntel_LuaFuncDef();
      (void)moho::register_EntityAddShooter_LuaFuncDef();
      (void)moho::register_EntityRemoveShooter_LuaFuncDef();
      (void)moho::register_EntityReachedMaxShooters_LuaFuncDef();
      (void)moho::register_EntitySetCollisionShape_LuaFuncDef();
      (void)moho::register_EntityGetOrientation_LuaFuncDef();
      (void)moho::register_EntitySetOrientation_LuaFuncDef();
      (void)moho::register_EntityGetHeading_LuaFuncDef();
      (void)moho::register_EntitySetPosition_LuaFuncDef();
      (void)moho::register_EntityGetPosition_LuaFuncDef();
      (void)moho::register_EntityGetPositionXYZ_LuaFuncDef();
      (void)moho::register_EntityAddLocalImpulse_LuaFuncDef();
      (void)moho::register_EntityAddWorldImpulse_LuaFuncDef();
      (void)moho::register_EntitySetMesh_LuaFuncDef();
      (void)moho::register_EntitySetDrawScale_LuaFuncDef();
      (void)moho::register_EntityGetScale_LuaFuncDef();
      (void)moho::register_EntitySetScale_LuaFuncDef();
      (void)moho::register_EntityAddManualScroller_LuaFuncDef();
      (void)moho::register_EntityAddThreadScroller_LuaFuncDef();
      (void)moho::register_EntityAddPingPongScroller_LuaFuncDef();
      (void)moho::register_EntityRemoveScroller_LuaFuncDef();
      (void)moho::register_EntityDestroy_LuaFuncDef();
      (void)moho::register_EntityBeenDestroyed_LuaFuncDef();
      (void)moho::register_EntityKill_LuaFuncDef();
      (void)moho::register__c_CreateEntity_LuaFuncDef();
      (void)moho::register_EntityFallDown_LuaFuncDef();
      (void)moho::j_func_MotorFallDownWhack_LuaFuncDef();
      (void)moho::j_func_EntitySinkAway_LuaFuncDef();
    }
  };

  [[maybe_unused]] EntityLuaFunctionThunksBootstrap gEntityLuaFunctionThunksBootstrap;
} // namespace
