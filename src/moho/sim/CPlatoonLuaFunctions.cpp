// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/ScrLuaUserData.h"
#include "moho/script/CScriptObject.h"
#include "moho/sim/CPlatoonPrivate.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/sim/SimConVarAccess.h"

namespace
{
  constexpr int kLuaNumberTypeTag = 3;

  constexpr const char* kCanConsiderFormingPlatoonHelpText = "CPlatoon:CanConsiderFormingPlatoon()";
  constexpr const char* kGetPlatoonUnitsHelpText = "platoon:GetPlatoonUnits()";
  constexpr const char* kCanFormPlatoonHelpText = "CPlatoon:CanFormPlatoon()";
  constexpr const char* kFormPlatoonHelpText = "CPlatoon:FormPlatoon()";
  constexpr const char* kSetPrioritizedTargetListHelpText = "CPlatoon:SetPrioritizedTargetList()";
  constexpr const char* kFindClosestUnitToBaseHelpText = "CPlatoon:FindClosestUnitToBase()";
  constexpr const char* kCanAttackTargetHelpText = "CPlatoon:CanAttackTarget()";
  constexpr const char* kAttackTargetHelpText = "CPlatoon:AttackTarget()";
  constexpr const char* kMoveToTargetHelpText = "CPlatoon:MoveToTarget()";
  constexpr const char* kLoadUnitsHelpText = "CPlatoon:LoadUnits()";
  constexpr const char* kFindPrioritizedUnitHelpText = "CPlatoon:FindPrioritizedUnit()";
  constexpr const char* kFindClosestUnitHelpText = "CPlatoon:FindClosestUnit()";
  constexpr const char* kFindFurthestUnitHelpText = "CPlatoon:FindFurthestUnit()";
  constexpr const char* kIsOpponentAIRunningHelpText = "CPlatoon:IsOpponentAIRunning()";
  constexpr const char* kGetPersonalityHelpText = "CPlatoon:GetPersonality()";
  constexpr const char* kGetBrainHelpText = "CPlatoon:GetBrain()";
  constexpr const char* kGetFactionIndexHelpText = "CPlatoon:GetFactionIndex()";
  constexpr const char* kUniquelyNamePlatoonHelpText = "CPlatoon:UniquelyNamePlatoon()";
  constexpr const char* kGetPlatoonUniqueNameHelpText = "CPlatoon:GetPlatoonUniqueName()";
  constexpr const char* kGetAIPlanHelpText = "CPlatoon:GetAIPlan()";
  constexpr const char* kSwitchAIPlanHelpText = "CPlatoon:SwitchAIPlan()";
  constexpr const char* kGetPlatoonPositionHelpText = "CPlatoon:GetPlatoonPosition()";
  constexpr const char* kGetSquadPositionHelpText = "CPlatoon:GetSquadPosition()";
  constexpr const char* kGetSquadUnitsHelpText = "CPlatoon:GetSquadUnits()";
  constexpr const char* kIsAttackingHelpText = "CPlatoon:IsAttacking()";
  constexpr const char* kIsMovingHelpText = "CPlatoon:IsMoving()";
  constexpr const char* kIsPatrollingHelpText = "CPlatoon:IsPatrolling()";
  constexpr const char* kIsFerryingHelpText = "CPlatoon:IsFerrying()";
  constexpr const char* kDisbandOnIdleHelpText = "CPlatoon:DisbandOnIdle()";
  constexpr const char* kIsCommandsActiveHelpText = "CPlatoon:IsCommandsActive()";
  constexpr const char* kFindHighestValueUnitHelpText = "CPlatoon:FindHighestValueUnit()";
  constexpr const char* kStopHelpText = "CPlatoon:Stop()";
  constexpr const char* kMoveToLocationHelpText = "CPlatoon:MoveToLocation()";
  constexpr const char* kAggressiveMoveToLocationHelpText = "CPlatoon:AggressiveMoveToLocation()";
  constexpr const char* kFerryToLocationHelpText = "CPlatoon:FerryToLocation()";
  constexpr const char* kUnloadUnitsAtLocationHelpText = "CPlatoon:UnloadUnitsAtLocation()";
  constexpr const char* kUnloadAllAtLocationHelpText = "CPlatoon:UnloadAllAtLocation()";
  constexpr const char* kPatrolHelpText = "CPlatoon:Patrol()";
  constexpr const char* kGuardTargetHelpText = "CPlatoon:GuardTarget()";
  constexpr const char* kDestroyHelpText = "CPlatoon:Destroy()";
  constexpr const char* kGetFerryBeaconsHelpText = "CPlatoon:GetFerryBeacons()";
  constexpr const char* kUseFerryBeaconHelpText = "CPlatoon:UseFerryBeacon()";
  constexpr const char* kUseTeleporterHelpText = "CPlatoon:UseTeleporter()";
  constexpr const char* kSetPlatoonFormationOverrideHelpText = "CPlatoon:SetPlatoonFormationOverride()";
  constexpr const char* kGetPlatoonLifetimeStatsHelpText = "CPlatoon:GetPlatoonLifetimeStats()";
  constexpr const char* kCalculatePlatoonThreatHelpText = "CPlatoon:CalculatePlatoonThreat()";
  constexpr const char* kCalculatePlatoonThreatAroundPositionHelpText =
    "CPlatoon:CalculatePlatoonThreatAroundPosition()";
  constexpr const char* kPlatoonCategoryCountAroundPositionHelpText =
    "Count how many units fit the specified category around a position";
  constexpr const char* kPlatoonCategoryCountHelpText = "Count how many units fit the specified category";
  constexpr const char* kExpectedGameObjectError = "A game object is required. (Did you use '.' where ':' belongs?)";
  constexpr const char* kIncorrectGameObjectTypeError =
    "Wrong type of game object.  (Did you call it using '.' instead of ':'?)";

  enum class PlatoonThreatType : std::int32_t
  {
    Air = 0,
    Surface = 1,
    Sub = 2,
    Economy = 3,
    Unknown = -1,
  };

  [[nodiscard]] PlatoonThreatType ParsePlatoonThreatType(
    const char* const threatTypeName
  ) noexcept
  {
    if (threatTypeName == nullptr) {
      return PlatoonThreatType::Unknown;
    }

    if (::_stricmp(threatTypeName, "Air") == 0) {
      return PlatoonThreatType::Air;
    }
    if (::_stricmp(threatTypeName, "Surface") == 0) {
      return PlatoonThreatType::Surface;
    }
    if (::_stricmp(threatTypeName, "Sub") == 0) {
      return PlatoonThreatType::Sub;
    }
    if (::_stricmp(threatTypeName, "Economy") == 0) {
      return PlatoonThreatType::Economy;
    }

    return PlatoonThreatType::Unknown;
  }

  [[nodiscard]] bool BlueprintMatchesCategory(
    const moho::RUnitBlueprint* const blueprint,
    const moho::EntityCategorySet* const categorySet
  ) noexcept
  {
    if (!blueprint || !categorySet) {
      return false;
    }
    return categorySet->Bits().Contains(blueprint->mBlueprintOrdinal);
  }

  /**
   * Adds one blueprint's threat to the running platoon total. The "all threat types" lane folds each level into the
   * running total in turn -- `(((air + total) + surface) + sub) + economy`.
   */
  [[nodiscard]] float AddBlueprintThreat(
    const float totalThreat,
    const moho::RUnitBlueprint& blueprint,
    const PlatoonThreatType threatType
  ) noexcept
  {
    switch (threatType) {
    case PlatoonThreatType::Air:
      return blueprint.Defense.AirThreatLevel + totalThreat;
    case PlatoonThreatType::Surface:
      return blueprint.Defense.SurfaceThreatLevel + totalThreat;
    case PlatoonThreatType::Sub:
      return blueprint.Defense.SubThreatLevel + totalThreat;
    case PlatoonThreatType::Economy:
      return blueprint.Defense.EconomyThreatLevel + totalThreat;
    case PlatoonThreatType::Unknown:
    default:
      return (((blueprint.Defense.AirThreatLevel + totalThreat) + blueprint.Defense.SurfaceThreatLevel) +
              blueprint.Defense.SubThreatLevel) +
        blueprint.Defense.EconomyThreatLevel;
    }
  }

  [[nodiscard]] bool IsThreatCandidateUnit(
    const moho::Unit* const unit
  ) noexcept
  {
    return unit && !unit->IsDead() && !unit->DestroyQueued();
  }

  [[nodiscard]] float ReadSquaredRadiusArg(
    LuaPlus::LuaState* const state,
    const int stackIndex
  )
  {
    LuaPlus::LuaStackObject radiusArg(state, stackIndex);
    if (lua_type(state->m_state, stackIndex) != kLuaNumberTypeTag) {
      LuaPlus::LuaStackObject::TypeError(&radiusArg, "number");
    }

    const float radius = static_cast<float>(lua_tonumber(state->m_state, stackIndex));
    return radius * radius;
  }

  [[nodiscard]] scfa::RType* CachedCUnitCommandType()
  {
    return moho::CUnitCommand::StaticGetClass();
  }

