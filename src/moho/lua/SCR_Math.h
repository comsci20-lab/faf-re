// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

struct lua_State;

namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  class CScrLuaInitForm;

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_OrientFromDirL`.
   */
  int cfunc_OrientFromDir(lua_State* luaContext);

  /**
   * Implements global `OrientFromDir(vector)` and returns a quaternion Lua
   * object.
   */
  int cfunc_OrientFromDirL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `OrientFromDir`.
   */
  CScrLuaInitForm* func_OrientFromDir_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to
   * `func_OrientFromDir_LuaFuncDef`.
   */
  CScrLuaInitForm* register_OrientFromDir_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc_EulerToQuaternionL`.
   */
  int cfunc_EulerToQuaternion(lua_State* luaContext);

  /**
   * Implements global `EulerToQuaternion(float roll, float pitch, float yaw)`
   * and returns a quaternion Lua object.
   */
  int cfunc_EulerToQuaternionL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `EulerToQuaternion`.
   */
  CScrLuaInitForm* func_EulerToQuaternion_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to
   * `func_EulerToQuaternion_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EulerToQuaternion_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_MinLerpL`.
   */
  int cfunc_MinLerp(lua_State* luaContext);

  /**
   * Implements global `MinLerp(float alpha, quaternion L, quaternion R)` and
   * returns the shortest-path normalized lerp of the input quaternions.
   */
  int cfunc_MinLerpL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `MinLerp`.
   */
  CScrLuaInitForm* func_MinLerp_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_MinLerp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_MinLerp_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_MinSlerpL`.
   */
  int cfunc_MinSlerp(lua_State* luaContext);

  /**
   * Implements global `MinSlerp(float alpha, quaternion L, quaternion R)` and
   * returns the shortest-path spherical interpolation of the input quaternions.
   */
  int cfunc_MinSlerpL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `MinSlerp`.
   */
  CScrLuaInitForm* func_MinSlerp_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_MinSlerp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_MinSlerp_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VectorL`.
   */
  int cfunc_Vector(lua_State* luaContext);

  /**
   * Implements global `Vector(x, y, z)` and returns a Vector3f Lua object.
   */
  int cfunc_VectorL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `Vector`.
   */
  CScrLuaInitForm* func_Vector_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_Vector_LuaFuncDef`.
   */
  CScrLuaInitForm* register_Vector_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_Vector2L`.
   */
  int cfunc_Vector2(lua_State* luaContext);

  /**
   * Implements global `Vector2(x, y)` and returns a Vector2f Lua object.
   */
  int cfunc_Vector2L(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `Vector2`.
   */
  CScrLuaInitForm* func_Vector2_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_Vector2_LuaFuncDef`.
   */
  CScrLuaInitForm* register_Vector2_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_PointVectorL`.
   */
  int cfunc_PointVector(lua_State* luaContext);

  /**
   * Implements global `PointVector(px, py, pz, vx, vy, vz)` and returns
   * one `SPointVector` Lua object.
   */
  int cfunc_PointVectorL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `PointVector`.
   */
  CScrLuaInitForm* func_PointVector_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to
   * `func_PointVector_LuaFuncDef`.
   */
  CScrLuaInitForm* register_PointVector_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_RectL`.
   */
  int cfunc_Rect(lua_State* luaContext);

  /**
   * Implements global `Rect(x0, y0, x1, y1)` and returns a Rect2f Lua table.
   */
  int cfunc_RectL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `Rect`.
   */
  CScrLuaInitForm* func_Rect_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_Rect_LuaFuncDef`.
   */
  CScrLuaInitForm* register_Rect_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VDist3L`.
   */
  int cfunc_VDist3(lua_State* luaContext);

  /**
   * Validates two `Vector3f` Lua arguments and returns Euclidean 3D distance.
   */
  int cfunc_VDist3L(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VDist3`.
   */
  CScrLuaInitForm* func_VDist3_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VDist3_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VDist3_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VDist3SqL`.
   */
  int cfunc_VDist3Sq(lua_State* luaContext);

  /**
   * Validates two `Vector3f` Lua arguments and returns squared 3D distance.
   */
  int cfunc_VDist3SqL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VDist3Sq`.
   */
  CScrLuaInitForm* func_VDist3Sq_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VDist3Sq_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VDist3Sq_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VDist2L`.
   */
  int cfunc_VDist2(lua_State* luaContext);

  /**
   * Validates and computes Euclidean distance between two 2D points:
   * `(x1, y1, x2, y2) -> number`.
   */
  int cfunc_VDist2L(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VDist2`.
   */
  CScrLuaInitForm* func_VDist2_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VDist2_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VDist2_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VDist2SqL`.
   */
  int cfunc_VDist2Sq(lua_State* luaContext);

  /**
   * Validates `(x1, y1, x2, y2)` numeric arguments and returns squared 2D
   * distance without square-root reduction.
   */
  int cfunc_VDist2SqL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VDist2Sq`.
   */
  CScrLuaInitForm* func_VDist2Sq_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VDist2Sq_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VDist2Sq_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VDotL`.
   */
  int cfunc_VDot(lua_State* luaContext);

  /**
   * Validates two `Vector3f` Lua arguments and returns their dot product.
   */
  int cfunc_VDotL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VDot`.
   */
  CScrLuaInitForm* func_VDot_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VDot_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VDot_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VDiffL`.
   */
  int cfunc_VDiff(lua_State* luaContext);

  /**
   * Validates two `Vector3f` Lua arguments and returns their difference.
   */
  int cfunc_VDiffL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VDiff`.
   */
  CScrLuaInitForm* func_VDiff_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VDiff_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VDiff_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VAddL`.
   */
  int cfunc_VAdd(lua_State* luaContext);

  /**
   * Validates two `Vector3f` Lua arguments and returns their sum.
   */
  int cfunc_VAddL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VAdd`.
   */
  CScrLuaInitForm* func_VAdd_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VAdd_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VAdd_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VMultL`.
   */
  int cfunc_VMult(lua_State* luaContext);

  /**
   * Multiplies one `Vector3f` by one scalar and returns the resulting vector.
   */
  int cfunc_VMultL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VMult`.
   */
  CScrLuaInitForm* func_VMult_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VMult_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VMult_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_VPerpDotL`.
   */
  int cfunc_VPerpDot(lua_State* luaContext);

  /**
   * Computes the 2D perpendicular-dot lane from two vectors:
   * `x1 * z2 - x2 * z1`.
   */
  int cfunc_VPerpDotL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `VPerpDot`.
   */
  CScrLuaInitForm* func_VPerpDot_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_VPerpDot_LuaFuncDef`.
   */
  CScrLuaInitForm* register_VPerpDot_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_MATH_IRoundL`.
   */
  int cfunc_MATH_IRound(lua_State* luaContext);

  /**
   * Converts one numeric Lua argument to an integer lane and returns it as a
   * Lua number.
   */
  int cfunc_MATH_IRoundL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `MATH_IRound`.
   */
  CScrLuaInitForm* func_MATH_IRound_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_MATH_IRound_LuaFuncDef`.
   */
  CScrLuaInitForm* register_MATH_IRound_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_MATH_lerpL`.
   */
  int cfunc_MATH_lerp(lua_State* luaContext);

  /**
   * Implements `MATH_Lerp` Lua overloads:
   * `(s, a, b)` and `(s, sMin, sMax, a, b)`.
   */
  int cfunc_MATH_lerpL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `MATH_Lerp`.
   */
  CScrLuaInitForm* func_MATH_Lerp_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_MATH_Lerp_LuaFuncDef`.
   */
  CScrLuaInitForm* register_MATH_Lerp_LuaFuncDef();
} // namespace moho
