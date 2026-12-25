// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/ScrLuaUserData.h"
#include "moho/sim/ManipulatorLuaFunctionThunks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/math/Vector3.h"
#include "moho/animation/CAniActor.h"
#include "moho/animation/IAniManipulator.h"
#include "moho/entity/Entity.h"
#include "lua/LuaObject.h"
#include "moho/ai/CAimManipulator.h"
#include "moho/ai/CBuilderArmManipulator.h"
#include "moho/animation/CRotateManipulator.h"
#include "moho/animation/CThrustManipulator.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/misc/WeakPtr.h"
#include "moho/script/CScriptEvent.h"
#include "moho/script/CScriptObject.h"
#include "moho/unit/core/Unit.h"
#include "moho/unit/core/UnitWeapon.h"

struct lua_State;

namespace moho
{
  class CAimManipulator;
  class CBoneEntityManipulator;
  class CBuilderArmManipulator;
  class CFootPlantManipulator;
  class CRotateManipulator;
  class CThrustManipulator;
  class Entity;
  class Unit;

  int cfunc_CreateAimController(lua_State* luaContext);
  int cfunc_CreateAimControllerL(LuaPlus::LuaState* state);
  int cfunc_CreateBuilderArmController(lua_State* luaContext);
  int cfunc_CreateBuilderArmControllerL(LuaPlus::LuaState* state);
  int cfunc_CreateFootPlantController(lua_State* luaContext);
  int cfunc_CreateFootPlantControllerL(LuaPlus::LuaState* state);
  int cfunc_CreateThrustController(lua_State* luaContext);
  int cfunc_CreateStorageManip(lua_State* luaContext);
  int cfunc_CBoneEntityManipulatorSetPivot(lua_State* luaContext);
  int cfunc_CBoneEntityManipulatorSetPivotL(LuaPlus::LuaState* state);
  int cfunc_EntityAttachBoneToEntityBone(lua_State* luaContext);
  int cfunc_EntityAttachBoneToEntityBoneL(LuaPlus::LuaState* state);
  int cfunc_CBuilderArmManipulatorSetAimingArc(lua_State* luaContext);
  int cfunc_CBuilderArmManipulatorSetAimingArcL(LuaPlus::LuaState* state);
  int cfunc_CBuilderArmManipulatorGetHeadingPitch(lua_State* luaContext);
  int cfunc_CBuilderArmManipulatorGetHeadingPitchL(LuaPlus::LuaState* state);
  int cfunc_CBuilderArmManipulatorSetHeadingPitch(lua_State* luaContext);
  int cfunc_CBuilderArmManipulatorSetHeadingPitchL(LuaPlus::LuaState* state);
  int cfunc_CRotateManipulatorSetSpinDown(lua_State* luaContext);
  int cfunc_CRotateManipulatorSetGoal(lua_State* luaContext);
  int cfunc_CRotateManipulatorClearGoal(lua_State* luaContext);
  int cfunc_CRotateManipulatorClearGoalL(LuaPlus::LuaState* state);
  int cfunc_CRotateManipulatorSetSpeed(lua_State* luaContext);
  int cfunc_CRotateManipulatorSetTargetSpeed(lua_State* luaContext);
  int cfunc_CRotateManipulatorSetAccel(lua_State* luaContext);
  int cfunc_CRotateManipulatorClearFollowBone(lua_State* luaContext);
  int cfunc_CRotateManipulatorSetFollowBone(lua_State* luaContext);
  int cfunc_CRotateManipulatorGetCurrentAngle(lua_State* luaContext);
  int cfunc_CRotateManipulatorSetCurrentAngle(lua_State* luaContext);
  int cfunc_CThrustManipulatorSetThrustingParam(lua_State* luaContext);
  int cfunc_CThrustManipulatorSetThrustingParamL(LuaPlus::LuaState* state);

  CScrLuaMetatableFactory<CBoneEntityManipulator> CScrLuaMetatableFactory<CBoneEntityManipulator>::sInstance{};
  CScrLuaMetatableFactory<CBuilderArmManipulator> CScrLuaMetatableFactory<CBuilderArmManipulator>::sInstance{};
  CScrLuaMetatableFactory<CFootPlantManipulator> CScrLuaMetatableFactory<CFootPlantManipulator>::sInstance{};
  CScrLuaMetatableFactory<Entity> CScrLuaMetatableFactory<Entity>::sInstance{};
  CScrLuaMetatableFactory<CRotateManipulator> CScrLuaMetatableFactory<CRotateManipulator>::sInstance{};
  CScrLuaMetatableFactory<CThrustManipulator> CScrLuaMetatableFactory<CThrustManipulator>::sInstance{};

  CScrLuaMetatableFactory<CBoneEntityManipulator>::CScrLuaMetatableFactory()
    : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
  {}

  CScrLuaMetatableFactory<CBoneEntityManipulator>& CScrLuaMetatableFactory<CBoneEntityManipulator>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CBoneEntityManipulator>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  CScrLuaMetatableFactory<CBuilderArmManipulator>::CScrLuaMetatableFactory()
    : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
  {}

  CScrLuaMetatableFactory<CBuilderArmManipulator>& CScrLuaMetatableFactory<CBuilderArmManipulator>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CBuilderArmManipulator>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  CScrLuaMetatableFactory<CFootPlantManipulator>::CScrLuaMetatableFactory()
    : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
  {}

  CScrLuaMetatableFactory<CFootPlantManipulator>& CScrLuaMetatableFactory<CFootPlantManipulator>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CFootPlantManipulator>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  CScrLuaMetatableFactory<Entity>::CScrLuaMetatableFactory()
    : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
  {}

  CScrLuaMetatableFactory<Entity>& CScrLuaMetatableFactory<Entity>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<Entity>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  CScrLuaMetatableFactory<CRotateManipulator>::CScrLuaMetatableFactory()
    : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
  {}

  CScrLuaMetatableFactory<CRotateManipulator>& CScrLuaMetatableFactory<CRotateManipulator>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CRotateManipulator>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  CScrLuaMetatableFactory<CThrustManipulator>::CScrLuaMetatableFactory()
    : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
  {}

  CScrLuaMetatableFactory<CThrustManipulator>& CScrLuaMetatableFactory<CThrustManipulator>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CThrustManipulator>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  LuaPlus::LuaObject CreateRotateManipulatorLuaMetatable(
    LuaPlus::LuaState* const state
  )
  {
    return CScrLuaMetatableFactory<CRotateManipulator>::Instance().Get(state);
  }

  /**
   * Writes the `CBuilderArmManipulator` metatable Lua object into `object` and
   * returns the same destination pointer.
   */
  LuaPlus::LuaObject* func_CreateLuaBuilderArmObject(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    *object = CScrLuaMetatableFactory<CBuilderArmManipulator>::Instance().Get(state);
    return object;
  }