  /**
   * Resolves one Lua game-object handle to an optional `CUnitCommand*`,
   * raising Lua type errors on invalid/non-command userdata.
   */
  [[nodiscard]] moho::CUnitCommand* func_GetCUnitCommandOpt(
    const LuaPlus::LuaObject& object,
    LuaPlus::LuaState* const state
  )
  {
    moho::CScriptObject** const scriptObjectSlot = moho::SCR_ScriptObjectSlot(object);
    if (!scriptObjectSlot) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kExpectedGameObjectError);
      return nullptr;
    }

    moho::CScriptObject* const scriptObject = *scriptObjectSlot;
    if (!scriptObject) {
      return nullptr;
    }

    const scfa::RRef sourceRef = moho::SCR_MakeScriptObjectRef(scriptObject);
    const scfa::RRef upcast = scfa::REF_UpcastPtr(sourceRef, CachedCUnitCommandType());
    if (!upcast.mObj) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kIncorrectGameObjectTypeError);
      return nullptr;
    }

    return static_cast<moho::CUnitCommand*>(upcast.mObj);
  }
} // namespace

namespace moho
{

  /**
   * Returns cached `CPlatoon` metatable object from Lua object-factory
   * storage.
   */
  LuaPlus::LuaObject* func_GetCPlatoonFactory(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    return SCR_WriteMetatable<CPlatoon>(object, state);
  }

  /**
   * Imports `/lua/platoon.lua` and stores its `Platoon` field into the caller-provided `outObject`. When the
   * module/class is missing.
   */
  LuaPlus::LuaObject* func_LoadPlatoon(
    LuaPlus::LuaState* const state,
    LuaPlus::LuaObject* const outObject
  )
  {
    *outObject = LuaPlus::LuaObject{};

    LuaPlus::LuaObject platoonModule = SCR_Import(state, "/lua/platoon.lua");
    if (!platoonModule.IsNil()) {
      LuaPlus::LuaObject platoonClass = platoonModule.GetByName("Platoon");
      *outObject = platoonClass;
    }

    if (outObject->IsNil()) {
      scfa::Logf(" Platoon is missing, using CPlatoon directly");
      LuaPlus::LuaObject fallbackFactory;
      (void)func_GetCPlatoonFactory(&fallbackFactory, state);
      *outObject = fallbackFactory;
    }

    return outObject;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonIsOpponentAIRunningL`.
   */
  int cfunc_CPlatoonIsOpponentAIRunning(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonIsOpponentAIRunningL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:IsOpponentAIRunning()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonIsOpponentAIRunning_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "IsOpponentAIRunning",
      &cfunc_CPlatoonIsOpponentAIRunning,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kIsOpponentAIRunningHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetPersonalityL`.
   */
  int cfunc_CPlatoonGetPersonality(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetPersonalityL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one platoon and pushes the owning brain personality object, or
   * `nil` when no personality exists.
   */
  int cfunc_CPlatoonGetPersonalityL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetPersonalityHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);
    CAiPersonality* const personality = platoon->mArmy->GetArmyBrain()->mPersonality;

    if (personality != nullptr) {
      personality->mLuaObj.PushStack(state);
    } else {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
    }

    return 1;
  }

