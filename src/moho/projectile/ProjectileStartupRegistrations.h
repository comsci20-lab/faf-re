// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/projectile/CProjectileAttributes.h"
#include "moho/projectile/EProjectileImpactEvent.h"

struct lua_State;

namespace LuaPlus
{
  class LuaState;
}

namespace scfa
{
  struct SerHelperBase;
}

namespace moho
{
  class CScrLuaInitForm;

  // `ManyToOneBroadcaster<EProjectileImpactEvent>` and
  // `ManyToOneListener<EProjectileImpactEvent>`, plus the size/offset guards
  // that pinned them, used to be spelled out here as hand-written explicit
  // specializations. They now come from the one template pair in
  // `moho/misc/ManyToOneBroadcaster.h`, aliased in
  // `moho/projectile/EProjectileImpactEvent.h`, which this header includes.

  class EProjectileImpactEventTypeInfo final : public scfa::REnumType
  {
  public:
    EProjectileImpactEventTypeInfo();

    ~EProjectileImpactEventTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs/preregisters `EProjectileImpactEventTypeInfo`.
   */
  void register_EProjectileImpactEventTypeInfo();

  /**
   * Unlinks primitive serializer helper links for `EProjectileImpactEvent`.
   */
  scfa::SerHelperBase* cleanup_EProjectileImpactEventPrimitiveSerializer();

  /**
   * Initializes primitive enum serializer callback lanes for
   * `EProjectileImpactEvent` and installs process-exit cleanup.
   */
  int register_EProjectileImpactEventPrimitiveSerializer();

  /**
   * Constructs/preregisters startup type-info for
   * `ManyToOneBroadcaster<EProjectileImpactEvent>`.
   */
  void register_ManyToOneBroadcaster_EProjectileImpactEvent_TypeInfo();

  /**
   * Constructs/preregisters startup type-info for
   * `ManyToOneListener<EProjectileImpactEvent>`.
   */
  void register_ManyToOneListener_EProjectileImpactEvent_TypeInfo();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetNewTargetGroundL`.
   */
  int cfunc_ProjectileSetNewTargetGround(lua_State* luaContext);

  /**
   * Reads `(projectile, location)` from Lua and rewrites projectile target data
   * to one ground target at the supplied world-space location.
   */
  int cfunc_ProjectileSetNewTargetGroundL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetNewTargetGround(location)` Lua binder definition
   * in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetNewTargetGround_LuaFuncDef();

  /**
   * Extended in our engine implementation: pushes the projectile's
   * `mAttributes.mMaxZigZag`.
   */
  int cfunc_ProjectileGetMaxZigZag(lua_State* luaContext);

  /**
   * Publishes the FAF `Projectile:GetMaxZigZag()` Lua binder definition.
   */
  CScrLuaInitForm* func_ProjectileGetMaxZigZag_LuaFuncDef();

  /**
   * Extended in our engine implementation: pushes the projectile's
   * `mAttributes.mZigZagFrequency`.
   */
  int cfunc_ProjectileGetZigZagFrequency(lua_State* luaContext);

  /**
   * Publishes the FAF `Projectile:GetZigZagFrequency()` Lua binder definition.
   */
  CScrLuaInitForm* func_ProjectileGetZigZagFrequency_LuaFuncDef();

  /**
   * Extended in our engine implementation: pushes the current target position as
   * three numbers.
   */
  int cfunc_ProjectileGetCurrentTargetPositionXYZ(lua_State* luaContext);

  /**
   * Publishes the FAF `Projectile:GetCurrentTargetPositionXYZ()` Lua binder
   * definition.
   */
  CScrLuaInitForm* func_ProjectileGetCurrentTargetPositionXYZ_LuaFuncDef();

  /**
   * Extended in our engine implementation: retargets the projectile at the
   * ground point `(x, y, z)`.
   */
  int cfunc_ProjectileSetNewTargetGroundXYZ(lua_State* luaContext);

  /**
   * Publishes the FAF `Projectile:SetNewTargetGroundXYZ(x, y, z)` Lua binder
   * definition.
   */
  CScrLuaInitForm* func_ProjectileSetNewTargetGroundXYZ_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_ProjectileSetLifetimeL`.
   */
  int cfunc_ProjectileSetLifetime(lua_State* luaContext);

  /**
   * Reads `(projectile, seconds)` from Lua, updates projectile lifetime end
   * tick, then returns the projectile Lua object.
   */
  int cfunc_ProjectileSetLifetimeL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetLifetime(seconds)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetLifetime_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetDamageL`.
   */
  int cfunc_ProjectileSetDamage(lua_State* luaContext);

