// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SimStartupRegistrations.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>

#include "moho/console/CConAlias.h"
#include "moho/entity/CollisionBeamEntity.h"
#include "moho/entity/MotorFallDown.h"
#include "moho/entity/Prop.h"
#include "moho/projectile/Projectile.h"
#include "moho/unit/core/Unit.h"
#include "moho/lua/CScrLuaBaseClassSpec.h"
#include "moho/lua/CScrLuaClassBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/sim/CSimConFunc.h"
#include "moho/sim/CSimConVarBase.h"
#include "moho/sim/Sim.h"
#include "moho/sim/SimDebugCommandRegistrations.h"

namespace
{

  int gRecoveredCScrLuaMetatableFactoryReconBlipIndex = 0;
  int gRecoveredCScrLuaMetatableFactoryEntityIndex = 0;

  template <int* TargetIndex>
  int RegisterRecoveredFactoryIndex() noexcept
  {
    const int index = moho::CScrLuaObjectFactory::AllocateFactoryObjectIndex();
    *TargetIndex = index;
    return index;
  }

  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardSimStartupLuaThunk() noexcept
  {
    return Target();
  }

  struct SimStartupRegistrationsBootstrapA
  {
    SimStartupRegistrationsBootstrapA()
    {
      (void)moho::register_sim_SimInits_mForms_reconBlipAnchorA();
      (void)moho::register_ReconBlipLuaBaseClass();
      (void)moho::register_CScrLuaMetatableFactory_ReconBlip_Index();
      (void)moho::register_CScrLuaMetatableFactory_Entity_Index();
      (void)moho::register_ReconBlipGetBlueprint_LuaFuncDef();
      (void)moho::register_ReconBlipGetSource_LuaFuncDef();
      (void)moho::register_ReconBlipIsSeenEver_LuaFuncDef();
      (void)moho::register_ReconBlipIsSeenNow_LuaFuncDef();
      (void)moho::register_ReconBlipIsMaybeDead_LuaFuncDef();
      (void)moho::register_ReconBlipIsOnOmni_LuaFuncDef();
      (void)moho::register_ReconBlipIsOnSonar_LuaFuncDef();
      (void)moho::register_ReconBlipIsOnRadar_LuaFuncDef();
      (void)moho::register_ReconBlipIsKnownFake_LuaFuncDef();
    }
  };

  [[maybe_unused]] SimStartupRegistrationsBootstrapA gSimStartupRegistrationsBootstrapA;
} // namespace

namespace moho
{
  moho::CConAlias gConAlias_tree_AccelFactor(
    "tree_AccelFactor",
    "How quickly falling trees accelerate",
    "DoSimCommand tree_AccelFactor"
  );

  TSimConVar<float> gSimConVar_tree_AccelFactor(false, "tree_AccelFactor", 0.1f);

  moho::CConAlias gConAlias_tree_SpringFactor(
    "tree_SpringFactor",
    "How quickly swaying trees spring back",
    "DoSimCommand tree_SpringFactor"
  );

  TSimConVar<float> gSimConVar_tree_SpringFactor(false, "tree_SpringFactor", 0.5f);

  moho::CConAlias
    gConAlias_tree_DampFactor("tree_DampFactor", "Damping on swaying trees (0 to 1)", "DoSimCommand tree_DampFactor");

  TSimConVar<float> gSimConVar_tree_DampFactor(false, "tree_DampFactor", 0.5f);

  moho::CConAlias gConAlias_tree_UprootFactor(
    "tree_UprootFactor",
    "How far to raise falling trees up out of the ground",
    "DoSimCommand tree_UprootFactor"
  );

  TSimConVar<float> gSimConVar_tree_UprootFactor(false, "tree_UprootFactor", 0.1f);

  moho::CConAlias gConAlias_ShowRaisedPlatforms(
    "ShowRaisedPlatforms",
    "Turns on or off rendering of raised platform for tweaking and setting up purposes",
    "DoSimCommand ShowRaisedPlatforms"
  );

  TSimConVar<bool> gSimConVar_ShowRaisedPlatforms(true, "ShowRaisedPlatforms", false);

  moho::CConAlias gConAlias_RandomElevationOffset(
    "RandomElevationOffset",
    "Alter random non-combat elevation offset so plane don't all stick on the same plane",
    "DoSimCommand RandomElevationOffset"
  );

  TSimConVar<float> gSimConVar_RandomElevationOffset(false, "RandomElevationOffset", 1.0f);

