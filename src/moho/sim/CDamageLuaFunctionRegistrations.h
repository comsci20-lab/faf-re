// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus

struct lua_State;

namespace moho
{
  class CScrLuaInitForm;

  /**
   * Resolves one cached Lua metatable object for CDamage userdata creation.
   */
  LuaPlus::LuaObject* func_CreateLuaCDamage(LuaPlus::LuaObject* object, LuaPlus::LuaState* state);

  /**
   * Unwraps Lua callback state and forwards to `cfunc_DamageL`.
   */
  int cfunc_Damage(lua_State* luaContext);

  /**
   * Builds one transient `CDamage` payload from Lua args and dispatches it
   * through `SIM_Damage`.
   */
  int cfunc_DamageL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `Damage`.
   */
  CScrLuaInitForm* func_Damage_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_Damage_LuaFuncDef`.
   */
  CScrLuaInitForm* register_Damage_LuaFuncDef();

  /**
   * Unwraps Lua callback state and forwards to `cfunc_DamageAreaL`.
   */
  int cfunc_DamageArea(lua_State* luaContext);

  /**
   * Builds one area-effect `CDamage` payload and dispatches it through
   * `SIM_Damage`.
   */
  int cfunc_DamageAreaL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `DamageArea`.
   */
  CScrLuaInitForm* func_DamageArea_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_DamageArea_LuaFuncDef`.
   */
  CScrLuaInitForm* register_DamageArea_LuaFuncDef();

  /**
   * Unwraps Lua callback state and forwards to `cfunc_DamageRingL`.
   */
  int cfunc_DamageRing(lua_State* luaContext);

  /**
   * Builds one ring-effect `CDamage` payload and dispatches it through
   * `SIM_Damage`.
   */
  int cfunc_DamageRingL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `DamageRing`.
   */
  CScrLuaInitForm* func_DamageRing_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_DamageRing_LuaFuncDef`.
   */
  CScrLuaInitForm* register_DamageRing_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CDamageGetInstigatorL`.
   */
  int cfunc_CDamageGetInstigator(lua_State* luaContext);

  /**
   * Resolves one `CDamage` object and returns its live instigator entity Lua object,
   * or `nil` when the weak reference is null/dead.
   */
  int cfunc_CDamageGetInstigatorL(LuaPlus::LuaState* state);

  /**
   * Publishes `CDamage:GetInstigator()` in the sim Lua init-form set.
   */
  CScrLuaInitForm* func_CDamageGetInstigator_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CDamageSetInstigatorL`.
   */
  int cfunc_CDamageSetInstigator(lua_State* luaContext);

  /**
   * Resolves `CDamage` + `Entity` arguments and stores the instigator weak link.
   */
  int cfunc_CDamageSetInstigatorL(LuaPlus::LuaState* state);

  /**
   * Publishes `CDamage:SetInstigator()` in the sim Lua init-form set.
   */
  CScrLuaInitForm* func_CDamageSetInstigator_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CDamageGetTargetL`.
   */
  int cfunc_CDamageGetTarget(lua_State* luaContext);

  /**
   * Resolves one `CDamage` object and returns its live target entity Lua object,
   * or `nil` when the weak reference is null/dead.
   */
  int cfunc_CDamageGetTargetL(LuaPlus::LuaState* state);

  /**
   * Publishes `CDamage:GetTarget()` in the sim Lua init-form set.
   */
  CScrLuaInitForm* func_CDamageGetTarget_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_CDamageSetTargetL`.
   */
  int cfunc_CDamageSetTarget(lua_State* luaContext);

  /**
   * Resolves `CDamage` + `Entity` arguments and stores the target weak link.
   */
  int cfunc_CDamageSetTargetL(LuaPlus::LuaState* state);

  /**
   * Publishes `CDamage:SetTarget()` in the sim Lua init-form set.
   */
  CScrLuaInitForm* func_CDamageSetTarget_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_MetaImpactL`.
   */
  int cfunc_MetaImpact(lua_State* luaContext);

  /**
   * Builds one area-effect `CDamage` from Lua args and dispatches it to
   * `SIM_MetaImpactArea` (physics knockback impulse).
   */
  int cfunc_MetaImpactL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `MetaImpact`.
   */
  CScrLuaInitForm* func_MetaImpact_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_MetaImpact_LuaFuncDef`.
   */
  CScrLuaInitForm* register_MetaImpact_LuaFuncDef();
} // namespace moho