  /**
   * Publishes the `CPlatoon:GetPersonality()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetPersonality_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetPersonality",
      &cfunc_CPlatoonGetPersonality,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetPersonalityHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetBrainL`.
   */
  int cfunc_CPlatoonGetBrain(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetBrainL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one platoon and pushes the owning army-brain Lua object.
   */
  int cfunc_CPlatoonGetBrainL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetBrainHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);
    platoon->mArmy->GetArmyBrain()->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:GetBrain()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetBrain_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetBrain",
      &cfunc_CPlatoonGetBrain,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetBrainHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetFactionIndexL`.
   */
  int cfunc_CPlatoonGetFactionIndex(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetFactionIndexL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one platoon and returns one-based faction index from the owning
   * army brain.
   */
  int cfunc_CPlatoonGetFactionIndexL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetFactionIndexHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);
    const CAiBrain* const brain = platoon->mArmy->GetArmyBrain();

    lua_pushnumber(state->m_state, static_cast<float>(brain->mArmy->mVarDat.mFaction + 1));
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:GetFactionIndex()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetFactionIndex_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetFactionIndex",
      &cfunc_CPlatoonGetFactionIndex,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetFactionIndexHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonUniquelyNamePlatoonL`.
   */
  int cfunc_CPlatoonUniquelyNamePlatoon(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonUniquelyNamePlatoonL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:UniquelyNamePlatoon()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonUniquelyNamePlatoon_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "UniquelyNamePlatoon",
      &cfunc_CPlatoonUniquelyNamePlatoon,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kUniquelyNamePlatoonHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, uniqueName)` and stores the provided platoon unique
   * name when argument #2 is a string.
   */
  int cfunc_CPlatoonUniquelyNamePlatoonL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kUniquelyNamePlatoonHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject uniqueNameObject(LuaPlus::LuaStackObject(state, 2));
    if (platoon != nullptr && uniqueNameObject.IsString()) {
      platoon->mUniqueName.assign(uniqueNameObject.GetString());
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonGetPlatoonUniqueNameL`.
   */
  int cfunc_CPlatoonGetPlatoonUniqueName(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetPlatoonUniqueNameL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:GetPlatoonUniqueName()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetPlatoonUniqueName_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetPlatoonUniqueName",
      &cfunc_CPlatoonGetPlatoonUniqueName,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetPlatoonUniqueNameHelpText
    );
    return &binder;
  }

  /**
   * Resolves one platoon and pushes its unique-name string.
   */
  int cfunc_CPlatoonGetPlatoonUniqueNameL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetPlatoonUniqueNameHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    lua_pushstring(state->m_state, platoon->mUniqueName.c_str());
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetAIPlanL`.
   */
  int cfunc_CPlatoonGetAIPlan(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetAIPlanL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:GetAIPlan()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetAIPlan_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetAIPlan",
      &cfunc_CPlatoonGetAIPlan,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetAIPlanHelpText
    );
    return &binder;
  }

  /**
   * Resolves one platoon and pushes the owning army-brain AI-plan string.
   */
  int cfunc_CPlatoonGetAIPlanL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetAIPlanHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);
    const CAiBrain* const armyBrain = platoon->mArmy->GetArmyBrain();

    lua_pushstring(state->m_state, armyBrain->mCurrentPlan.c_str());
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonSwitchAIPlanL`.
   */
  int cfunc_CPlatoonSwitchAIPlan(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonSwitchAIPlanL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:SwitchAIPlan()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonSwitchAIPlan_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "SwitchAIPlan",
      &cfunc_CPlatoonSwitchAIPlan,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kSwitchAIPlanHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, planName)` and switches AI plan when argument #2 is
   * a string.
   */
  int cfunc_CPlatoonSwitchAIPlanL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kSwitchAIPlanHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject aiPlanObject(LuaPlus::LuaStackObject(state, 2));
    if (aiPlanObject.IsString()) {
      platoon->SwitchAIPlan(aiPlanObject.GetString());
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonGetPlatoonPositionL`.
   */
  int cfunc_CPlatoonGetPlatoonPosition(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetPlatoonPositionL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Returns the mean position of the platoon's units, or nil when it has
   * none.
   */
  int cfunc_CPlatoonGetPlatoonPositionL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetPlatoonPositionHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const EntitySetTemplate<Unit> units = platoon->GetPlatoonUnits();
    if (units.Size() == 0u) {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
      return 1;
    }

    // Every entry is summed, and the divide is `Vector3f::operator/=`, which
    // gives FLT_MAX components for a zero divisor.
    moho::math::Vector3f center = moho::math::Vector3f::ZERO;
    for (Entity* const entity : units.mVec) {
      center += static_cast<Unit*>(entity)->GetPosition();
    }
    center /= static_cast<float>(units.Size());

    LuaPlus::LuaObject centerObject = SCR_ToLua<moho::math::Vector3<float>>(state, center);
    centerObject.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:GetPlatoonPosition()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetPlatoonPosition_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetPlatoonPosition",
      &cfunc_CPlatoonGetPlatoonPosition,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetPlatoonPositionHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonGetSquadPositionL`.
   */
  int cfunc_CPlatoonGetSquadPosition(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetSquadPositionL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, squadClass)` and returns the average world position
   * of units currently present in the selected squad.
   */
  int cfunc_CPlatoonGetSquadPositionL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kGetSquadPositionHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    const CSquad* const squad = platoon->GetSquad(squadClass);
    if (squad == nullptr) {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
      return 1;
    }

    (void)platoon->mArmy->GetArmyBrain();

    moho::math::Vector3f squadCenter{};
    (void)squad->GetCenter(&squadCenter);

    LuaPlus::LuaObject centerObject = SCR_ToLua<moho::math::Vector3<float>>(state, squadCenter);
    centerObject.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:GetSquadPosition()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetSquadPosition_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetSquadPosition",
      &cfunc_CPlatoonGetSquadPosition,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetSquadPositionHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetSquadUnitsL`.
   */
  int cfunc_CPlatoonGetSquadUnits(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetSquadUnitsL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, squadClass)` and returns a Lua array of unit objects
   * for members currently present in the selected squad.
   */
  int cfunc_CPlatoonGetSquadUnitsL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kGetSquadUnitsHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    const CSquad* const squad = platoon->GetSquad(squadClass);
    if (squad == nullptr) {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
      return 1;
    }

    LuaPlus::LuaObject unitTable{};
    (void)squad->GetUnits(&unitTable, state);

    unitTable.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:GetSquadUnits()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetSquadUnits_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetSquadUnits",
      &cfunc_CPlatoonGetSquadUnits,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetSquadUnitsHelpText
    );
    return &binder;
  }

  /**
   * Resolves one platoon and returns the `AI_RunOpponentAI` sim-convar state.
   */
  int cfunc_CPlatoonIsOpponentAIRunningL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kIsOpponentAIRunningHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    SimArmy* const army = platoon->mArmy;
    Sim* const sim = army ? army->GetSim() : nullptr;

    const bool shouldRunOpponentAi = sim != nullptr && ReadSimConVar(sim, moho::gSimConVar_AI_RunOpponentAI);

    lua_pushboolean(state->m_state, shouldRunOpponentAi ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonCanConsiderFormingPlatoonL`.
   */
  int cfunc_CPlatoonCanConsiderFormingPlatoon(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonCanConsiderFormingPlatoonL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Validates one `CPlatoon` method call and returns whether arg#3 matches
   * the first element of arg#2 case-insensitively.
   */
  int cfunc_CPlatoonCanConsiderFormingPlatoonL(
    LuaPlus::LuaState* const state
  )
  {
    if (!state || !state->m_state) {
      return 0;
    }

    moho::SCR_ExpectExactArgs(state, 3, kCanConsiderFormingPlatoonHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    (void)SCR_FromLua_CPlatoon(platoonObject, state);

    LuaPlus::LuaObject compareTable(LuaPlus::LuaStackObject(state, 2));
    const char* inputString = lua_tostring(state->m_state, 3);
    if (!inputString) {
      LuaPlus::LuaStackObject typeErrorArg(state, 3);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }

    std::string inputText(inputString ? inputString : "");
    LuaPlus::LuaObject compareObject = compareTable[1];
    const char* compareString = compareObject.GetString();

    const int compareResult = _memicmp(inputText.c_str(), compareString, inputText.size());
    lua_pushboolean(state->m_state, compareResult ? 0 : 1);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonDisbandOnIdleL`.
   */
  int cfunc_CPlatoonDisbandOnIdle(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonDisbandOnIdleL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one `CPlatoon` object from Lua and sets its disband-on-idle flag.
   */
  int cfunc_CPlatoonDisbandOnIdleL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kDisbandOnIdleHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);
    platoon->MarkDisbandOnIdle();
    return 0;
  }

  /**
   * Publishes the `CPlatoon:DisbandOnIdle()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonDisbandOnIdle_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "DisbandOnIdle",
      &cfunc_CPlatoonDisbandOnIdle,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kDisbandOnIdleHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonIsCommandsActiveL`.
   */
  int cfunc_CPlatoonIsCommandsActive(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonIsCommandsActiveL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, commandsTable)` and returns true when any listed
   * command object is currently live.
   */
  int cfunc_CPlatoonIsCommandsActiveL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kIsCommandsActiveHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    (void)SCR_FromLua_CPlatoon(platoonObject, state);

    LuaPlus::LuaObject commandsObject(LuaPlus::LuaStackObject(state, 2));
    const int commandCount = commandsObject.GetCount();
    for (int commandIndex = 1; commandIndex <= commandCount; ++commandIndex) {
      const LuaPlus::LuaObject commandObject = commandsObject[commandIndex];
      if (func_GetCUnitCommandOpt(commandObject, state)) {
        lua_pushboolean(state->m_state, 1);
        (void)lua_gettop(state->m_state);
        return 1;
      }
    }

    lua_pushboolean(state->m_state, 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:IsCommandsActive()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonIsCommandsActive_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "IsCommandsActive",
      &cfunc_CPlatoonIsCommandsActive,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kIsCommandsActiveHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonIsAttackingL`.
   */
  int cfunc_CPlatoonIsAttacking(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonIsAttackingL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:IsAttacking()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonIsAttacking_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "IsAttacking",
      &cfunc_CPlatoonIsAttacking,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kIsAttackingHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, squadClass)` and returns whether any unit in that
   * squad currently has `UNITSTATE_Attacking`.
   */
  int cfunc_CPlatoonIsAttackingL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kIsAttackingHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    const bool hasState = CPlatoon::SquadHasState(squadClass, platoon, UNITSTATE_Attacking);
    lua_pushboolean(state->m_state, hasState ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonIsMovingL`.
   */
  int cfunc_CPlatoonIsMoving(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonIsMovingL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:IsMoving()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonIsMoving_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "IsMoving",
      &cfunc_CPlatoonIsMoving,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kIsMovingHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, squadClass)` and returns whether any unit in that
   * squad currently has `UNITSTATE_Moving`.
   */
  int cfunc_CPlatoonIsMovingL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kIsMovingHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    const bool hasState = CPlatoon::SquadHasState(squadClass, platoon, UNITSTATE_Moving);
    lua_pushboolean(state->m_state, hasState ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonIsPatrollingL`.
   */
  int cfunc_CPlatoonIsPatrolling(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonIsPatrollingL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:IsPatrolling()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonIsPatrolling_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "IsPatrolling",
      &cfunc_CPlatoonIsPatrolling,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kIsPatrollingHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, squadClass)` and returns whether any unit in that
   * squad currently has `UNITSTATE_Patrolling`.
   */
  int cfunc_CPlatoonIsPatrollingL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kIsPatrollingHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    const bool hasState = CPlatoon::SquadHasState(squadClass, platoon, UNITSTATE_Patrolling);
    lua_pushboolean(state->m_state, hasState ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonIsFerryingL`.
   */
  int cfunc_CPlatoonIsFerrying(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonIsFerryingL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:IsFerrying()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonIsFerrying_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "IsFerrying",
      &cfunc_CPlatoonIsFerrying,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kIsFerryingHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, squadClass)` and returns whether any unit in that
   * squad currently has `UNITSTATE_Ferrying`.
   */
  int cfunc_CPlatoonIsFerryingL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kIsFerryingHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    const bool hasState = CPlatoon::SquadHasState(squadClass, platoon, UNITSTATE_Ferrying);
    lua_pushboolean(state->m_state, hasState ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetPlatoonUnitsL`.
   */
  int cfunc_CPlatoonGetPlatoonUnits(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetPlatoonUnitsL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:GetPlatoonUnits()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetPlatoonUnits_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetPlatoonUnits",
      &cfunc_CPlatoonGetPlatoonUnits,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetPlatoonUnitsHelpText
    );
    return &binder;
  }

  /**
   * Resolves one platoon and returns a cached Lua table containing all
   * currently tracked platoon units.
   */
  int cfunc_CPlatoonGetPlatoonUnitsL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetPlatoonUnitsHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (!platoon) {
      LuaPlus::LuaObject emptyUnits{};
      emptyUnits.AssignNewTable(state, 0, 0);
      emptyUnits.PushStack(state);
      return 1;
    }

    if (!platoon->mHasLuaList) {
      const EntitySetTemplate<Unit> platoonUnits = platoon->GetPlatoonUnits();

      platoon->mLuaUnitList.AssignNewTable(state, static_cast<int>(platoonUnits.Size()), 0);
      std::int32_t luaIndex = 1;
      for (moho::Entity* const* entityIt = platoonUnits.mVec.begin(); entityIt != platoonUnits.mVec.end(); ++entityIt) {
        Unit* const unit = static_cast<Unit*>(*entityIt);
        if (!unit) {
          continue;
        }

        LuaPlus::LuaObject unitObject = unit->GetLuaObject();
        platoon->mLuaUnitList.Insert(luaIndex, unitObject);
        ++luaIndex;
      }

      platoon->mHasLuaList = true;
    }

    platoon->mLuaUnitList.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:CanConsiderFormingPlatoon()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonCanConsiderFormingPlatoon_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "CanConsiderFormingPlatoon",
      &cfunc_CPlatoonCanConsiderFormingPlatoon,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kCanConsiderFormingPlatoonHelpText
    );
    return &binder;
  }

  /**
   * Implements `CPlatoon:CanFormPlatoon(template, sizeMultiplier[, center, radius])`. A platoon template is
   * `{name, aiPlan, {unitFilter, perSquadCount}, ...}`.
   */
  int cfunc_CPlatoonCanFormPlatoonL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 3 || argumentCount > 5) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kCanFormPlatoonHelpText, 3, 5, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject templatesObject(LuaPlus::LuaStackObject(state, 2));
    const LuaPlus::LuaObject sizeObject(LuaPlus::LuaStackObject(state, 3));

    // They are not consumed by the feasibility test, but the extraction is a
    // preserved side effect.
    const LuaPlus::LuaObject nameObject = templatesObject[1];
    const fa::string platoonName(nameObject.GetString());
    const LuaPlus::LuaObject planObject = templatesObject[2];
    const fa::string platoonPlan(planObject.GetString());
    (void)platoonName;
    (void)platoonPlan;

    if (!templatesObject.IsTable()) {
      LuaPlus::LuaState::Error(state, "A non-table value was passed in as a platoon template.");
      lua_pushboolean(state->m_state, 0);
      (void)lua_gettop(state->m_state);
      return 1;
    }

    const int templateCount = templatesObject.GetCount();
    int totalAvailable = 0;
    for (int specIndex = 1; specIndex <= templateCount; ++specIndex) {
      const LuaPlus::LuaObject squadSpec = templatesObject[specIndex];
      if (!squadSpec.IsTable()) {
        continue; // skip the leading name/plan string entries
      }

      const LuaPlus::LuaObject unitFilter = squadSpec[1];
      const LuaPlus::LuaObject countObject = squadSpec[2];
      const float scaledSize =
        static_cast<float>(sizeObject.GetNumber()) * static_cast<float>(countObject.GetInteger());
      const int requiredSize = fa::FloorToIntX87(scaledSize);

      if (argumentCount <= 4) {
        int available;
        if (unitFilter.IsString()) {
          available = platoon->CountUnassignedUnitsWithBP(unitFilter.GetString());
        } else {
          const EntityCategorySet* const category = func_GetCObj_EntityCategory(unitFilter);
          available = platoon->CountUnassignedUnitsInCategory(category);
        }
        totalAvailable += available;
        if (available < requiredSize) {
          lua_pushboolean(state->m_state, 0);
          (void)lua_gettop(state->m_state);
          return 1;
        }
      } else {
        EntitySetTemplate<Unit> candidates{};
        if (unitFilter.IsString()) {
          platoon->GetUnassignedUnitsWithBP(unitFilter.GetString(), 1000, candidates);
        } else {
          const EntityCategorySet* const category = func_GetCObj_EntityCategory(unitFilter);
          platoon->GetUnassignedUnitsInCategory(category, 1000, candidates);
        }

        const LuaPlus::LuaObject centerObject(LuaPlus::LuaStackObject(state, 4));
        const moho::math::Vector3f center = SCR_FromLuaCopy<moho::math::Vector3<float>>(centerObject);

        LuaPlus::LuaStackObject radiusArg(state, 5);
        if (lua_type(state->m_state, 5) != 3 /* LUA_TNUMBER */) {
          LuaPlus::LuaStackObject::TypeError(&radiusArg, "number");
        }
        const float radius = static_cast<float>(lua_tonumber(state->m_state, 5));

        int inRadius = 0;
        for (Entity* const* entityIt = candidates.mVec.begin(); entityIt != candidates.mVec.end(); ++entityIt) {
          Entity* const entity = *entityIt;
          if (entity == nullptr) {
            continue;
          }
          // Entries are unassigned units; Entity is the +8 base subobject of Unit.
          Unit* const unit = static_cast<Unit*>(entity);
          if (unit == nullptr) {
            continue;
          }
          if (unit->IsDead() || unit->DestroyQueued() || unit->IsBeingBuilt()) {
            continue;
          }
          const moho::math::Vector3f& unitPosition = unit->GetPosition();
          const float deltaX = unitPosition.x - center.x;
          const float deltaZ = unitPosition.z - center.z;
          if (radius > std::sqrt(deltaX * deltaX + deltaZ * deltaZ)) {
            ++inRadius;
            ++totalAvailable;
          }
        }
        if (inRadius < requiredSize) {
          lua_pushboolean(state->m_state, 0);
          (void)lua_gettop(state->m_state);
          return 1;
        }
      }
    }

    lua_pushboolean(state->m_state, totalAvailable != 0 ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Implements `CPlatoon:FormPlatoon(template, sizeMultiplier[, center, radius])`. Creates a fresh platoon on the
   * owning army.
   */
  int cfunc_CPlatoonFormPlatoonL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 3 || argumentCount > 5) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kFormPlatoonHelpText, 3, 5, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject templatesObject(LuaPlus::LuaStackObject(state, 2));
    const LuaPlus::LuaObject sizeObject(LuaPlus::LuaStackObject(state, 3));

    const int templateCount = templatesObject.GetCount();
    const LuaPlus::LuaObject nameObject = templatesObject[1];
    const fa::string platoonName(nameObject.GetString());
    const LuaPlus::LuaObject planObject = templatesObject[2];
    const fa::string platoonPlan(planObject.GetString());

    CPlatoon* const newPlatoon = platoon->mArmy->MakePlatoon(platoonName.data(), platoonPlan.data());

    for (int specIndex = 1; specIndex <= templateCount; ++specIndex) {
      const LuaPlus::LuaObject squadSpec = templatesObject[specIndex];
      if (!squadSpec.IsTable()) {
        continue; // skip the leading name/plan string entries
      }

      const LuaPlus::LuaObject unitFilter = squadSpec[1];
      const LuaPlus::LuaObject baseCountObject = squadSpec[3];
      const int baseCount = baseCountObject.GetInteger();

      // The row's [5] (formation name) is fetched here but only read as the new
      // squad's name below; the multiplier is the call's arg 3 (`sizeObject`),
      // fimul'd by the row's [3] count and floored, exactly as CanFormPlatoon
      // scales row [2].
      const LuaPlus::LuaObject formationObject = squadSpec[5];
      const float scaledSize = static_cast<float>(sizeObject.GetNumber()) * static_cast<float>(baseCount);
      const int requiredSize = fa::FloorToIntX87(scaledSize);

      ESquadClass squadClass = static_cast<ESquadClass>(0);
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);
      const LuaPlus::LuaObject squadClassNameObject = squadSpec[4];
      const char* const squadClassName = squadClassNameObject.GetString();
      SCR_GetEnum(state, squadClassName, enumRef);

      // Units are drawn from the Unassigned squad of the platoon the method was
      // called on (arg 1, the army pool), never from the freshly made,
      // squadless `newPlatoon`.
      EntitySetTemplate<Unit> ref{};
      if (argumentCount <= 4) {
        if (unitFilter.IsString()) {
          platoon->GetUnassignedUnitsWithBP(unitFilter.GetString(), requiredSize, ref);
        } else {
          const EntityCategorySet* const category = func_GetCObj_EntityCategory(unitFilter);
          platoon->GetUnassignedUnitsInCategory(category, requiredSize, ref);
        }
      } else {
        EntitySetTemplate<Unit> candidates{};
        if (unitFilter.IsString()) {
          platoon->GetUnassignedUnitsWithBP(unitFilter.GetString(), 1000, candidates);
        } else {
          const EntityCategorySet* const category = func_GetCObj_EntityCategory(unitFilter);
          platoon->GetUnassignedUnitsInCategory(category, 1000, candidates);
        }

        const LuaPlus::LuaObject centerObject(LuaPlus::LuaStackObject(state, 4));
        const moho::math::Vector3f center = SCR_FromLuaCopy<moho::math::Vector3<float>>(centerObject);

        LuaPlus::LuaStackObject radiusArg(state, 5);
        if (lua_type(state->m_state, 5) != kLuaNumberTypeTag) {
          LuaPlus::LuaStackObject::TypeError(&radiusArg, "number");
        }
        const float radius = static_cast<float>(lua_tonumber(state->m_state, 5));
        const float radiusSquared = radius * radius;

        fa::vector<PlatoonUnitSearchEntry> nearbyUnits;
        for (Entity* const* entityIt = candidates.mVec.begin(); entityIt != candidates.mVec.end(); ++entityIt) {
          Entity* const entity = *entityIt;
          if (entity == nullptr) {
            continue;
          }
          Unit* const unit = static_cast<Unit*>(entity);
          if (unit->IsDead() || unit->DestroyQueued() || unit->IsBeingBuilt()) {
            continue;
          }
          const moho::math::Vector3f& unitPosition = unit->GetPosition();
          const float deltaX = unitPosition.x - center.x;
          const float deltaZ = unitPosition.z - center.z;
          const float distanceSquared = deltaX * deltaX + deltaZ * deltaZ;
          if (radiusSquared > distanceSquared) {
            nearbyUnits.push_back(PlatoonUnitSearchEntry{unit, distanceSquared});
          }
        }

        // The call inlines the `std::sort` entry and runs the MSVC8 introsort
        // driver for the 8-byte entry directly, seeding the recursion budget
        // with the element count; the instantiation (driver, partition,
        // ninther, insertion sort, heap fallback) is catalogued on
        // legacy/algorithms/Sort.h. Units at equal distance are taken in the
        // order that algorithm leaves them, which the modern `std::sort` does
        // not reproduce.
        fa::sort(
          nearbyUnits.begin(),
          nearbyUnits.end(),
          [](const PlatoonUnitSearchEntry& lhs, const PlatoonUnitSearchEntry& rhs) noexcept {
          return lhs.distanceSq < rhs.distanceSq;
        }
        );

        int added = 0;
        for (const PlatoonUnitSearchEntry& candidate : nearbyUnits) {
          (void)ref.Add(candidate.unit);
          if (++added == requiredSize) {
            break;
          }
        }
      }

      newPlatoon->mArmy->RemoveUnitsFromPlatoons(&ref);

      // A missing squad is created named after the row's [5] formation string,
      // not the [4] squad-class string.
      CSquad* squad = newPlatoon->GetSquad(squadClass);
      if (squad == nullptr) {
        squad = CSquad::AllocateOnPlatoon(newPlatoon, squadClass, formationObject.GetString());
      }
      newPlatoon->AppendUnitsToSquad(squad, ref);
    }

    // Returns the new platoon's own script object (`CScriptObject::mLuaObj`),
    // not its cached unit list.
    newPlatoon->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonCanFormPlatoonL`.
   */
  int cfunc_CPlatoonCanFormPlatoon(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonCanFormPlatoonL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:CanFormPlatoon()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonCanFormPlatoon_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "CanFormPlatoon",
      &cfunc_CPlatoonCanFormPlatoon,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kCanFormPlatoonHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFormPlatoonL`.
   */
  int cfunc_CPlatoonFormPlatoon(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFormPlatoonL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FormPlatoon()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFormPlatoon_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FormPlatoon",
      &cfunc_CPlatoonFormPlatoon,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFormPlatoonHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, squadClass, categoryTable)` from Lua, copies category entries into a temporary
   * prioritized-category vector, then replaces the matching squad's prioritized target list.
   */
  int cfunc_CPlatoonSetPrioritizedTargetListL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 3, kSetPrioritizedTargetListHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    fa::vector<EntityCategorySet> prioritizedCategories{};
    const LuaPlus::LuaObject categoryTable(LuaPlus::LuaStackObject(state, 3));
    if (categoryTable.IsTable()) {
      const int categoryCount = categoryTable.GetCount();
      for (int categoryIndex = 1; categoryIndex <= categoryCount; ++categoryIndex) {
        const LuaPlus::LuaObject categoryObject = categoryTable[categoryIndex];
        if (
          EntityCategorySet* const categorySet = func_GetCObj_EntityCategory(categoryObject); categorySet != nullptr
        ) {
          moho::PushBackEntityCategorySetVector(prioritizedCategories, *categorySet);
        }
      }

      platoon->SetPrioritizedTargetList(squadClass, prioritizedCategories);
    }

    return 0;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonSetPrioritizedTargetListL`.
   */
  int cfunc_CPlatoonSetPrioritizedTargetList(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonSetPrioritizedTargetListL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:SetPrioritizedTargetList()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonSetPrioritizedTargetList_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "SetPrioritizedTargetList",
      &cfunc_CPlatoonSetPrioritizedTargetList,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kSetPrioritizedTargetListHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFindPrioritizedUnitL`.
   */
  int cfunc_CPlatoonFindPrioritizedUnit(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFindPrioritizedUnitL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FindPrioritizedUnit()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFindPrioritizedUnit_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FindPrioritizedUnit",
      &cfunc_CPlatoonFindPrioritizedUnit,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFindPrioritizedUnitHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, squadClassName, allianceName, canAttack, center, radius)` from Lua, calls
   * `CPlatoon::FindPrioritizedUnit`, and pushes the found unit's Lua object (or nil).
   */
  int cfunc_CPlatoonFindPrioritizedUnitL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 6, kFindPrioritizedUnitHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef squadClassRef{};
    squadClassRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);
    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, squadClassRef);

    EAlliance alliance = static_cast<EAlliance>(0);
    scfa::RRef allianceRef{};
    allianceRef = scfa::MakeRRef<moho::EAlliance>(&alliance);
    const char* const allianceName = lua_tostring(state->m_state, 3);
    if (allianceName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 3);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, allianceName, allianceRef);

    LuaPlus::LuaStackObject canAttackArg(state, 4);
    const bool canAttack = canAttackArg.GetBoolean();

    const LuaPlus::LuaObject centerObject(LuaPlus::LuaStackObject(state, 5));
    const moho::math::Vector3f center = SCR_FromLuaCopy<moho::math::Vector3<float>>(centerObject);

    LuaPlus::LuaStackObject radiusArg(state, 6);
    if (lua_type(state->m_state, 6) != 3 /* LUA_TNUMBER */) {
      LuaPlus::LuaStackObject::TypeError(&radiusArg, "number");
    }
    const float radius = static_cast<float>(lua_tonumber(radiusArg.m_state->m_state, radiusArg.m_stackIndex));

    Unit* const foundUnit = platoon->FindPrioritizedUnit(squadClass, alliance, canAttack, center, radius);
    if (foundUnit != nullptr) {
      foundUnit->mLuaObj.PushStack(state);
    } else {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
    }
    return 1;
  }

  /**
   * Resolves `(platoon, squadClass, alliance, canAttack, category)` from Lua and
   * returns the nearest matching unit to the requested squad center.
   */
  int cfunc_CPlatoonFindClosestUnitL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 5, kFindClosestUnitHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef squadClassRef{};
    squadClassRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);
    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, squadClassRef);

    EAlliance alliance = static_cast<EAlliance>(0);
    scfa::RRef allianceRef{};
    allianceRef = scfa::MakeRRef<moho::EAlliance>(&alliance);
    const char* const allianceName = lua_tostring(state->m_state, 3);
    if (allianceName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 3);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, allianceName, allianceRef);

    LuaPlus::LuaStackObject canAttackArg(state, 4);
    const bool canAttack = canAttackArg.GetBoolean();

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 5));
    EntityCategorySet* const category = func_GetCObj_EntityCategory(categoryObject);

    Unit* const foundUnit = platoon->FindClosestUnit(category, COMPARE_Closest, squadClass, alliance, canAttack);
    if (foundUnit != nullptr) {
      foundUnit->mLuaObj.PushStack(state);
    } else {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
    }
    return 1;
  }

  /**
   * Twin of `cfunc_CPlatoonFindClosestUnitL` selecting the furthest matching
   * unit from the requested squad center (COMPARE_Furthest).
   */
  int cfunc_CPlatoonFindFurthestUnitL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 5, kFindFurthestUnitHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef squadClassRef{};
    squadClassRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);
    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, squadClassRef);

    EAlliance alliance = static_cast<EAlliance>(0);
    scfa::RRef allianceRef{};
    allianceRef = scfa::MakeRRef<moho::EAlliance>(&alliance);
    const char* const allianceName = lua_tostring(state->m_state, 3);
    if (allianceName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 3);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, allianceName, allianceRef);

    LuaPlus::LuaStackObject canAttackArg(state, 4);
    const bool canAttack = canAttackArg.GetBoolean();

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 5));
    EntityCategorySet* const category = func_GetCObj_EntityCategory(categoryObject);

    Unit* const foundUnit = platoon->FindClosestUnit(category, COMPARE_Furthest, squadClass, alliance, canAttack);
    if (foundUnit != nullptr) {
      foundUnit->mLuaObj.PushStack(state);
    } else {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
    }
    return 1;
  }

  /**
   * Twin of `cfunc_CPlatoonFindClosestUnitL` selecting the highest build-value
   * matching unit (COMPARE_HighestValue).
   */
  int cfunc_CPlatoonFindHighestValueUnitL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 5, kFindHighestValueUnitHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef squadClassRef{};
    squadClassRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);
    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, squadClassRef);

    EAlliance alliance = static_cast<EAlliance>(0);
    scfa::RRef allianceRef{};
    allianceRef = scfa::MakeRRef<moho::EAlliance>(&alliance);
    const char* const allianceName = lua_tostring(state->m_state, 3);
    if (allianceName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 3);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, allianceName, allianceRef);

    LuaPlus::LuaStackObject canAttackArg(state, 4);
    const bool canAttack = canAttackArg.GetBoolean();

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 5));
    EntityCategorySet* const category = func_GetCObj_EntityCategory(categoryObject);

    Unit* const foundUnit = platoon->FindClosestUnit(category, COMPARE_HighestValue, squadClass, alliance, canAttack);
    if (foundUnit != nullptr) {
      foundUnit->mLuaObj.PushStack(state);
    } else {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
    }
    return 1;
  }

  /**
   * Like `cfunc_CPlatoonFindClosestUnitL` but references the army's base center (`CAiBrain::CenterOfArmy`) instead of a
   * squad center, calling the leaf query directly with COMPARE_Closest.
   */
  int cfunc_CPlatoonFindClosestUnitToBaseL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 5, kFindClosestUnitToBaseHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef squadClassRef{};
    squadClassRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);
    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, squadClassRef);

    EAlliance alliance = static_cast<EAlliance>(0);
    scfa::RRef allianceRef{};
    allianceRef = scfa::MakeRRef<moho::EAlliance>(&alliance);
    const char* const allianceName = lua_tostring(state->m_state, 3);
    if (allianceName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 3);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, allianceName, allianceRef);

    LuaPlus::LuaStackObject canAttackArg(state, 4);
    const bool canAttack = canAttackArg.GetBoolean();

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 5));
    EntityCategorySet* const category = func_GetCObj_EntityCategory(categoryObject);

    moho::math::Vector3f baseCenter;
    platoon->mArmy->GetArmyBrain()->CenterOfArmy(&baseCenter);

    Unit* const foundUnit =
      platoon->FindClosestUnitToPos(category, COMPARE_Closest, squadClass, alliance, canAttack, baseCenter);
    if (foundUnit != nullptr) {
      foundUnit->mLuaObj.PushStack(state);
    } else {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
    }
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFindClosestUnitL`.
   */
  int cfunc_CPlatoonFindClosestUnit(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFindClosestUnitL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FindClosestUnit()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFindClosestUnit_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FindClosestUnit",
      &cfunc_CPlatoonFindClosestUnit,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFindClosestUnitHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFindClosestUnitToBaseL`.
   */
  int cfunc_CPlatoonFindClosestUnitToBase(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFindClosestUnitToBaseL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FindClosestUnitToBase()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFindClosestUnitToBase_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FindClosestUnitToBase",
      &cfunc_CPlatoonFindClosestUnitToBase,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFindClosestUnitToBaseHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFindFurthestUnitL`.
   */
  int cfunc_CPlatoonFindFurthestUnit(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFindFurthestUnitL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FindFurthestUnit()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFindFurthestUnit_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FindFurthestUnit",
      &cfunc_CPlatoonFindFurthestUnit,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFindFurthestUnitHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFindHighestValueUnitL`.
   */
  int cfunc_CPlatoonFindHighestValueUnit(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFindHighestValueUnitL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FindHighestValueUnit()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFindHighestValueUnit_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FindHighestValueUnit",
      &cfunc_CPlatoonFindHighestValueUnit,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFindHighestValueUnitHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, squadClass, targetUnit)`, finds the first squad in the requested class, and forwards the target
   * to `CSquad::CanAttackTarget`. When the class is absent the Lua callback returns no values.
   */
  int cfunc_CPlatoonCanAttackTargetL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 3, kCanAttackTargetHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = static_cast<ESquadClass>(0);
    scfa::RRef enumRef{};
    enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

    const char* const squadClassName = lua_tostring(state->m_state, 2);
    if (squadClassName == nullptr) {
      LuaPlus::LuaStackObject typeErrorArg(state, 2);
      LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
    }
    SCR_GetEnum(state, squadClassName, enumRef);

    CSquad* const squad = platoon->GetSquad(squadClass);
    if (squad == nullptr) {
      return 0;
    }

    const LuaPlus::LuaObject targetObject(LuaPlus::LuaStackObject(state, 3));
    Unit* const targetUnit = SCR_FromLua_Unit(targetObject);
    const bool canAttack = squad->CanAttackTarget(targetUnit);

    lua_pushboolean(state->m_state, canAttack ? 1 : 0);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonCanAttackTargetL`.
   */
  int cfunc_CPlatoonCanAttackTarget(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonCanAttackTargetL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:CanAttackTarget()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonCanAttackTarget_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "CanAttackTarget",
      &cfunc_CPlatoonCanAttackTarget,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kCanAttackTargetHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonStopL`.
   */
  int cfunc_CPlatoonStop(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonStopL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon [, squadClass])` and dispatches `CPlatoon::Stop` with
   * default squad class `6` (all squads) when arg#2 is omitted.
   */
  int cfunc_CPlatoonStopL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 1 || argumentCount > 2) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kStopHelpText, 1, 2, argumentCount
      );
    }

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    ESquadClass squadClass = kAllSquadClasses;
    if (argumentCount > 1) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* squadClassName = lua_tostring(state->m_state, 2);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 2);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }

      SCR_GetEnum(state, squadClassName, enumRef);
    }

    platoon->Stop(squadClass);
    return 0;
  }

  /**
   * Publishes the `CPlatoon:Stop()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonStop_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "Stop",
      &cfunc_CPlatoonStop,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kStopHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, targetEntity[, squadClass])` and issues the attack via `CPlatoon::AttackTarget`, returning the
   * issued commands as a Lua array. The squad class defaults to the all-classes sentinel; arg 3 overrides it.
   */
  int cfunc_CPlatoonAttackTargetL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 3) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kAttackTargetHelpText, 2, 3, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject targetObject(LuaPlus::LuaStackObject(state, 2));
    Entity* const target = SCR_FromLua_Entity(targetObject, state);

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 2) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 3);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 3);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }
      SCR_GetEnum(state, squadClassName, enumRef);
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->AttackTarget(target, squadClass);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonAttackTargetL`.
   */
  int cfunc_CPlatoonAttackTarget(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonAttackTargetL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:AttackTarget()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonAttackTarget_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "AttackTarget",
      &cfunc_CPlatoonAttackTarget,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kAttackTargetHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, targetEntity, useTransports[, squadClass])` and issues the move via `CPlatoon::MoveToTarget`,
   * returning the issued commands as a Lua array.
   */
  int cfunc_CPlatoonMoveToTargetL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 4) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kMoveToTargetHelpText, 2, 4, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject targetObject(LuaPlus::LuaStackObject(state, 2));
    Entity* const target = SCR_FromLua_Entity(targetObject, state);

    LuaPlus::LuaStackObject useTransportsArg(state, 3);
    const bool useTransports = useTransportsArg.GetBoolean();

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 3) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 4);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 4);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }
      SCR_GetEnum(state, squadClassName, enumRef);
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->MoveToTarget(target, useTransports, squadClass);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonMoveToTargetL`.
   */
  int cfunc_CPlatoonMoveToTarget(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonMoveToTargetL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:MoveToTarget()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonMoveToTarget_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "MoveToTarget",
      &cfunc_CPlatoonMoveToTarget,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kMoveToTargetHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, point, useTransports[, squadClass])`, validates the point, and issues the move via
   * `CPlatoon::MoveToLocation`, returning the issued commands as a Lua array.
   */
  int cfunc_CPlatoonMoveToLocationL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 4) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kMoveToLocationHelpText, 2, 4, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject locationObject(LuaPlus::LuaStackObject(state, 2));
    moho::math::Vector3f targetPoint = SCR_FromLuaCopy<moho::math::Vector3<float>>(locationObject);

    LuaPlus::LuaStackObject useTransportsArg(state, 3);
    const bool useTransports = useTransportsArg.GetBoolean();

    if (!IsValidVector3f(targetPoint)) {
      LuaPlus::LuaState::Error(state, "Platoon:MoveToTarget The given target point is invalid");
    }

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 3) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 4);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 4);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }
      SCR_GetEnum(state, squadClassName, enumRef);
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->MoveToLocation(targetPoint, useTransports, squadClass);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonMoveToLocationL`.
   */
  int cfunc_CPlatoonMoveToLocation(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonMoveToLocationL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:MoveToLocation()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonMoveToLocation_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "MoveToLocation",
      &cfunc_CPlatoonMoveToLocation,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kMoveToLocationHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, location[, squadClass])`, validates the point, issues the aggressive-move orders via
   * `CPlatoon::AggressiveMoveToLocation`, returns the issued commands as a Lua array.
   */
  int cfunc_CPlatoonAggressiveMoveToLocationL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 3) {
      LuaPlus::LuaState::Error(
        state,
        "%s\n  accepts %d to %d arguments, but received %d",
        kAggressiveMoveToLocationHelpText,
        2,
        3,
        argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject locationObject(LuaPlus::LuaStackObject(state, 2));
    moho::math::Vector3f targetPoint = SCR_FromLuaCopy<moho::math::Vector3<float>>(locationObject);
    if (!IsValidVector3f(targetPoint)) {
      LuaPlus::LuaState::Error(state, "Platoon:AggressiveMoveToLocation The given target point is invalid");
    }

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 2) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 3);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 3);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }
      SCR_GetEnum(state, squadClassName, enumRef);
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->AggressiveMoveToLocation(targetPoint, squadClass);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonAggressiveMoveToLocationL`.
   */
  int cfunc_CPlatoonAggressiveMoveToLocation(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonAggressiveMoveToLocationL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:AggressiveMoveToLocation()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonAggressiveMoveToLocation_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "AggressiveMoveToLocation",
      &cfunc_CPlatoonAggressiveMoveToLocation,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kAggressiveMoveToLocationHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, location)`, validates the point, issues the ferry orders via `CPlatoon::FerryToLocation`, returns
   * the issued commands as a Lua array, then releases the weak command links.
   */
  int cfunc_CPlatoonFerryToLocationL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kFerryToLocationHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject locationObject(LuaPlus::LuaStackObject(state, 2));
    moho::math::Vector3f targetPos = SCR_FromLuaCopy<moho::math::Vector3f>(locationObject);
    if (!IsValidVector3f(targetPos)) {
      LuaPlus::LuaState::Error(state, "Platoon:FerryToLocation The given target point is invalid");
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->FerryToLocation(targetPos);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonFerryToLocationL`.
   */
  int cfunc_CPlatoonFerryToLocation(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonFerryToLocationL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:FerryToLocation()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonFerryToLocation_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "FerryToLocation",
      &cfunc_CPlatoonFerryToLocation,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kFerryToLocationHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonLoadUnitsL`.
   */
  int cfunc_CPlatoonLoadUnits(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonLoadUnitsL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:LoadUnits()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonLoadUnits_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "LoadUnits",
      &cfunc_CPlatoonLoadUnits,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kLoadUnitsHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, category)`, issues platoon transport-load commands, builds a Lua array of resulting command
   * objects, and unlinks temporary weak command links before returning.
   */
  int cfunc_CPlatoonLoadUnitsL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kLoadUnitsHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 2));
    EntityCategorySet* const categorySet = func_GetCObj_EntityCategory(categoryObject);

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->LoadUnits(categorySet);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Parses `(platoon, category, location)`, resolves the reflected `EntityCategorySet`, validates the point, issues the
   * unload orders via `CPlatoon::UnloadUnitsAtLocation`, returns the issued commands as a Lua array.
   */
  int cfunc_CPlatoonUnloadUnitsAtLocationL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 3, kUnloadUnitsAtLocationHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 2));
    const EntityCategorySet* const category = func_GetCObj_EntityCategory(categoryObject);

    const LuaPlus::LuaObject locationObject(LuaPlus::LuaStackObject(state, 3));
    moho::math::Vector3f targetPos = SCR_FromLuaCopy<moho::math::Vector3f>(locationObject);
    if (!IsValidVector3f(targetPos)) {
      LuaPlus::LuaState::Error(state, "Platoon:UnloadUnitsAtLocation The given target point is invalid");
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->UnloadUnitsAtLocation(category, targetPos);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonUnloadUnitsAtLocationL`.
   */
  int cfunc_CPlatoonUnloadUnitsAtLocation(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonUnloadUnitsAtLocationL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:UnloadUnitsAtLocation()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonUnloadUnitsAtLocation_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "UnloadUnitsAtLocation",
      &cfunc_CPlatoonUnloadUnitsAtLocation,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kUnloadUnitsAtLocationHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, location)`, validates the point, issues the unload orders via `CPlatoon::UnloadAllAtLocation`,
   * returns the issued commands as a Lua array, then releases the weak command links.
   */
  int cfunc_CPlatoonUnloadAllAtLocationL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kUnloadAllAtLocationHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject locationObject(LuaPlus::LuaStackObject(state, 2));
    const moho::math::Vector3f targetPos = SCR_FromLuaCopy<moho::math::Vector3f>(locationObject);
    if (!IsValidVector3f(targetPos)) {
      LuaPlus::LuaState::Error(state, "Platoon:UnloadAllAtLocation The given target point is invalid");
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->UnloadAllAtLocation(targetPos);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonUnloadAllAtLocationL`.
   */
  int cfunc_CPlatoonUnloadAllAtLocation(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonUnloadAllAtLocationL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:UnloadAllAtLocation()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonUnloadAllAtLocation_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "UnloadAllAtLocation",
      &cfunc_CPlatoonUnloadAllAtLocation,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kUnloadAllAtLocationHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, targetPoint[, squadClass])`, validates the point, and issues the patrol via `CPlatoon::Patrol`.
   * The squad class defaults to the all-classes sentinel and is only read from arg 3 when supplied.
   */
  int cfunc_CPlatoonPatrolL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 3) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kPatrolHelpText, 2, 3, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject targetObject(LuaPlus::LuaStackObject(state, 2));
    moho::math::Vector3f targetPoint = SCR_FromLuaCopy<moho::math::Vector3<float>>(targetObject);
    if (!IsValidVector3f(targetPoint)) {
      LuaPlus::LuaState::Error(state, "Platoon:Patrol The given target point is invalid");
    }

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 2) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 3);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 3);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }
      SCR_GetEnum(state, squadClassName, enumRef);
    }

    platoon->Patrol(targetPoint, squadClass);
    return 0;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonPatrolL`.
   */
  int cfunc_CPlatoonPatrol(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonPatrolL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:Patrol()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonPatrol_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "Patrol",
      &cfunc_CPlatoonPatrol,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kPatrolHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, targetUnit, [squadClass])`, issues guard orders on the platoon via `CPlatoon::GuardTarget`,
   * returns the issued commands as a Lua array, then releases the weak command links.
   */
  int cfunc_CPlatoonGuardTargetL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 3) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kGuardTargetHelpText, 2, 3, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject targetObject(LuaPlus::LuaStackObject(state, 2));
    Unit* const guardTarget = SCR_FromLua_Unit(targetObject);

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 2) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 3);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 3);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }

      SCR_GetEnum(state, squadClassName, enumRef);
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->GuardTarget(guardTarget, squadClass);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGuardTargetL`.
   */
  int cfunc_CPlatoonGuardTarget(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGuardTargetL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:GuardTarget()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGuardTarget_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GuardTarget",
      &cfunc_CPlatoonGuardTarget,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGuardTargetHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, [squadClass])`, and when the platoon is still alive,
   * destroys the selected squads via `CPlatoon::DestroySquads`.
   */
  int cfunc_CPlatoonDestroyL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 1 || argumentCount > 2) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kDestroyHelpText, 1, 2, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (platoon != nullptr) {
      ESquadClass squadClass = kAllSquadClasses;
      if (lua_gettop(state->m_state) > 1) {
        scfa::RRef enumRef{};
        enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

        const char* const squadClassName = lua_tostring(state->m_state, 2);
        if (squadClassName == nullptr) {
          LuaPlus::LuaStackObject typeErrorArg(state, 2);
          LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
        }

        SCR_GetEnum(state, squadClassName, enumRef);
      }

      platoon->DestroySquads(squadClass);
    }

    return 0;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonDestroyL`.
   */
  int cfunc_CPlatoonDestroy(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonDestroyL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:Destroy()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonDestroy_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "Destroy",
      &cfunc_CPlatoonDestroy,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kDestroyHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon)`, gathers the platoon's ferry beacons via
   * `CPlatoon::GetFerryBeacons`, and returns them as a Lua array of unit objects.
   */
  int cfunc_CPlatoonGetFerryBeaconsL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetFerryBeaconsHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    EntitySetTemplate<Unit> ferryBeacons{};
    platoon->GetFerryBeacons(ferryBeacons);

    LuaPlus::LuaObject beaconTable{};
    beaconTable.AssignNewTable(state, static_cast<int>(ferryBeacons.Size()), 0);

    int beaconIndex = 1;
    for (Entity* const* entry = ferryBeacons.mVec.begin(); entry != ferryBeacons.mVec.end(); ++entry) {
      Unit* const beacon = static_cast<Unit*>(*entry);
      if (beacon == nullptr) {
        continue;
      }
      LuaPlus::LuaObject beaconObject = beacon->GetLuaObject();
      beaconTable.Insert(beaconIndex, beaconObject);
      ++beaconIndex;
    }

    beaconTable.PushStack(state);
    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetFerryBeaconsL`.
   */
  int cfunc_CPlatoonGetFerryBeacons(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetFerryBeaconsL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:GetFerryBeacons()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetFerryBeacons_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetFerryBeacons",
      &cfunc_CPlatoonGetFerryBeacons,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetFerryBeaconsHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, category, beacon)`, resolves the reflected `EntityCategorySet` and the beacon unit, issues the
   * load orders via `CPlatoon::UseFerryBeacon`, returns the issued commands as a Lua array.
   */
  int cfunc_CPlatoonUseFerryBeaconL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 3, kUseFerryBeaconHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 2));
    const EntityCategorySet* const category = func_GetCObj_EntityCategory(categoryObject);

    const LuaPlus::LuaObject beaconObject(LuaPlus::LuaStackObject(state, 3));
    Unit* const beacon = SCR_FromLua_Unit(beaconObject);

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->UseFerryBeacon(category, beacon);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonUseFerryBeaconL`.
   */
  int cfunc_CPlatoonUseFerryBeacon(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonUseFerryBeaconL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:UseFerryBeacon()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonUseFerryBeacon_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "UseFerryBeacon",
      &cfunc_CPlatoonUseFerryBeacon,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kUseFerryBeaconHelpText
    );
    return &binder;
  }

  /**
   * Parses `(platoon, teleporterUnit, [squadClass])`, issues the teleporter-load orders via `CPlatoon::UseTeleporter`,
   * returns the issued commands as a Lua array, then releases the weak command links.
   */
  int cfunc_CPlatoonUseTeleporterL(
    LuaPlus::LuaState* const state
  )
  {
    const int argumentCount = lua_gettop(state->m_state);
    if (argumentCount < 2 || argumentCount > 3) {
      LuaPlus::LuaState::Error(
        state, "%s\n  accepts %d to %d arguments, but received %d", kUseTeleporterHelpText, 2, 3, argumentCount
      );
    }

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    const LuaPlus::LuaObject teleporterObject(LuaPlus::LuaStackObject(state, 2));
    Unit* const teleporter = SCR_FromLua_Unit(teleporterObject);

    ESquadClass squadClass = kAllSquadClasses;
    if (lua_gettop(state->m_state) > 2) {
      scfa::RRef enumRef{};
      enumRef = scfa::MakeRRef<moho::ESquadClass>(&squadClass);

      const char* const squadClassName = lua_tostring(state->m_state, 3);
      if (squadClassName == nullptr) {
        LuaPlus::LuaStackObject typeErrorArg(state, 3);
        LuaPlus::LuaStackObject::TypeError(&typeErrorArg, "string");
      }

      SCR_GetEnum(state, squadClassName, enumRef);
    }

    fa::vector<WeakPtr<CUnitCommand>> issuedCommands = platoon->UseTeleporter(teleporter, squadClass);

    LuaPlus::LuaObject commandTable{};
    commandTable.AssignNewTable(state, static_cast<int>(issuedCommands.size()), 0);

    // Appends each command's own script object (`Insert(obj)` on
    // `CScriptObject::mLuaObj`); `mArgs` is unbound for
    // platoon-issued commands and tripped `m_state == obj.m_state`.
    for (const WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      CUnitCommand* const command = commandLink.GetObjectPtr();
      commandTable.Insert(command->mLuaObj);
    }

    commandTable.PushStack(state);

    for (WeakPtr<CUnitCommand>& commandLink : issuedCommands) {
      commandLink.ResetFromObject(nullptr);
    }

    return 1;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonUseTeleporterL`.
   */
  int cfunc_CPlatoonUseTeleporter(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonUseTeleporterL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:UseTeleporter()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonUseTeleporter_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "UseTeleporter",
      &cfunc_CPlatoonUseTeleporter,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kUseTeleporterHelpText
    );
    return &binder;
  }

  /**
   * Resolves `(platoon, formationName)` from Lua, maps `"None"` to empty text,
   * and stores the formation override.
   */
  int cfunc_CPlatoonSetPlatoonFormationOverrideL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kSetPlatoonFormationOverrideHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoon(platoonObject, state);

    LuaPlus::LuaStackObject formationArg(state, 2);
    const char* formationText = lua_tostring(state->m_state, 2);
    if (formationText == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&formationArg, "string");
      formationText = "";
    }

    fa::string formationOverride{};
    if (_stricmp(formationText, "None") != 0) {
      formationOverride.assign(formationText);
    }

    platoon->SetPlatoonFormationOverride(formationOverride);
    return 0;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonSetPlatoonFormationOverrideL`.
   */
  int cfunc_CPlatoonSetPlatoonFormationOverride(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonSetPlatoonFormationOverrideL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the `CPlatoon:SetPlatoonFormationOverride()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonSetPlatoonFormationOverride_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "SetPlatoonFormationOverride",
      &cfunc_CPlatoonSetPlatoonFormationOverride,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kSetPlatoonFormationOverrideHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonGetPlatoonLifetimeStatsL`.
   */
  int cfunc_CPlatoonGetPlatoonLifetimeStats(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonGetPlatoonLifetimeStatsL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one platoon and pushes its four lifetime stats (kills, losses, damage dealt, damage received), or
   * `nil` when the platoon object is absent.
   */
  int cfunc_CPlatoonGetPlatoonLifetimeStatsL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kGetPlatoonLifetimeStatsHelpText);

    const LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (platoon == nullptr) {
      lua_pushnil(state->m_state);
      (void)lua_gettop(state->m_state);
      return 1;
    }

    lua_pushnumber(state->m_state, static_cast<float>(platoon->GetKills()));
    (void)lua_gettop(state->m_state);
    lua_pushnumber(state->m_state, static_cast<float>(platoon->GetLosses()));
    (void)lua_gettop(state->m_state);
    lua_pushnumber(state->m_state, platoon->GetDamageDealt());
    (void)lua_gettop(state->m_state);
    lua_pushnumber(state->m_state, platoon->GetDamageReceived());
    (void)lua_gettop(state->m_state);
    return 4;
  }

  /**
   * Publishes the `CPlatoon:GetPlatoonLifetimeStats()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonGetPlatoonLifetimeStats_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "GetPlatoonLifetimeStats",
      &cfunc_CPlatoonGetPlatoonLifetimeStats,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kGetPlatoonLifetimeStatsHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonCalculatePlatoonThreatL`.
   */
  int cfunc_CPlatoonCalculatePlatoonThreat(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonCalculatePlatoonThreatL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, threatType, category)` and returns total threat across
   * live platoon units matching the requested category.
   */
  int cfunc_CPlatoonCalculatePlatoonThreatL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 3, kCalculatePlatoonThreatHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (!platoon) {
      lua_pushnumber(state->m_state, 0.0f);
      return 1;
    }

    LuaPlus::LuaStackObject threatTypeArg(state, 2);
    const char* const threatTypeName = lua_tostring(state->m_state, 2);
    if (threatTypeName == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&threatTypeArg, "string");
    }

    LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 3));
    const EntityCategorySet* const categorySet = func_GetCObj_EntityCategory(categoryObject);
    const PlatoonThreatType threatType = ParsePlatoonThreatType(threatTypeName);

    EntitySetTemplate<Unit> platoonUnits = platoon->GetPlatoonUnits();

    float totalThreat = 0.0f;
    for (moho::Entity* const* entityIt = platoonUnits.mVec.begin(); entityIt != platoonUnits.mVec.end(); ++entityIt) {
      const Unit* const unit = static_cast<Unit*>(*entityIt);
      if (!IsThreatCandidateUnit(unit)) {
        continue;
      }

      const RUnitBlueprint* const unitBlueprint = unit->GetBlueprint();
      if (!BlueprintMatchesCategory(unitBlueprint, categorySet)) {
        continue;
      }

      totalThreat = AddBlueprintThreat(totalThreat, *unitBlueprint, threatType);
    }

    lua_pushnumber(state->m_state, totalThreat);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:CalculatePlatoonThreat()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonCalculatePlatoonThreat_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "CalculatePlatoonThreat",
      &cfunc_CPlatoonCalculatePlatoonThreat,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kCalculatePlatoonThreatHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonCalculatePlatoonThreatAroundPositionL`.
   */
  int cfunc_CPlatoonCalculatePlatoonThreatAroundPosition(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonCalculatePlatoonThreatAroundPositionL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, threatType, category, position, radius)` and returns
   * category-filtered threat from live platoon units within 2D radius.
   */
  int cfunc_CPlatoonCalculatePlatoonThreatAroundPositionL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 5, kCalculatePlatoonThreatAroundPositionHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (!platoon) {
      lua_pushnumber(state->m_state, 0.0f);
      return 1;
    }

    LuaPlus::LuaStackObject threatTypeArg(state, 2);
    const char* const threatTypeName = lua_tostring(state->m_state, 2);
    if (threatTypeName == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&threatTypeArg, "string");
    }

    LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 3));
    const EntityCategorySet* const categorySet = func_GetCObj_EntityCategory(categoryObject);

    LuaPlus::LuaObject positionObject(LuaPlus::LuaStackObject(state, 4));
    const moho::math::Vector3f position = SCR_FromLuaCopy<moho::math::Vector3<float>>(positionObject);
    const float radiusSq = ReadSquaredRadiusArg(state, 5);
    const PlatoonThreatType threatType = ParsePlatoonThreatType(threatTypeName);

    EntitySetTemplate<Unit> platoonUnits = platoon->GetPlatoonUnits();

    float totalThreat = 0.0f;
    for (moho::Entity* const* entityIt = platoonUnits.mVec.begin(); entityIt != platoonUnits.mVec.end(); ++entityIt) {
      const Unit* const unit = static_cast<Unit*>(*entityIt);
      if (!IsThreatCandidateUnit(unit)) {
        continue;
      }

      const moho::math::Vector3f& unitPosition = unit->GetPosition();
      const float dx = position.x - unitPosition.x;
      const float dz = position.z - unitPosition.z;
      if ((dx * dx + dz * dz) > radiusSq) {
        continue;
      }

      const RUnitBlueprint* const unitBlueprint = unit->GetBlueprint();
      if (!BlueprintMatchesCategory(unitBlueprint, categorySet)) {
        continue;
      }

      totalThreat = AddBlueprintThreat(totalThreat, *unitBlueprint, threatType);
    }

    lua_pushnumber(state->m_state, totalThreat);
    return 1;
  }

  /**
   * Publishes the `CPlatoon:CalculatePlatoonThreatAroundPosition()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonCalculatePlatoonThreatAroundPosition_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "CalculatePlatoonThreatAroundPosition",
      &cfunc_CPlatoonCalculatePlatoonThreatAroundPosition,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kCalculatePlatoonThreatAroundPositionHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_CPlatoonPlatoonCategoryCountAroundPositionL`.
   */
  int cfunc_CPlatoonPlatoonCategoryCountAroundPosition(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonPlatoonCategoryCountAroundPositionL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, category, position, radius)` and counts live platoon
   * units matching the category within 2D radius.
   */
  int cfunc_CPlatoonPlatoonCategoryCountAroundPositionL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 4, kPlatoonCategoryCountAroundPositionHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (!platoon) {
      lua_pushnumber(state->m_state, 0.0f);
      return 1;
    }

    LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 2));
    const EntityCategorySet* const categorySet = func_GetCObj_EntityCategory(categoryObject);
    LuaPlus::LuaObject positionObject(LuaPlus::LuaStackObject(state, 3));
    const moho::math::Vector3f position = SCR_FromLuaCopy<moho::math::Vector3<float>>(positionObject);
    const float radiusSq = ReadSquaredRadiusArg(state, 4);

    EntitySetTemplate<Unit> platoonUnits = platoon->GetPlatoonUnits();

    int matchingCount = 0;
    for (moho::Entity* const* entityIt = platoonUnits.mVec.begin(); entityIt != platoonUnits.mVec.end(); ++entityIt) {
      const Unit* const unit = static_cast<Unit*>(*entityIt);
      if (!IsThreatCandidateUnit(unit)) {
        continue;
      }

      const moho::math::Vector3f& unitPosition = unit->GetPosition();
      const float dx = position.x - unitPosition.x;
      const float dz = position.z - unitPosition.z;
      if ((dx * dx + dz * dz) > radiusSq) {
        continue;
      }

      const RUnitBlueprint* const unitBlueprint = unit->GetBlueprint();
      if (BlueprintMatchesCategory(unitBlueprint, categorySet)) {
        ++matchingCount;
      }
    }

    lua_pushnumber(state->m_state, static_cast<float>(matchingCount));
    return 1;
  }

  /**
   * Publishes the `CPlatoon:PlatoonCategoryCountAroundPosition()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonPlatoonCategoryCountAroundPosition_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "PlatoonCategoryCountAroundPosition",
      &cfunc_CPlatoonPlatoonCategoryCountAroundPosition,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kPlatoonCategoryCountAroundPositionHelpText
    );
    return &binder;
  }

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CPlatoonPlatoonCategoryCountL`.
   */
  int cfunc_CPlatoonPlatoonCategoryCount(
    lua_State* const luaContext
  )
  {
    return cfunc_CPlatoonPlatoonCategoryCountL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves `(platoon, category)` and counts live platoon units matching
   * that category.
   */
  int cfunc_CPlatoonPlatoonCategoryCountL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kPlatoonCategoryCountHelpText);

    LuaPlus::LuaObject platoonObject(LuaPlus::LuaStackObject(state, 1));
    CPlatoon* const platoon = SCR_FromLua_CPlatoonOpt(platoonObject, state);
    if (!platoon) {
      lua_pushnumber(state->m_state, 0.0f);
      return 1;
    }

    LuaPlus::LuaObject categoryObject(LuaPlus::LuaStackObject(state, 2));
    const EntityCategorySet* const categorySet = func_GetCObj_EntityCategory(categoryObject);

    EntitySetTemplate<Unit> platoonUnits = platoon->GetPlatoonUnits();

    int matchingCount = 0;
    for (moho::Entity* const* entityIt = platoonUnits.mVec.begin(); entityIt != platoonUnits.mVec.end(); ++entityIt) {
      const Unit* const unit = static_cast<Unit*>(*entityIt);
      if (!IsThreatCandidateUnit(unit)) {
        continue;
      }

      const RUnitBlueprint* const unitBlueprint = unit->GetBlueprint();
      if (BlueprintMatchesCategory(unitBlueprint, categorySet)) {
        ++matchingCount;
      }
    }

    lua_pushnumber(state->m_state, static_cast<float>(matchingCount));
    return 1;
  }

  /**
   * Publishes the `CPlatoon:PlatoonCategoryCount()` Lua binder form.
   */
  CScrLuaInitForm* func_CPlatoonPlatoonCategoryCount_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      SimLuaInitSet(),
      "PlatoonCategoryCount",
      &cfunc_CPlatoonPlatoonCategoryCount,
      &CScrLuaMetatableFactory<CPlatoon>::Instance(),
      "CPlatoon",
      kPlatoonCategoryCountHelpText
    );
    return &binder;
  }
} // namespace moho
