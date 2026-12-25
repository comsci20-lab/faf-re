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
  TValue SCR_FromLuaCopy(const LuaPlus::LuaObject& object);

  template <typename TValue>
  TValue* SCR_FromLuaCopy(
    const LuaPlus::LuaObject* object,
    TValue* outValue
  )
  {
    if (!outValue || !object) {
      return outValue;
    }

    *outValue = SCR_FromLuaCopy<TValue>(*object);
    return outValue;
  }

  /**
   * Reads Lua hash keys `x0`,`y0`,`x1`,`y1` and returns one copied `Rect2f`
   * (`y*` lanes map onto `z*` rectangle fields).
   */
  template <>
  scfa::Rect2<float> SCR_FromLuaCopy<scfa::Rect2<float>>(const LuaPlus::LuaObject& object);

  /**
   * Reads Lua hash keys `x0`,`y0`,`x1`,`y1` and returns one copied `Rect2i`
   * (`y*` lanes map onto `z*` rectangle fields).
   */
  template <>
  scfa::Rect2<int> SCR_FromLuaCopy<scfa::Rect2<int>>(const LuaPlus::LuaObject& object);

  /**
   * Reads Lua vector table entries `[1]`, `[2]`, `[3]`, `[4]` and returns one
   * copied quaternion where slots map to `(x,y,z,w)`.
   */
  template <>
  moho::math::Quaternion<float> SCR_FromLuaCopy<moho::math::Quaternion<float>>(const LuaPlus::LuaObject& object);

  /**
   * Reads Lua vector table entries `[1]`, `[2]` as `(x,y)` and returns one
   * copied `moho::math::Vector2f`.
   */
  template <>
  moho::math::Vector2<float> SCR_FromLuaCopy<moho::math::Vector2<float>>(const LuaPlus::LuaObject& object);

  /**
   * Reads Lua vector table entries `[1]`, `[2]`, `[3]` as `(x,y,z)` and
   * returns one copied `moho::math::Vector3f`.
   */
  template <>
  moho::math::Vector3<float> SCR_FromLuaCopy<moho::math::Vector3<float>>(const LuaPlus::LuaObject& object);

  /**
   * Reads Lua hash keys `px`,`py`,`pz`,`vx`,`vy`,`vz` into one copied
   * `SPointVector` payload.
   */
  template <>
  SPointVector SCR_FromLuaCopy<SPointVector>(const LuaPlus::LuaObject& object);
} // namespace moho