  /**
   * Reads `(projectile, amount?, radius?)` from Lua and applies each non-nil
   * numeric argument to the projectile damage lane.
   */
  int cfunc_ProjectileSetDamageL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetDamage(amount, radius)` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetDamage_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_ProjectileSetMaxSpeedL`.
   */
  int cfunc_ProjectileSetMaxSpeed(lua_State* luaContext);

  /**
   * Reads `(projectile, speed)` from Lua, writes projectile max-speed lane,
   * and returns the projectile Lua object.
   */
  int cfunc_ProjectileSetMaxSpeedL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetMaxSpeed(speed)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetMaxSpeed_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetAccelerationL`.
   */
  int cfunc_ProjectileSetAcceleration(lua_State* luaContext);

  /**
   * Reads `(projectile, acceleration)` from Lua, writes projectile
   * acceleration lane, and returns the projectile Lua object.
   */
  int cfunc_ProjectileSetAccelerationL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetAcceleration(accel)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetAcceleration_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetBallisticAccelerationL`.
   */
  int cfunc_ProjectileSetBallisticAcceleration(lua_State* luaContext);

  /**
   * Reads ballistic acceleration args from Lua (`self`, optional components), writes projectile ballistic acceleration
   * vector, and returns projectile Lua object.
   */
  int cfunc_ProjectileSetBallisticAccelerationL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetBallisticAcceleration(...)` Lua binder definition
   * in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetBallisticAcceleration_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetDestroyOnWaterL`.
   */
  int cfunc_ProjectileSetDestroyOnWater(lua_State* luaContext);

  /**
   * Reads `(projectile, flag)` from Lua and writes projectile
   * `destroy-on-water` lane.
   */
  int cfunc_ProjectileSetDestroyOnWaterL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetDestroyOnWater(flag)` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetDestroyOnWater_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetTurnRateL`.
   */
  int cfunc_ProjectileSetTurnRate(lua_State* luaContext);

  /**
   * Reads `(projectile, radiansPerSecond)` from Lua, writes projectile
   * turn-rate lane, and returns the projectile Lua object.
   */
  int cfunc_ProjectileSetTurnRateL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetTurnRate(radians_per_second)` Lua binder
   * definition in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetTurnRate_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileGetCurrentSpeedL`.
   */
  int cfunc_ProjectileGetCurrentSpeed(lua_State* luaContext);

  /**
   * Reads one projectile arg, computes current velocity magnitude, and returns
   * one Lua numeric result.
   */
  int cfunc_ProjectileGetCurrentSpeedL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:GetCurrentSpeed() -> val` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileGetCurrentSpeed_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetVelocityL`.
   */
  int cfunc_ProjectileSetVelocity(lua_State* luaContext);

  /**
   * Reads `(projectile, speed)` or `(projectile, vx, vy, vz)` from Lua,
   * updates projectile velocity, and returns the projectile Lua object.
   */
  int cfunc_ProjectileSetVelocityL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetVelocity(speed)` / `Projectile:SetVelocity(vx,vy,vz)` Lua binder definition in the `sim`
   * init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetVelocity_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetScaleVelocityL`.
   */
  int cfunc_ProjectileSetScaleVelocity(lua_State* luaContext);

  /**
   * Reads `(projectile, uniformScaleVelocity)` or `(projectile, x, y, z)` from Lua, writes `mScaleVelocity`, and
   * returns the projectile Lua object (or `nil` when projectile resolution fails).
   */
  int cfunc_ProjectileSetScaleVelocityL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetScaleVelocity(vs)` / `Projectile:SetScaleVelocity(vsx, vsy, vsz)` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetScaleVelocity_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetLocalAngularVelocityL`.
   */
  int cfunc_ProjectileSetLocalAngularVelocity(lua_State* luaContext);