  moho::CConAlias gConAlias_AirLookAheadMult(
    "AirLookAheadMult",
    "Alter the air units look ahead distance",
    "DoSimCommand AirLookAheadMult"
  );

  TSimConVar<float> gSimConVar_AirLookAheadMult(false, "AirLookAheadMult", 1.0f);

  /**
   * Declares `CollisionBeamEntity` as deriving from `Entity` for the Lua class system, so `moho.CollisionBeamEntity`
   * carries `moho.entity_methods` in its array part.
   */
  CScrLuaInitForm* register_CollisionBeamEntityLuaBaseClass()
  {
    static CScrLuaBaseClassSpec spec(
      moho::SCR_SimLuaInitSet(),
      &CScrLuaMetatableFactory<CollisionBeamEntity>::Instance(),
      &CScrLuaMetatableFactory<Entity>::Instance(),
      "CollisionBeamEntity",
      "derived from Entity"
    );
    return &spec;
  }

  /**
   * Saves the current `sim` Lua-init form chain head and replaces it with the
   * startup lane anchor for `startupLane23`.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_prependStartupLane23()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(), "moho.entity_methods", &CScrLuaMetatableFactory<Entity>::Instance(), "Entity", ""
    );
    return &binder;
  }

  /**
   * Publishes `MotorFallDown`'s method table as `moho.MotorFallDown`.
   */
  CScrLuaInitForm* register_moho_MotorFallDown()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(),
      "moho.MotorFallDown",
      &CScrLuaMetatableFactory<MotorFallDown>::Instance(),
      "MotorFallDown",
      ""
    );
    return &binder;
  }

  /**
   * Saves the current `sim` Lua-init form chain head and replaces it with the
   * startup lane anchor for `startupLane25`.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_prependStartupLane25()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(),
      "moho.projectile_methods",
      &CScrLuaMetatableFactory<Projectile>::Instance(),
      "Projectile",
      ""
    );
    return &binder;
  }

  /**
   * Declares `Projectile` as deriving from `Entity` for the Lua class system.
   */
  CScrLuaInitForm* register_ProjectileLuaBaseClass()
  {
    static CScrLuaBaseClassSpec spec(
      moho::SCR_SimLuaInitSet(),
      &CScrLuaMetatableFactory<Projectile>::Instance(),
      &CScrLuaMetatableFactory<Entity>::Instance(),
      "Projectile",
      "derived from Entity"
    );
    return &spec;
  }

  /**
   * Saves the current `sim` Lua-init form chain head and replaces it with the
   * startup lane anchor for `startupLane27`.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_prependStartupLane27()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(), "moho.unit_methods", &CScrLuaMetatableFactory<Unit>::Instance(), "Unit", ""
    );
    return &binder;
  }

  /**
   * Declares `Unit` as deriving from `Entity` for the Lua class system. Without it `moho.unit_methods` is a flat table,
   * `class.lua`'s `Flatten` has no base to walk, and every inherited entity method - `DisableIntel` first among them.
   */
  CScrLuaInitForm* register_UnitLuaBaseClass()
  {
    static CScrLuaBaseClassSpec spec(
      moho::SCR_SimLuaInitSet(),
      &CScrLuaMetatableFactory<Unit>::Instance(),
      &CScrLuaMetatableFactory<Entity>::Instance(),
      "Unit",
      "derived from Entity"
    );
    return &spec;
  }

  /**
   * Forwards startup thunk into `func_SpecFootprints_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SpecFootprints_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SpecFootprints_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_CreateResourceDeposit_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CreateResourceDeposit_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_CreateResourceDeposit_LuaFuncDef>();
  }

  /**
   * Declares `Prop` as deriving from `Entity` for the Lua class system.
   */
  CScrLuaInitForm* register_PropLuaBaseClass()
  {
    static CScrLuaBaseClassSpec spec(
      moho::SCR_SimLuaInitSet(),
      &CScrLuaMetatableFactory<Prop>::Instance(),
      &CScrLuaMetatableFactory<Entity>::Instance(),
      "Prop",
      "derived from Entity"
    );
    return &spec;
  }

  /**
   * Saves the current `sim` Lua-init form chain head and replaces it with the
   * startup lane anchor for `startupLane30`.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_prependStartupLane30()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(), "moho.prop_methods", &CScrLuaMetatableFactory<Prop>::Instance(), "Prop", ""
    );
    return &binder;
  }

  /**
   * Forwards `register_EntityCreatePropAtBone_LuaFuncDef` to `func_EntityCreatePropAtBone_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EntityCreatePropAtBone_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_EntityCreatePropAtBone_LuaFuncDef>();
  }

  /**
   * Forwards `register_SplitProp_LuaFuncDef` to `func_SplitProp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SplitProp_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SplitProp_LuaFuncDef>();
  }

  /**
   * Forwards `register_EntityPushOver_LuaFuncDef` to `func_EntityPushOver_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EntityPushOver_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_EntityPushOver_LuaFuncDef>();
  }

  /**
   * Forwards `register_PropAddBoundedProp_LuaFuncDef` to `func_PropAddBoundedProp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_PropAddBoundedProp_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_PropAddBoundedProp_LuaFuncDef>();
  }

  /**
   * Forwards `register_CreateProp_LuaFuncDef` to `func_CreateProp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CreateProp_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_CreateProp_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_EndGame_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EndGame_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_EndGame_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_IsGameOver_LuaFuncDef`.
   */
  CScrLuaInitForm* register_IsGameOver_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_IsGameOver_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetEntityById_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetEntityById_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetEntityById_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetUnitByIdSim_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetUnitByIdSim_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetUnitByIdSim_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_SimConExecute_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SimConExecute_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SimConExecute_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_FlattenMapRect_LuaFuncDef`.
   */
  CScrLuaInitForm* register_FlattenMapRect_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_FlattenMapRect_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_EntityCategoryContainsSim_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EntityCategoryContains_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_EntityCategoryContainsSim_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_EntityCategoryFilterDownSim_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EntityCategoryFilterDownSim_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_EntityCategoryFilterDownSim_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_EntityCategoryCount_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EntityCategoryCount_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_EntityCategoryCount_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GenerateRandomOrientation_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GenerateRandomOrientation_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GenerateRandomOrientation_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetGameTimeSecondsSim_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetGameTimeSecondsSim_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetGameTimeSecondsSim_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetGameTick_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetGameTick_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetGameTick_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetSystemTimeSecondsOnlyForProfileUse_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetSystemTimeSecondsOnlyForProfileUse_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetSystemTimeSecondsOnlyForProfileUse_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_Warp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_Warp_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_Warp_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ChangeUnitArmy_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ChangeUnitArmy_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ChangeUnitArmy_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetTerrainHeight_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetTerrainHeight_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetTerrainHeight_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetSurfaceHeight_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetSurfaceHeight_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetSurfaceHeight_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetTerrainTypeOffset_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetTerrainTypeOffset_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetTerrainTypeOffset_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetTerrainType_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetTerrainType_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetTerrainType_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_SetTerrainType_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SetTerrainType_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SetTerrainType_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_SetTerrainTypeRect_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SetTerrainTypeRect_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SetTerrainTypeRect_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_SetPlayableRect_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SetPlayableRect_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SetPlayableRect_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_FlushIntelInRect_LuaFuncDef`.
   */
  CScrLuaInitForm* register_FlushIntelInRect_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_FlushIntelInRect_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_GetUnitBlueprintByName_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetUnitBlueprintByName_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_GetUnitBlueprintByName_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_SetArmyStatsSyncArmy_LuaFuncDef`.
   */
  CScrLuaInitForm* register_SetArmyStatsSyncArmy_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_SetArmyStatsSyncArmy_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_DrawLine_LuaFuncDef`.
   */
  CScrLuaInitForm* register_DrawLine_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_DrawLine_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_DrawCircle_LuaFuncDef`.
   */
  CScrLuaInitForm* register_DrawCircle_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_DrawCircle_LuaFuncDef>();
  }

  moho::CConAlias gConAlias_path_ArmyBudget(
    "path_ArmyBudget",
    "Budget for each army to do pathfinding each tick",
    "DoSimCommand path_ArmyBudget"
  );

  TSimConVar<int> gSimConVar_path_ArmyBudget(false, "path_ArmyBudget", 2500);

  moho::CConAlias gConAlias_path_MaxInstantWorkUnits(
    "path_MaxInstantWorkUnits",
    "Budget for instant pathfinds by the AI",
    "DoSimCommand path_MaxInstantWorkUnits"
  );

  TSimConVar<int> gSimConVar_path_MaxInstantWorkUnits(false, "path_MaxInstantWorkUnits", 500);

  moho::CConAlias gConAlias_path_UnreachableTimeoutSearchSteps(
    "path_UnreachableTimeoutSearchSteps",
    "Maximum number of ticks to allow a single pathfind to take for an unreachable path",
    "DoSimCommand path_UnreachableTimeoutSearchSteps"
  );

  TSimConVar<int> gSimConVar_path_UnreachableTimeoutSearchSteps(false, "path_UnreachableTimeoutSearchSteps", 1000);

  moho::CConAlias gConAlias_AI_RenderBombDropZone(
    "AI_RenderBombDropZone",
    "Toggle on/off rendering of bomb drop zone",
    "DoSimCommand AI_RenderBombDropZone"
  );

  TSimConVar<bool> gSimConVar_AI_RenderBombDropZone(false, "AI_RenderBombDropZone", false);

  /**
   * Publishes `UnitWeapon`'s method table as `moho.weapon_methods`.
   * `UnitWeapon` has no base spec of its own - it is not an entity.
   */
  CScrLuaInitForm* register_moho_weapon_methods()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(),
      "moho.weapon_methods",
      &CScrLuaMetatableFactory<UnitWeapon>::Instance(),
      "UnitWeapon",
      ""
    );
    return &binder;
  }

  /**
   * Saves the current `sim` Lua-init form head and relinks the chain to the
   * recon-blip anchor-A lane.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_reconBlipAnchorA()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(), "moho.blip_methods", &CScrLuaMetatableFactory<ReconBlip>::Instance(), "ReconBlip", ""
    );
    return &binder;
  }

  /**
   * Declares `ReconBlip` as deriving from `Entity` for the Lua class system.
   */
  CScrLuaInitForm* register_ReconBlipLuaBaseClass()
  {
    static CScrLuaBaseClassSpec spec(
      moho::SCR_SimLuaInitSet(),
      &CScrLuaMetatableFactory<ReconBlip>::Instance(),
      &CScrLuaMetatableFactory<Entity>::Instance(),
      "ReconBlip",
      "derived from Entity"
    );
    return &spec;
  }

  /**
   * Allocates the next Lua metatable-factory object index and stores it in the
   * `CScrLuaMetatableFactory<ReconBlip>` startup index lane.
   */
  int register_CScrLuaMetatableFactory_ReconBlip_Index()
  {
    return RegisterRecoveredFactoryIndex<&gRecoveredCScrLuaMetatableFactoryReconBlipIndex>();
  }

  /**
   * Allocates the next Lua metatable-factory object index and stores it in the
   * `CScrLuaMetatableFactory<Entity>` startup index lane.
   */
  int register_CScrLuaMetatableFactory_Entity_Index()
  {
    return RegisterRecoveredFactoryIndex<&gRecoveredCScrLuaMetatableFactoryEntityIndex>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipGetBlueprint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipGetBlueprint_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipGetBlueprint_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipGetSource_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipGetSource_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipGetSource_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsSeenEver_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsSeenEver_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsSeenEver_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsSeenNow_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsSeenNow_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsSeenNow_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsMaybeDead_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsMaybeDead_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsMaybeDead_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsOnOmni_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsOnOmni_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsOnOmni_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsOnSonar_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsOnSonar_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsOnSonar_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsOnRadar_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsOnRadar_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsOnRadar_LuaFuncDef>();
  }

  /**
   * Forwards startup thunk into `func_ReconBlipIsKnownFake_LuaFuncDef`.
   */
  CScrLuaInitForm* register_ReconBlipIsKnownFake_LuaFuncDef()
  {
    return ForwardSimStartupLuaThunk<&func_ReconBlipIsKnownFake_LuaFuncDef>();
  }

  moho::CConAlias
    gConAlias_ReconFlush("ReconFlush", "Flush all recon databases (destroys all blips)", "DoSimCommand ReconFlush");

  CSimConFunc gSimConFunc_ReconFlush(false, "ReconFlush", &Sim::ReconFlush);

  moho::CConAlias
    gConAlias_ScenarioMethod("ScenarioMethod", "Run a scenario-specific command", "DoSimCommand ScenarioMethod");

  CSimConFunc gSimConFunc_ScenarioMethod(true, "ScenarioMethod", &Sim::ScenarioMethod);

} // namespace moho

namespace
{
  /**
   * Drives this file's Lua binder registrations.
   *
   * Nothing in this tree reproduces that array, so a thunk that no source line
   * names is simply never run - the binder is never constructed, the form never
   * joins its init-form set, and the global it publishes is missing at runtime
   * with no diagnostic beyond FAF's own "access to nonexistent global
   * variable".
   *
   * This object is that call, and it is also the source-level invocation
   * that keeps the thunks out of the linker's dead-strip.
   */
  struct SimStartupRegistrationsLuaBinderBootstrap
  {
    SimStartupRegistrationsLuaBinderBootstrap()
    {
      (void)::moho::register_SpecFootprints_LuaFuncDef();
      (void)::moho::register_CreateResourceDeposit_LuaFuncDef();
      (void)::moho::register_EntityCreatePropAtBone_LuaFuncDef();
      (void)::moho::register_SplitProp_LuaFuncDef();
      (void)::moho::register_EntityPushOver_LuaFuncDef();
      (void)::moho::register_PropAddBoundedProp_LuaFuncDef();
      (void)::moho::register_CreateProp_LuaFuncDef();
      (void)::moho::register_EndGame_LuaFuncDef();
      (void)::moho::register_IsGameOver_LuaFuncDef();
      (void)::moho::register_GetEntityById_LuaFuncDef();
      (void)::moho::register_GetUnitByIdSim_LuaFuncDef();
      (void)::moho::register_SimConExecute_LuaFuncDef();
      (void)::moho::register_FlattenMapRect_LuaFuncDef();
      (void)::moho::register_EntityCategoryContains_LuaFuncDef();
      (void)::moho::register_EntityCategoryFilterDownSim_LuaFuncDef();
      (void)::moho::register_EntityCategoryCount_LuaFuncDef();
      (void)::moho::register_GenerateRandomOrientation_LuaFuncDef();
      (void)::moho::register_GetGameTimeSecondsSim_LuaFuncDef();
      (void)::moho::register_GetGameTick_LuaFuncDef();
      (void)::moho::register_GetSystemTimeSecondsOnlyForProfileUse_LuaFuncDef();
      (void)::moho::register_Warp_LuaFuncDef();
      (void)::moho::register_ChangeUnitArmy_LuaFuncDef();
      (void)::moho::register_GetTerrainHeight_LuaFuncDef();
      (void)::moho::register_GetSurfaceHeight_LuaFuncDef();
      (void)::moho::register_GetTerrainTypeOffset_LuaFuncDef();
      (void)::moho::register_GetTerrainType_LuaFuncDef();
      (void)::moho::register_SetTerrainType_LuaFuncDef();
      (void)::moho::register_SetTerrainTypeRect_LuaFuncDef();
      (void)::moho::register_SetPlayableRect_LuaFuncDef();
      (void)::moho::register_FlushIntelInRect_LuaFuncDef();
      (void)::moho::register_GetUnitBlueprintByName_LuaFuncDef();
      (void)::moho::register_SetArmyStatsSyncArmy_LuaFuncDef();
      (void)::moho::register_DrawLine_LuaFuncDef();
      (void)::moho::register_DrawCircle_LuaFuncDef();

      // The class binders. Each publishes one `moho.<x>_methods` table, which
      // is what the matching Lua module builds its class from - without them
      // /lua/sim/Unit.lua and friends fail on their first line and every
      // engine-side fallback ("Can't find AIBrain, using CAiBrain directly")
      // fires for the rest of the session.
      (void)::moho::register_sim_SimInits_mForms_prependStartupLane23();
      (void)::moho::register_sim_SimInits_mForms_prependStartupLane25();
      (void)::moho::register_sim_SimInits_mForms_prependStartupLane27();
      (void)::moho::register_sim_SimInits_mForms_prependStartupLane30();
      (void)::moho::register_moho_weapon_methods();
      (void)::moho::register_moho_MotorFallDown();
      (void)::moho::register_sim_SimInits_mForms_reconBlipAnchorA();

      // The base-class specs. Each appends one base method table into the
      // array part of its derived class table; `/lua/system/class.lua`'s
      // `Flatten` is what walks that array when `globalInit.lua` converts the
      // C classes. Without them a unit has no entity method - `DisableIntel`
      // is nil and `InitializeArmies` dies on the first army.
      (void)::moho::register_ReconBlipLuaBaseClass();
      (void)::moho::register_CollisionBeamEntityLuaBaseClass();
      (void)::moho::register_ProjectileLuaBaseClass();
      (void)::moho::register_UnitLuaBaseClass();
      (void)::moho::register_PropLuaBaseClass();
    }
  };

  const SimStartupRegistrationsLuaBinderBootstrap gSimStartupRegistrationsLuaBinderBootstrap{};
} // namespace