  /**
   * Writes the `CAimManipulator` metatable Lua object into `object` and
   * returns the same destination pointer.
   */
  LuaPlus::LuaObject* func_CreateLuaAimManipulatorObject(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    *object = CScrLuaMetatableFactory<CAimManipulator>::Instance().Get(state);
    return object;
  }

  /**
   * Writes the `CBoneEntityManipulator` metatable Lua object into `object` and
   * returns the same destination pointer.
   */
  LuaPlus::LuaObject* func_CreateLuaBoneEntityManipulatorObject(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    *object = CScrLuaMetatableFactory<CBoneEntityManipulator>::Instance().Get(state);
    return object;
  }

  /**
   * Writes the `CFootPlantManipulator` metatable Lua object into `object` and
   * returns the same destination pointer.
   */
  LuaPlus::LuaObject* func_CreateLuaFootPlantManipulatorObject(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    *object = CScrLuaMetatableFactory<CFootPlantManipulator>::Instance().Get(state);
    return object;
  }

  /**
   * Writes the `CThrustManipulator` metatable Lua object into `object` and
   * returns the same destination pointer.
   */
  LuaPlus::LuaObject* func_CreateLuaCThrustManipulator(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    *object = CScrLuaMetatableFactory<CThrustManipulator>::Instance().Get(state);
    return object;
  }
} // namespace moho

namespace
{
  constexpr const char* kGlobalLuaFactoryClassName = "<global>";
  constexpr const char* kCreateStorageManipName = "CreateStorageManip";
  constexpr const char* kCreateStorageManipHelpText =
    "CreateStorageManip(unit, bone, resouceName, minX, minY, minZ, maxX, maxY, maxZ)";
  constexpr const char* kCreateAimControllerName = "CreateAimController";
  constexpr const char* kCreateAimControllerHelpText =
    "CreateAimController(weapon, label, turretBone, [barrelBone], [muzzleBone])";
  constexpr const char* kCreateBuilderArmControllerName = "CreateBuilderArmController";
  constexpr const char* kCreateBuilderArmControllerHelpText =
    "CreateBuilderArmController(unit,turretBone, [barrelBone], [aimBone])";
  constexpr const char* kCreateFootPlantControllerName = "CreateFootPlantController";
  constexpr const char* kCreateFootPlantControllerHelpText =
    "CreateFootPlantController(unit, footBone, kneeBone, hipBone, [straightLegs], [maxFootFall])";
  constexpr const char* kCreateThrustControllerName = "CreateThrustController";
  constexpr const char* kCreateThrustControllerHelpText = "CreateThrustController(unit, label, thrustBone)";

  constexpr const char* kCBoneEntityManipulatorSetPivotName = "SetPivot";
  constexpr const char* kCBoneEntityManipulatorSetPivotClassName = "CBoneEntityManipulator";
  constexpr const char* kCBoneEntityManipulatorSetPivotHelpText =
    "manip:SetPivot(x,y,z) -- Set the pivot point of the attached bone";

  constexpr const char* kEntityAttachBoneToEntityBoneName = "AttachBoneToEntityBone";
  constexpr const char* kEntityAttachBoneToEntityBoneClassName = "Entity";
  constexpr const char* kEntityAttachBoneToEntityBoneHelpText =
    "Attach a unit bone position to an entity bone position";

  constexpr const char* kCBuilderArmManipulatorSetAimingArcName = "SetAimingArc";
  constexpr const char* kCBuilderArmManipulatorClassName = "CBuilderArmManipulator";
  constexpr const char* kCBuilderArmManipulatorSetAimingArcHelpText =
    "BuilderArmManipulator:SetAimingArc(minHeading, maxHeading, headingMaxSlew, minPitch, maxPitch, pitchMaxSlew)";

  constexpr const char* kCBuilderArmManipulatorGetHeadingPitchName = "GetHeadingPitch";
  constexpr const char* kCBuilderArmManipulatorGetHeadingPitchHelpText = "CBuilderArmManipulator:GetHeading()";
  constexpr const char* kCBuilderArmManipulatorSetHeadingPitchName = "SetHeadingPitch";
  constexpr const char* kCBuilderArmManipulatorSetHeadingPitchHelpText =
    "CBuilderArmManipulator:SetHeadingPitch( heading, pitch )";
  constexpr float kDegreesToRadians = 0.017453292f;

  constexpr const char* kCRotateManipulatorSetSpinDownName = "SetSpinDown";
  constexpr const char* kCRotateManipulatorSetGoalName = "SetGoal";
  constexpr const char* kCRotateManipulatorClearGoalName = "ClearGoal";
  constexpr const char* kCRotateManipulatorSetSpeedName = "SetSpeed";
  constexpr const char* kCRotateManipulatorSetTargetSpeedName = "SetTargetSpeed";
  constexpr const char* kCRotateManipulatorSetAccelName = "SetAccel";
  constexpr const char* kCRotateManipulatorClearFollowBoneName = "ClearFollowBone";
  constexpr const char* kCRotateManipulatorSetFollowBoneName = "SetFollowBone";
  constexpr const char* kCRotateManipulatorGetCurrentAngleName = "GetCurrentAngle";
  constexpr const char* kCRotateManipulatorSetCurrentAngleName = "SetCurrentAngle";
  constexpr const char* kCRotateManipulatorClassName = "CRotateManipulator";

  constexpr const char* kCRotateManipulatorSetSpinDownHelpText = "RotateManipulator:SetSpinDown(self, flag)";
  constexpr const char* kCRotateManipulatorSetGoalHelpText = "RotateManipulator:SetGoal(self, degrees)";
  constexpr const char* kCRotateManipulatorClearGoalHelpText = "RotateManipulator:ClearGoal()";
  constexpr const char* kCRotateManipulatorSetSpeedHelpText = "RotateManipulator:SetSpeed(self, degrees_per_second)";
  constexpr const char* kCRotateManipulatorSetTargetSpeedHelpText =
    "RotateManipulator:SetTargetSpeed(degrees_per_second)";
  constexpr const char* kCRotateManipulatorSetAccelHelpText = "RotateManipulator:SetAccel(degrees_per_second_squared)";
  constexpr const char* kCRotateManipulatorClearFollowBoneHelpText = "RotateManipulator:ClearFollowBone()";
  constexpr const char* kCRotateManipulatorSetFollowBoneHelpText = "RotateManipulator:SetFollowBone(bone)";
  constexpr const char* kCRotateManipulatorGetCurrentAngleHelpText = "RotateManipulator:GetCurrentAngle()";
  constexpr const char* kCRotateManipulatorSetCurrentAngleHelpText = "RotateManipulator:SetCurrentAngle(angle)";
  constexpr const char* kLuaExpectedRangeWarning = "%s\n  accepts %d to %d arguments, but received %d";
  constexpr const char* kExpectedGameObjectError = "A game object is required. (Did you use '.' where ':' belongs?)";
  constexpr const char* kIncorrectGameObjectTypeError =
    "Wrong type of game object.  (Did you call it using '.' instead of ':'?)";
  constexpr const char* kInvalidRotatorError = "CSpinManipulator:SetGoal: illegal rotator";

