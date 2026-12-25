// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/Rect2.h"
#include "lua/LuaObject.h"
#include "moho/ai/SPointVector.h"
#include "moho/math/Quaternion.h"
#include "moho/math/Vector2.h"
#include "moho/math/Vector3.h"

namespace moho
{
  template <typename TValue>
  LuaPlus::LuaObject SCR_ToLua(LuaPlus::LuaState* state, const TValue& value);

  /**
   * Converts one Rect2f payload into a Lua hash table with keys
   * `x0`,`y0`,`x1`,`y1`.
   */
  template <>
  LuaPlus::LuaObject SCR_ToLua<scfa::Rect2<float>>(LuaPlus::LuaState* state, const scfa::Rect2<float>& value);

  /**
   * Converts one `Rect2i` payload into a Lua hash table with keys
   * `x0`,`y0`,`x1`,`y1`.
   */
  template <>
  LuaPlus::LuaObject SCR_ToLua<scfa::Rect2<int>>(LuaPlus::LuaState* state, const scfa::Rect2<int>& value);

  /**
   * Converts one `SPointVector` payload into a Lua hash table with keys
   * `px`,`py`,`pz`,`vx`,`vy`,`vz`.
   */
  template <>
  LuaPlus::LuaObject SCR_ToLua<SPointVector>(LuaPlus::LuaState* state, const SPointVector& value);

  /**
   * Converts quaternion value to Lua table payload and assigns
   * CLuaVectorMetatableFactory metatable.
   */
  template <>
  LuaPlus::LuaObject
  SCR_ToLua<moho::math::Quaternion<float>>(LuaPlus::LuaState* state, const moho::math::Quaternion<float>& value);

  /**
   * Converts vec2 value to Lua table payload and assigns
   * CLuaVectorMetatableFactory metatable.
   */
  template <>
  LuaPlus::LuaObject
  SCR_ToLua<moho::math::Vector2<float>>(LuaPlus::LuaState* state, const moho::math::Vector2<float>& value);

  /**
   * Converts vec3 value to Lua table payload and assigns
   * CLuaVectorMetatableFactory metatable.
   */
  template <>
  LuaPlus::LuaObject
  SCR_ToLua<moho::math::Vector3<float>>(LuaPlus::LuaState* state, const moho::math::Vector3<float>& value);
} // namespace moho