  /**
   * Reads projectile plus local angular velocity `(x, y, z)` from Lua and writes projectile local angular velocity
   * lanes before returning the projectile Lua object.
   */
  int cfunc_ProjectileSetLocalAngularVelocityL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetLocalAngularVelocity(x,y,z)` Lua binder definition
   * in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetLocalAngularVelocity_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetCollisionL`.
   */
  int cfunc_ProjectileSetCollision(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua, updates both collision booleans,
   * and returns the projectile Lua object.
   */
  int cfunc_ProjectileSetCollisionL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetCollision(onoff)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetCollision_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetCollideSurfaceL`.
   */
  int cfunc_ProjectileSetCollideSurface(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua, updates surface-collision lane, and
   * returns the projectile Lua object.
   */
  int cfunc_ProjectileSetCollideSurfaceL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetCollideSurface(onoff)` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetCollideSurface_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetCollideEntityL`.
   */
  int cfunc_ProjectileSetCollideEntity(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua, updates entity-collision lane, and
   * returns the projectile Lua object.
   */
  int cfunc_ProjectileSetCollideEntityL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetCollideEntity(onoff)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetCollideEntity_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileStayUnderwaterL`.
   */
  int cfunc_ProjectileStayUnderwater(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua, updates stay-underwater flag, and
   * returns the projectile Lua object.
   */
  int cfunc_ProjectileStayUnderwaterL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:StayUnderwater(onoff)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileStayUnderwater_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_ProjectileTrackTargetL`.
   */
  int cfunc_ProjectileTrackTarget(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua, updates target-tracking flag, and
   * returns the projectile Lua object.
   */
  int cfunc_ProjectileTrackTargetL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:TrackTarget(onoff)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileTrackTarget_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetStayUprightL`.
   */
  int cfunc_ProjectileSetStayUpright(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua and updates stay-upright flag.
   */
  int cfunc_ProjectileSetStayUprightL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetStayUpright(truefalse)` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetStayUpright_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetVelocityAlignL`.
   */
  int cfunc_ProjectileSetVelocityAlign(lua_State* luaContext);

  /**
   * Reads `(projectile, enabled)` from Lua and updates velocity-align flag.
   */
  int cfunc_ProjectileSetVelocityAlignL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetVelocityAlign(truefalse)` Lua binder definition in
   * the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetVelocityAlign_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileCreateChildProjectileL`.
   */
  int cfunc_ProjectileCreateChildProjectile(lua_State* luaContext);

  /**
   * Reads `(projectile, blueprintId)`, creates one child projectile from the
   * source projectile launch profile, and returns the created Lua projectile.
   */
  int cfunc_ProjectileCreateChildProjectileL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:CreateChildProjectile(blueprint)` Lua binder
   * definition in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileCreateChildProjectile_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileSetVelocityRandomUpVectorL`.
   */
  int cfunc_ProjectileSetVelocityRandomUpVector(lua_State* luaContext);

  /**
   * Reads one projectile arg and replaces projectile velocity with a random
   * upward-direction vector scaled to projectile blueprint max speed.
   */
  int cfunc_ProjectileSetVelocityRandomUpVectorL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:SetVelocityRandomUpVector(self)` Lua binder
   * definition in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileSetVelocityRandomUpVector_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileChangeMaxZigZagL`.
   */
  int cfunc_ProjectileChangeMaxZigZag(lua_State* luaContext);

  /**
   * Reads `(projectile, value)` from Lua and updates projectile zig-zag
   * amplitude lane.
   */
  int cfunc_ProjectileChangeMaxZigZagL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:ChangeMaxZigZag(value)` Lua binder definition in the
   * `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileChangeMaxZigZag_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileChangeZigZagFrequencyL`.
   */
  int cfunc_ProjectileChangeZigZagFrequency(lua_State* luaContext);

  /**
   * Reads `(projectile, value)` from Lua and updates projectile zig-zag
   * frequency lane.
   */
  int cfunc_ProjectileChangeZigZagFrequencyL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:ChangeZigZagFrequency(value)` Lua binder definition
   * in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileChangeZigZagFrequency_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileChangeDetonateAboveHeightL`.
   */
  int cfunc_ProjectileChangeDetonateAboveHeight(lua_State* luaContext);

  /**
   * Reads `(projectile, value)` from Lua and updates projectile detonate-above
   * height lane.
   */
  int cfunc_ProjectileChangeDetonateAboveHeightL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:ChangeDetonateAboveHeight(value)` Lua binder
   * definition in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileChangeDetonateAboveHeight_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to
   * `cfunc_ProjectileChangeDetonateBelowHeightL`.
   */
  int cfunc_ProjectileChangeDetonateBelowHeight(lua_State* luaContext);

  /**
   * Reads `(projectile, value)` from Lua and updates projectile detonate-below
   * height lane.
   */
  int cfunc_ProjectileChangeDetonateBelowHeightL(LuaPlus::LuaState* state);

  /**
   * Publishes `Projectile:ChangeDetonateBelowHeight(value)` Lua binder
   * definition in the `sim` init-form set.
   */
  CScrLuaInitForm* func_ProjectileChangeDetonateBelowHeight_LuaFuncDef();
} // namespace moho