  constexpr const char* kCThrustManipulatorSetThrustingParamName = "SetThrustingParam";
  constexpr const char* kCThrustManipulatorClassName = "CThrustManipulator";
  constexpr const char* kCThrustManipulatorSetThrustingParamHelpText =
    "ThrustManipulator:SetThrustingParam(xCapMin, xCapMax, yCapMin, yCapMax, zCapMin, zCapMax, turnForceMult, "
    "turnSpeed)";

  [[nodiscard]] scfa::RType* CachedCRotateManipulatorType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::REF_FindTypeNamed("CRotateManipulator");
    }
    if (!cached) {
      cached = scfa::REF_FindTypeNamed("Moho::CRotateManipulator");
    }
    return cached;
  }

  [[nodiscard]] moho::CRotateManipulator* GetRotateManipulatorOptional(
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
    const scfa::RType* const rotateType = CachedCRotateManipulatorType();
    const scfa::RRef upcast = rotateType ? scfa::REF_UpcastPtr(sourceRef, rotateType) : scfa::RRef{};
    if (!upcast.mObj) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kIncorrectGameObjectTypeError);
      return nullptr;
    }

#if SCFA_ARCH_64BIT
    // Added in our engine implementation (sim_PoseSleep): a script call on a manipulator may change what
    // its pose step does.
    moho::POSE_WakeActor(
      static_cast<moho::IAniManipulator*>(static_cast<moho::CRotateManipulator*>(upcast.mObj))->mOwnerActor
    );
#endif
    return static_cast<moho::CRotateManipulator*>(upcast.mObj);
  }

  [[nodiscard]] float ReadRequiredLuaNumber(
    LuaPlus::LuaState* const state,
    const int stackIndex
  )
  {
    LuaPlus::LuaStackObject stackObject{};
    stackObject.m_state = state;
    stackObject.m_stackIndex = stackIndex;
    if (lua_type(state->m_state, stackIndex) != 3) {
      LuaPlus::LuaObject valueObject(stackObject);
      valueObject.TypeError("number");
    }

    return lua_tonumber(stackObject.m_state->m_state, stackObject.m_stackIndex);
  }

  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardManipulatorLuaThunk() noexcept
  {
    return Target();
  }

  struct ManipulatorLuaFunctionThunksBootstrap
  {
    ManipulatorLuaFunctionThunksBootstrap()
    {
      (void)moho::j_func_CreateAimController_LuaFuncDef();
      (void)moho::register_CAimManipulatorSetFiringArc_LuaFuncDef();
      (void)moho::j_func_CAimManipulatorSetResetPoseTime_LuaFuncDef();
      (void)moho::register_CAimManipulatorOnTarget_LuaFuncDef();
      (void)moho::register_CAimManipulatorSetEnabled_LuaFuncDef();
      (void)moho::j_func_CAimManipulatorGetHeadingPitch_LuaFuncDef();
      (void)moho::j_func_CAimManipulatorSetHeadingPitch_LuaFuncDef();
      (void)moho::j_func_CAimManipulatorSetAimHeadingOffset_LuaFuncDef();
      (void)moho::j_func_CBoneEntityManipulatorSetPivot_LuaFuncDef();
      (void)moho::register_EntityAttachBoneToEntityBone_LuaFuncDef();
      (void)moho::j_func_CreateBuilderArmController_LuaFuncDef();
      (void)moho::j_func_CBuilderArmManipulatorSetAimingArc_LuaFuncDef();
      (void)moho::j_func_CBuilderArmManipulatorGetHeadingPitch_LuaFuncDef();
      (void)moho::j_func_CBuilderArmManipulatorSetHeadingPitch_LuaFuncDef();
      (void)moho::j_func_CreateCollisionDetector_LuaFuncDef();
      (void)moho::j_func_CCollisionManipulatorEnableTerrainCheck_LuaFuncDef();
      (void)moho::j_func_CCollisionManipulatorEnable_LuaFuncDef();
      (void)moho::register_CCollisionManipulatorDisable_LuaFuncDef();
      (void)moho::j_func_CCollisionManipulatorWatchBone_LuaFuncDef();
      (void)moho::register_CreateFootPlantController_LuaFuncDef();
      (void)moho::j_func_IAniManipulatorSetPrecedence_LuaFuncDef();
      (void)moho::register_IAniManipulatorEnable_LuaFuncDef();
      (void)moho::register_IAniManipulatorDisable_LuaFuncDef();
      (void)moho::j_func_IAniManipulatorDestroy_LuaFuncDef();
      (void)moho::j_func_CreateAnimator_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorPlayAnim_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorGetRate_LuaFuncDef();
      (void)moho::j_func_CAnimationManipulatorSetRate_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorGetAnimationFraction_LuaFuncDef();
      (void)moho::j_func_CAnimationManipulatorSetAnimationFraction_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorGetAnimationTime_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorSetAnimationTime_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorGetAnimationDuration_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorSetBoneEnabled_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorSetOverwriteMode_LuaFuncDef();
      (void)moho::j_func_CAnimationManipulatorSetDisableOnSignal_LuaFuncDef();
      (void)moho::register_CAnimationManipulatorSetDirectionalAnim_LuaFuncDef();
      (void)moho::j_func_CreateRotator_LuaFuncDef();
      (void)moho::register_CRotateManipulatorSetSpinDown_LuaFuncDef();
      (void)moho::register_CRotateManipulatorSetGoal_LuaFuncDef();
      (void)moho::j_func_CRotateManipulatorClearGoal_LuaFuncDef();
      (void)moho::j_func_CRotateManipulatorSetSpeed_LuaFuncDef();
      (void)moho::j_func_CRotateManipulatorSetTargetSpeed_LuaFuncDef();
      (void)moho::j_func_CRotateManipulatorSetAccel_LuaFuncDef();
      (void)moho::register_CRotateManipulatorClearFollowBone_LuaFuncDef();
      (void)moho::j_func_CRotateManipulatorSetFollowBone_LuaFuncDef();
      (void)moho::j_func_CRotateManipulatorGetCurrentAngle_LuaFuncDef();
      (void)moho::register_CRotateManipulatorSetCurrentAngle_LuaFuncDef();
      (void)moho::j_func_CreateSlaver_LuaFuncDef();
      (void)moho::register_CSlaveManipulatorSetMaxRate_LuaFuncDef();
      (void)moho::j_func_CreateSlider_LuaFuncDef();
      (void)moho::register_CSlideManipulatorSetWorldUnits_LuaFuncDef();
      (void)moho::register_CSlideManipulatorSetSpeed_LuaFuncDef();
      (void)moho::j_func_CSlideManipulatorSetAcceleration_LuaFuncDef();
      (void)moho::register_CSlideManipulatorSetDeceleration_LuaFuncDef();
      (void)moho::j_func_CSlideManipulatorSetGoal_LuaFuncDef();
      (void)moho::register_CSlideManipulatorBeenDestroyed_LuaFuncDef();
      (void)moho::j_func_CreateStorageManip_LuaFuncDef();
      (void)moho::j_func_CreateThrustController_LuaFuncDef();
      (void)moho::j_func_CThrustManipulatorSetThrustingParam_LuaFuncDef();
    }
  };

  [[maybe_unused]] ManipulatorLuaFunctionThunksBootstrap gManipulatorLuaFunctionThunksBootstrap;
} // namespace

namespace moho
{
  /**
   * Unwraps raw Lua callback state and forwards to
   * `cfunc_CBuilderArmManipulatorSetAimingArcL`.
   */
  int cfunc_CBuilderArmManipulatorSetAimingArc(
    lua_State* const luaContext
  )
  {
    return cfunc_CBuilderArmManipulatorSetAimingArcL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Reads six degree-domain arc parameters from Lua, converts to radians, and
   * updates builder-arm heading/pitch arc lanes.
   */
  int cfunc_CBuilderArmManipulatorSetAimingArcL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 7, kCBuilderArmManipulatorSetAimingArcHelpText);

    const LuaPlus::LuaObject manipulatorObject(LuaPlus::LuaStackObject(state, 1));
    CBuilderArmManipulator* const manipulator = moho::SCR_FromLua_CBuilderArmManipulator(manipulatorObject, state);

    float paramsRadians[6]{};
    for (int index = 0; index < 6; ++index) {
      paramsRadians[index] = ReadRequiredLuaNumber(state, index + 2) * kDegreesToRadians;
    }

    manipulator->SetAimingArc(
      paramsRadians[0],
      paramsRadians[1],
      paramsRadians[2] * 0.1f,
      paramsRadians[3],
      paramsRadians[4],
      paramsRadians[5] * 0.1f
    );
    return 0;
  }

  /**
   * Unwraps raw Lua callback state and forwards to
   * `cfunc_CBuilderArmManipulatorGetHeadingPitchL`.
   */
  int cfunc_CBuilderArmManipulatorGetHeadingPitch(
    lua_State* const luaContext
  )
  {
    return cfunc_CBuilderArmManipulatorGetHeadingPitchL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Pushes current builder-arm heading/pitch values to Lua.
   */
  int cfunc_CBuilderArmManipulatorGetHeadingPitchL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kCBuilderArmManipulatorGetHeadingPitchHelpText);

    const LuaPlus::LuaObject manipulatorObject(LuaPlus::LuaStackObject(state, 1));
    CBuilderArmManipulator* const manipulator = moho::SCR_FromLua_CBuilderArmManipulator(manipulatorObject, state);

    lua_pushnumber(state->m_state, manipulator->mHeading);
    (void)lua_gettop(state->m_state);
    lua_pushnumber(state->m_state, manipulator->mPitch);
    (void)lua_gettop(state->m_state);
    return 2;
  }

  /**
   * Unwraps raw Lua callback state and forwards to
   * `cfunc_CBuilderArmManipulatorSetHeadingPitchL`.
   */
  int cfunc_CBuilderArmManipulatorSetHeadingPitch(
    lua_State* const luaContext
  )
  {
    return cfunc_CBuilderArmManipulatorSetHeadingPitchL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Reads heading/pitch scalar args from Lua and stores them on the builder-arm
   * manipulator runtime lane.
   */
  int cfunc_CBuilderArmManipulatorSetHeadingPitchL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 3, kCBuilderArmManipulatorSetHeadingPitchHelpText);

    const LuaPlus::LuaObject manipulatorObject(LuaPlus::LuaStackObject(state, 1));
    CBuilderArmManipulator* const manipulator = moho::SCR_FromLua_CBuilderArmManipulator(manipulatorObject, state);

    const float pitch = ReadRequiredLuaNumber(state, 3);
    const float heading = ReadRequiredLuaNumber(state, 2);
    manipulator->mHeading = heading;
    manipulator->mPitch = pitch;
    manipulator->ForgetPoseWrites(); // Added in our engine implementation (sim_PoseSteadySkip)
    return 0;
  }

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc_CRotateManipulatorClearGoalL`.
   */
  int cfunc_CRotateManipulatorClearGoal(
    lua_State* const luaContext
  )
  {
    return cfunc_CRotateManipulatorClearGoalL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one rotate manipulator from Lua, clears its goal-armed lane, and
   * raises Lua errors for invalid/mismatched game-object handles.
   */
  int cfunc_CRotateManipulatorClearGoalL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kCRotateManipulatorClearGoalHelpText);

    const LuaPlus::LuaObject manipulatorObject(LuaPlus::LuaStackObject(state, 1));
    moho::CRotateManipulator* const manipulator = GetRotateManipulatorOptional(manipulatorObject, state);
    if (!manipulator) {
      lua_pushstring(state->m_state, kInvalidRotatorError);
      (void)lua_gettop(state->m_state);
      lua_error(state->m_state);
      return 0;
    }

    manipulator->mHasGoal = 0u;
    return 0;
  }

  /**
   * Unwraps raw Lua callback state and forwards to
   * `cfunc_CThrustManipulatorSetThrustingParamL`.
   */
  int cfunc_CThrustManipulatorSetThrustingParam(
    lua_State* const luaContext
  )
  {
    return cfunc_CThrustManipulatorSetThrustingParamL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Validates and reads `SetThrustingParam(...)` numeric arguments from Lua
   * then updates cap ranges plus turn force/speed on one thrust manipulator.
   */
  int cfunc_CThrustManipulatorSetThrustingParamL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 9, kCThrustManipulatorSetThrustingParamHelpText);

    const LuaPlus::LuaObject manipulatorObject(LuaPlus::LuaStackObject(state, 1));
    CThrustManipulator* const manipulator = moho::SCR_FromLua_CThrustManipulator(manipulatorObject, state);

    const float turnSpeed = ReadRequiredLuaNumber(state, 9);
    const float turnForceMult = ReadRequiredLuaNumber(state, 8);
    const float zCapMax = ReadRequiredLuaNumber(state, 7);
    const float yCapMax = ReadRequiredLuaNumber(state, 5);
    const float xCapMax = ReadRequiredLuaNumber(state, 3);
    const float zCapMin = ReadRequiredLuaNumber(state, 6);
    const float yCapMin = ReadRequiredLuaNumber(state, 4);
    const float xCapMin = ReadRequiredLuaNumber(state, 2);

    manipulator->mCapMin.x = xCapMin;
    manipulator->mCapMin.y = yCapMin;
    manipulator->mCapMin.z = zCapMin;
    manipulator->mCapMax.x = xCapMax;
    manipulator->mCapMax.y = yCapMax;
    manipulator->mCapMax.z = zCapMax;
    manipulator->mTurnForceMult = turnForceMult;
    manipulator->mTurnSpeed = turnSpeed;
    return 0;
  }

  /**
   * Unwraps raw Lua callback state and forwards to
   * `cfunc_CBoneEntityManipulatorSetPivotL`.
   */
  int cfunc_CBoneEntityManipulatorSetPivot(
    lua_State* const luaContext
  )
  {
    return cfunc_CBoneEntityManipulatorSetPivotL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Resolves one `CBoneEntityManipulator` from Lua arg 1, reads pivot `(x, y, z)` from Lua args 2-4 as floats, writes
   * them into `manipulator->mPivot`, trims the Lua stack down to the manipulator receiver.
   */
  int cfunc_CBoneEntityManipulatorSetPivotL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 4, kCBoneEntityManipulatorSetPivotHelpText);

    const LuaPlus::LuaObject manipulatorObject(LuaPlus::LuaStackObject(state, 1));
    CBoneEntityManipulator* const manipulator = moho::SCR_FromLua_CBoneEntityManipulator(manipulatorObject, state);

    const float pivotX = ReadRequiredLuaNumber(state, 2);
    const float pivotY = ReadRequiredLuaNumber(state, 3);
    manipulator->mPivot.z = ReadRequiredLuaNumber(state, 4);
    manipulator->mPivot.x = pivotX;
    manipulator->mPivot.y = pivotY;

    lua_settop(state->m_state, 1);
    return 1;
  }

  /**
   * Publishes the `CBoneEntityManipulator:SetPivot(x, y, z)` Lua binder.
   */
  CScrLuaInitForm* func_CBoneEntityManipulatorSetPivot_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCBoneEntityManipulatorSetPivotName,
      &cfunc_CBoneEntityManipulatorSetPivot,
      &CScrLuaMetatableFactory<CBoneEntityManipulator>::Instance(),
      kCBoneEntityManipulatorSetPivotClassName,
      kCBoneEntityManipulatorSetPivotHelpText
    );
    return &binder;
  }

  /**
   * Unwraps the raw Lua callback context to its bound LuaPlus::LuaState and
   * forwards to `cfunc_EntityAttachBoneToEntityBoneL`.
   */
  int cfunc_EntityAttachBoneToEntityBone(
    lua_State* const luaContext
  )
  {
    return cfunc_EntityAttachBoneToEntityBoneL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Reads `(unit, unitBone, targetEntity, targetBone, keepMark)`, resolves the owning unit and its Entity subobject.
   */
  int cfunc_EntityAttachBoneToEntityBoneL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 5, kEntityAttachBoneToEntityBoneHelpText);

    const LuaPlus::LuaObject unitObject(LuaPlus::LuaStackObject(state, 1));
    Unit* const goalUnit = SCR_FromLua_Unit(unitObject);
    Entity* const goalEntity = goalUnit != nullptr ? static_cast<Entity*>(goalUnit) : nullptr;

    LuaPlus::LuaStackObject unitBoneArg(state, 2);
    const int watchedBoneIndex = ENTSCR_ResolveBoneIndex(goalEntity, unitBoneArg, false);

    const LuaPlus::LuaObject targetEntityObject(LuaPlus::LuaStackObject(state, 3));
    Entity* const targetEntity = SCR_FromLua_Entity(targetEntityObject, state);

    LuaPlus::LuaStackObject targetBoneArg(state, 4);
    const int referenceBoneIndex = ENTSCR_ResolveBoneIndex(targetEntity, targetBoneArg, true);

    LuaPlus::LuaStackObject keepMarkArg(state, 5);
    const bool markSkipInterp = keepMarkArg.GetBoolean();

    CBoneEntityManipulator* const manipulator =
      new CBoneEntityManipulator(targetEntity, goalUnit, watchedBoneIndex, referenceBoneIndex, markSkipInterp);
    manipulator->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `Entity:AttachBoneToEntityBone(...)` Lua binder.
   */
  CScrLuaInitForm* func_EntityAttachBoneToEntityBone_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kEntityAttachBoneToEntityBoneName,
      &cfunc_EntityAttachBoneToEntityBone,
      &CScrLuaMetatableFactory<Entity>::Instance(),
      kEntityAttachBoneToEntityBoneClassName,
      kEntityAttachBoneToEntityBoneHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CBuilderArmManipulator:SetAimingArc(...)` Lua binder.
   */
  CScrLuaInitForm* func_CBuilderArmManipulatorSetAimingArc_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCBuilderArmManipulatorSetAimingArcName,
      &cfunc_CBuilderArmManipulatorSetAimingArc,
      &CScrLuaMetatableFactory<CBuilderArmManipulator>::Instance(),
      kCBuilderArmManipulatorClassName,
      kCBuilderArmManipulatorSetAimingArcHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CBuilderArmManipulator:GetHeadingPitch()` Lua binder.
   */
  CScrLuaInitForm* func_CBuilderArmManipulatorGetHeadingPitch_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCBuilderArmManipulatorGetHeadingPitchName,
      &cfunc_CBuilderArmManipulatorGetHeadingPitch,
      &CScrLuaMetatableFactory<CBuilderArmManipulator>::Instance(),
      kCBuilderArmManipulatorClassName,
      kCBuilderArmManipulatorGetHeadingPitchHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CBuilderArmManipulator:SetHeadingPitch(heading, pitch)` Lua
   * binder.
   */
  CScrLuaInitForm* func_CBuilderArmManipulatorSetHeadingPitch_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCBuilderArmManipulatorSetHeadingPitchName,
      &cfunc_CBuilderArmManipulatorSetHeadingPitch,
      &CScrLuaMetatableFactory<CBuilderArmManipulator>::Instance(),
      kCBuilderArmManipulatorClassName,
      kCBuilderArmManipulatorSetHeadingPitchHelpText
    );
    return &binder;
  }

  /**
   * Reads `(weapon, label, turretBone, [barrelBone], [muzzleBone])`, resolves the weapon and requires its owner to have
   * a skeleton, resolves the three bone selectors via `CAniActor::ResolveBoneIndex`.
   */
  int cfunc_CreateAimControllerL(
    LuaPlus::LuaState* const state
  )
  {
    lua_State* const rawState = state->m_state;
    const int argumentCount = lua_gettop(rawState);
    if (argumentCount < 2 || argumentCount > 5) {
      LuaPlus::LuaState::Error(state, kLuaExpectedRangeWarning, kCreateAimControllerHelpText, 2, 5, argumentCount);
    }

    const LuaPlus::LuaObject weaponObject(LuaPlus::LuaStackObject(state, 1));
    UnitWeapon* const weapon = SCR_FromLua_UnitWeapon(weaponObject, state);

    LuaPlus::LuaStackObject labelArg(state, 2);
    const char* const label = lua_tostring(rawState, 2);
    if (label == nullptr) {
      labelArg.TypeError("string");
    }

    CAniActor* const actor = weapon->mUnit->AniActor;
    if (actor == nullptr) {
      LuaPlus::LuaState::Error(state, "Unit lacks a skeleton");
    }

    lua_settop(rawState, 5);

    int boneIndices[3] = {0, 0, 0};
    for (int i = 0; i < 3; ++i) {
      LuaPlus::LuaStackObject boneArg(state, i + 3);
      boneIndices[i] = actor->ResolveBoneIndex(boneArg);
    }
    const std::uint32_t turretBone = static_cast<std::uint32_t>(boneIndices[0]);
    const int barrelBone = boneIndices[1];
    const int muzzleBoneArg = boneIndices[2];

    // Effective muzzle bone: muzzle, then barrel, then turret in priority order.
    // The constructor re-derives this internally; the raw muzzle selector is what
    // is forwarded.
    int effectiveMuzzleBone = muzzleBoneArg;
    if (muzzleBoneArg < 0) {
      effectiveMuzzleBone = barrelBone;
      if (barrelBone < 0) {
        effectiveMuzzleBone = static_cast<int>(turretBone);
      }
    }
    weapon->SetBone(effectiveMuzzleBone);

    CAimManipulator* const manipulator =
      [&] { // Added in our engine implementation: made in the unit's part block (sim_UnitParts)
      const SUnitPartScope partScope(weapon->mUnit);
      return new CAimManipulator(weapon, weapon->mSim, label, turretBone, barrelBone, muzzleBoneArg);
    }();

    manipulator->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Unwraps the raw Lua callback context and forwards to
   * `cfunc_CreateAimControllerL`.
   */
  int cfunc_CreateAimController(
    lua_State* const luaContext
  )
  {
    return cfunc_CreateAimControllerL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the global `CreateAimController(...)` Lua binder.
   */
  CScrLuaInitForm* func_CreateAimController_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCreateAimControllerName,
      &cfunc_CreateAimController,
      nullptr,
      kGlobalLuaFactoryClassName,
      kCreateAimControllerHelpText
    );
    return &binder;
  }

  /**
   * Reads `(unit, bone0, [bone1], [bone2])`, requires the unit to have a skeleton, resolves the three bone selectors
   * via `CAniActor::ResolveBoneIndex`, constructs one new `CBuilderArmManipulator` bound to that unit.
   */
  int cfunc_CreateBuilderArmControllerL(
    LuaPlus::LuaState* const state
  )
  {
    lua_State* const rawState = state->m_state;
    const int argumentCount = lua_gettop(rawState);
    if (argumentCount < 2 || argumentCount > 4) {
      LuaPlus::LuaState::Error(
        state, kLuaExpectedRangeWarning, kCreateBuilderArmControllerHelpText, 2, 4, argumentCount
      );
    }

    const LuaPlus::LuaObject unitObject(LuaPlus::LuaStackObject(state, 1));
    Unit* const unit = SCR_FromLua_Unit(unitObject);

    CAniActor* const actor = unit->AniActor;
    if (actor == nullptr) {
      LuaPlus::LuaState::Error(state, "Unit lacks a skeleton");
    }

    lua_settop(rawState, 4);

    int boneIndices[3] = {0, 0, 0};
    for (int i = 0; i < 3; ++i) {
      LuaPlus::LuaStackObject boneArg(state, i + 2);
      boneIndices[i] = actor->ResolveBoneIndex(boneArg);
    }

    CBuilderArmManipulator* const manipulator =
      [&] { // Added in our engine implementation: made in the unit's part block (sim_UnitParts)
      const SUnitPartScope partScope(unit);
      return new CBuilderArmManipulator(
        unit, unit->SimulationRef, static_cast<std::uint32_t>(boneIndices[0]), boneIndices[1], boneIndices[2]
      );
    }();

    manipulator->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Unwraps the raw Lua callback context and forwards to
   * `cfunc_CreateBuilderArmControllerL`.
   */
  int cfunc_CreateBuilderArmController(
    lua_State* const luaContext
  )
  {
    return cfunc_CreateBuilderArmControllerL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes the global `CreateBuilderArmController(...)` Lua binder.
   */
  CScrLuaInitForm* func_CreateBuilderArmController_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCreateBuilderArmControllerName,
      &cfunc_CreateBuilderArmController,
      nullptr,
      kGlobalLuaFactoryClassName,
      kCreateBuilderArmControllerHelpText
    );
    return &binder;
  }

  /**
   * Publishes the global `CreateFootPlantController(...)` Lua binder.
   */
  CScrLuaInitForm* func_CreateFootPlantController_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCreateFootPlantControllerName,
      &cfunc_CreateFootPlantController,
      nullptr,
      kGlobalLuaFactoryClassName,
      kCreateFootPlantControllerHelpText
    );
    return &binder;
  }

  /**
   * Publishes the global `CreateStorageManip(...)` Lua binder.
   */
  CScrLuaInitForm* func_CreateStorageManip_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCreateStorageManipName,
      &cfunc_CreateStorageManip,
      nullptr,
      kGlobalLuaFactoryClassName,
      kCreateStorageManipHelpText
    );
    return &binder;
  }

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc_CreateFootPlantControllerL`.
   */
  int cfunc_CreateFootPlantController(
    lua_State* const luaContext
  )
  {
    return cfunc_CreateFootPlantControllerL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Reads `(unit, footBone, kneeBone, hipBone, [straightLegs=true], [maxFootFall=0.0])`, resolves the unit, validates
   * that the unit has a skeleton, resolves each bone selector via the actor's `CAniActor::ResolveBoneIndex`.
   */
  int cfunc_CreateFootPlantControllerL(
    LuaPlus::LuaState* const state
  )
  {
    lua_State* const rawState = state->m_state;
    const int argumentCount = lua_gettop(rawState);
    if (argumentCount < 4 || argumentCount > 6) {
      LuaPlus::LuaState::Error(
        state, kLuaExpectedRangeWarning, kCreateFootPlantControllerHelpText, 4, 6, argumentCount
      );
    }

    const LuaPlus::LuaObject unitObject(LuaPlus::LuaStackObject(state, 1));
    Unit* const unit = SCR_FromLua_Unit(unitObject);
    CAniActor* const actor = unit != nullptr ? unit->AniActor : nullptr;
    if (actor == nullptr) {
      LuaPlus::LuaState::Error(state, "Unit lacks a skeleton");
    }

    LuaPlus::LuaStackObject footArg(state, 2);
    const int footBoneIndex = actor->ResolveBoneIndex(footArg);
    LuaPlus::LuaStackObject kneeArg(state, 3);
    const int kneeBoneIndex = actor->ResolveBoneIndex(kneeArg);
    LuaPlus::LuaStackObject hipArg(state, 4);
    const int hipBoneIndex = actor->ResolveBoneIndex(hipArg);

    bool straightLegs = true;
    if (argumentCount > 4) {
      LuaPlus::LuaStackObject straightLegsArg(state, 5);
      straightLegs = straightLegsArg.GetBoolean();
    }

    float maxFootFall = 0.0f;
    if (argumentCount > 5) {
      LuaPlus::LuaStackObject maxFootFallArg(state, 6);
      if (lua_type(rawState, 6) != LUA_TNUMBER) {
        maxFootFallArg.TypeError("number");
      }
      maxFootFall = static_cast<float>(lua_tonumber(rawState, 6));
    }

    CFootPlantManipulator* const manipulator =
      [&] { // Added in our engine implementation: made in the unit's part block (sim_UnitParts)
      const SUnitPartScope partScope(unit);
      return new CFootPlantManipulator(unit, footBoneIndex, kneeBoneIndex, hipBoneIndex, straightLegs, maxFootFall);
    }();
    manipulator->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Publishes the `CRotateManipulator:SetSpinDown(flag)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetSpinDown_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetSpinDownName,
      &cfunc_CRotateManipulatorSetSpinDown,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetSpinDownHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:SetGoal(degrees)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetGoal_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetGoalName,
      &cfunc_CRotateManipulatorSetGoal,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetGoalHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:ClearGoal()` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorClearGoal_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorClearGoalName,
      &cfunc_CRotateManipulatorClearGoal,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorClearGoalHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:SetSpeed(...)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetSpeed_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetSpeedName,
      &cfunc_CRotateManipulatorSetSpeed,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetSpeedHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:SetTargetSpeed(...)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetTargetSpeed_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetTargetSpeedName,
      &cfunc_CRotateManipulatorSetTargetSpeed,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetTargetSpeedHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:SetAccel(...)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetAccel_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetAccelName,
      &cfunc_CRotateManipulatorSetAccel,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetAccelHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:ClearFollowBone()` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorClearFollowBone_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorClearFollowBoneName,
      &cfunc_CRotateManipulatorClearFollowBone,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorClearFollowBoneHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:SetFollowBone(bone)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetFollowBone_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetFollowBoneName,
      &cfunc_CRotateManipulatorSetFollowBone,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetFollowBoneHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:GetCurrentAngle()` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorGetCurrentAngle_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorGetCurrentAngleName,
      &cfunc_CRotateManipulatorGetCurrentAngle,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorGetCurrentAngleHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CRotateManipulator:SetCurrentAngle(angle)` Lua binder.
   */
  CScrLuaInitForm* func_CRotateManipulatorSetCurrentAngle_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCRotateManipulatorSetCurrentAngleName,
      &cfunc_CRotateManipulatorSetCurrentAngle,
      &CScrLuaMetatableFactory<CRotateManipulator>::Instance(),
      kCRotateManipulatorClassName,
      kCRotateManipulatorSetCurrentAngleHelpText
    );
    return &binder;
  }

  /**
   * Publishes the `CThrustManipulator:SetThrustingParam(...)` Lua binder.
   */
  CScrLuaInitForm* func_CThrustManipulatorSetThrustingParam_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCThrustManipulatorSetThrustingParamName,
      &cfunc_CThrustManipulatorSetThrustingParam,
      &CScrLuaMetatableFactory<CThrustManipulator>::Instance(),
      kCThrustManipulatorClassName,
      kCThrustManipulatorSetThrustingParamHelpText
    );
    return &binder;
  }

  /**
   * Publishes the global `CreateThrustController(...)` Lua binder.
   */
  CScrLuaInitForm* func_CreateThrustController_LuaFuncDef()
  {
    static CScrLuaBinder binder(
      moho::SCR_SimLuaInitSet(),
      kCreateThrustControllerName,
      &cfunc_CreateThrustController,
      nullptr,
      kGlobalLuaFactoryClassName,
      kCreateThrustControllerHelpText
    );
    return &binder;
  }

  /**
   * Forwards the startup thunk to `func_CreateAimController_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateAimController_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateAimController_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorSetFiringArc_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAimManipulatorSetFiringArc_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorSetFiringArc_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorSetResetPoseTime_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAimManipulatorSetResetPoseTime_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorSetResetPoseTime_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorOnTarget_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAimManipulatorOnTarget_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorOnTarget_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorSetEnabled_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAimManipulatorSetEnabled_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorSetEnabled_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorGetHeadingPitch_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAimManipulatorGetHeadingPitch_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorGetHeadingPitch_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorSetHeadingPitch_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAimManipulatorSetHeadingPitch_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorSetHeadingPitch_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAimManipulatorSetAimHeadingOffset_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAimManipulatorSetAimHeadingOffset_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAimManipulatorSetAimHeadingOffset_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CBoneEntityManipulatorSetPivot_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CBoneEntityManipulatorSetPivot_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CBoneEntityManipulatorSetPivot_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_EntityAttachBoneToEntityBone_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EntityAttachBoneToEntityBone_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_EntityAttachBoneToEntityBone_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateBuilderArmController_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateBuilderArmController_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateBuilderArmController_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CBuilderArmManipulatorSetAimingArc_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CBuilderArmManipulatorSetAimingArc_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CBuilderArmManipulatorSetAimingArc_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CBuilderArmManipulatorGetHeadingPitch_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CBuilderArmManipulatorGetHeadingPitch_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CBuilderArmManipulatorGetHeadingPitch_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CBuilderArmManipulatorSetHeadingPitch_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CBuilderArmManipulatorSetHeadingPitch_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CBuilderArmManipulatorSetHeadingPitch_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateFootPlantController_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CreateFootPlantController_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateFootPlantController_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_IAniManipulatorSetPrecedence_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_IAniManipulatorSetPrecedence_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_IAniManipulatorSetPrecedence_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_IAniManipulatorEnable_LuaFuncDef`.
   */
  CScrLuaInitForm* register_IAniManipulatorEnable_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_IAniManipulatorEnable_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_IAniManipulatorDisable_LuaFuncDef`.
   */
  CScrLuaInitForm* register_IAniManipulatorDisable_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_IAniManipulatorDisable_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_IAniManipulatorDestroy_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_IAniManipulatorDestroy_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_IAniManipulatorDestroy_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateCollisionDetector_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateCollisionDetector_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateCollisionDetector_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CCollisionManipulatorEnableTerrainCheck_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CCollisionManipulatorEnableTerrainCheck_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CCollisionManipulatorEnableTerrainCheck_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CCollisionManipulatorEnable_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CCollisionManipulatorEnable_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CCollisionManipulatorEnable_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CCollisionManipulatorDisable_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CCollisionManipulatorDisable_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CCollisionManipulatorDisable_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CCollisionManipulatorWatchBone_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CCollisionManipulatorWatchBone_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CCollisionManipulatorWatchBone_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateAnimator_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateAnimator_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateAnimator_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorPlayAnim_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorPlayAnim_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorPlayAnim_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorGetRate_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorGetRate_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorGetRate_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetRate_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAnimationManipulatorSetRate_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetRate_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorGetAnimationFraction_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorGetAnimationFraction_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorGetAnimationFraction_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetAnimationFraction_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAnimationManipulatorSetAnimationFraction_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetAnimationFraction_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorGetAnimationTime_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorGetAnimationTime_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorGetAnimationTime_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetAnimationTime_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorSetAnimationTime_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetAnimationTime_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorGetAnimationDuration_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorGetAnimationDuration_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorGetAnimationDuration_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetBoneEnabled_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorSetBoneEnabled_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetBoneEnabled_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetOverwriteMode_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorSetOverwriteMode_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetOverwriteMode_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetDisableOnSignal_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAnimationManipulatorSetDisableOnSignal_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetDisableOnSignal_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAnimationManipulatorSetDirectionalAnim_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAnimationManipulatorSetDirectionalAnim_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CAnimationManipulatorSetDirectionalAnim_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateRotator_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateRotator_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateRotator_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetSpinDown_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CRotateManipulatorSetSpinDown_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetSpinDown_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetGoal_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CRotateManipulatorSetGoal_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetGoal_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorClearGoal_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CRotateManipulatorClearGoal_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorClearGoal_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetSpeed_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CRotateManipulatorSetSpeed_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetSpeed_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetTargetSpeed_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CRotateManipulatorSetTargetSpeed_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetTargetSpeed_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetAccel_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CRotateManipulatorSetAccel_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetAccel_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorClearFollowBone_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CRotateManipulatorClearFollowBone_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorClearFollowBone_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetFollowBone_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CRotateManipulatorSetFollowBone_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetFollowBone_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorGetCurrentAngle_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CRotateManipulatorGetCurrentAngle_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorGetCurrentAngle_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CRotateManipulatorSetCurrentAngle_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CRotateManipulatorSetCurrentAngle_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CRotateManipulatorSetCurrentAngle_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateSlaver_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateSlaver_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateSlaver_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlaveManipulatorSetMaxRate_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CSlaveManipulatorSetMaxRate_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlaveManipulatorSetMaxRate_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateSlider_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateSlider_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateSlider_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlideManipulatorSetWorldUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CSlideManipulatorSetWorldUnits_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlideManipulatorSetWorldUnits_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlideManipulatorSetSpeed_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CSlideManipulatorSetSpeed_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlideManipulatorSetSpeed_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlideManipulatorSetAcceleration_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CSlideManipulatorSetAcceleration_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlideManipulatorSetAcceleration_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlideManipulatorSetDeceleration_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CSlideManipulatorSetDeceleration_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlideManipulatorSetDeceleration_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlideManipulatorSetGoal_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CSlideManipulatorSetGoal_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlideManipulatorSetGoal_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CSlideManipulatorBeenDestroyed_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CSlideManipulatorBeenDestroyed_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CSlideManipulatorBeenDestroyed_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateStorageManip_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateStorageManip_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateStorageManip_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CreateThrustController_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CreateThrustController_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CreateThrustController_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CThrustManipulatorSetThrustingParam_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CThrustManipulatorSetThrustingParam_LuaFuncDef()
  {
    return ForwardManipulatorLuaThunk<&func_CThrustManipulatorSetThrustingParam_LuaFuncDef>();
  }
} // namespace moho

namespace
{
  /**
   * Drives this file's Lua binder definitions.
   *
   * Each `func_*_LuaFuncDef` builds a function-local `CScrLuaBinder` and links
   * it into its init-form set.
   *
   * This object is that call, and the source-level invocation that keeps these
   * definitions off the linker's dead-strip list.
   */
  struct ManipulatorLuaFunctionThunksLuaFuncDefBootstrap
  {
    ManipulatorLuaFunctionThunksLuaFuncDefBootstrap()
    {
      (void)::moho::func_CreateAimController_LuaFuncDef();
      (void)::moho::func_CBoneEntityManipulatorSetPivot_LuaFuncDef();
      (void)::moho::func_CreateBuilderArmController_LuaFuncDef();
      (void)::moho::func_CBuilderArmManipulatorSetAimingArc_LuaFuncDef();
      (void)::moho::func_CBuilderArmManipulatorGetHeadingPitch_LuaFuncDef();
      (void)::moho::func_CBuilderArmManipulatorSetHeadingPitch_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorClearGoal_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetSpeed_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetTargetSpeed_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetAccel_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetFollowBone_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorGetCurrentAngle_LuaFuncDef();
      (void)::moho::func_CreateStorageManip_LuaFuncDef();
      (void)::moho::func_CreateThrustController_LuaFuncDef();
      (void)::moho::func_CThrustManipulatorSetThrustingParam_LuaFuncDef();
      (void)::moho::func_EntityAttachBoneToEntityBone_LuaFuncDef();
      (void)::moho::func_CreateFootPlantController_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetSpinDown_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetGoal_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorClearFollowBone_LuaFuncDef();
      (void)::moho::func_CRotateManipulatorSetCurrentAngle_LuaFuncDef();
    }
  };

  const ManipulatorLuaFunctionThunksLuaFuncDefBootstrap gManipulatorLuaFunctionThunksLuaFuncDefBootstrap{};
} // namespace
