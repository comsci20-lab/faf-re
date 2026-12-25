// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiLazyVar.h"
#include "platform/NanSign.h"

#include <cstring>

extern "C" const LuaPlus::TObject* luaH_getnum(Table* t, int key);

namespace
{
  /**
   * The lazy var on the stack's top: false when it has an `OnDirty` handler other than `engineHandler`, or a held
   * value worked out from it has one, or `budget` ran out. Leaves the stack as it found it.
   */
  bool CallsNothingBelow(
    lua_State* const rawState,
    const lua_CFunction engineHandler,
    int& budget
  )
  {
    if (--budget < 0 || lua_checkstack(rawState, 4) == 0) {
      return false;
    }
    // read as lazyvar.lua's `self.OnDirty` reads it, through the metatable
    lua_pushstring(rawState, "OnDirty");
    lua_gettable(rawState, -2);
    const bool handler =
      lua_toboolean(rawState, -1) != 0 && (engineHandler == nullptr || lua_tocfunction(rawState, -1) != engineHandler);
    lua_pop(rawState, 1);
    if (handler) {
      return false;
    }

    // the lazy vars worked out from this one: slot 6 in FAF's lazyvar.lua, `used_by` in the original game's
    lua_rawgeti(rawState, -1, 6);
    if (!lua_istable(rawState, -1)) {
      lua_pop(rawState, 1);
      lua_pushstring(rawState, "used_by");
      lua_rawget(rawState, -2);
    }
    bool nothing = true;
    if (lua_istable(rawState, -1)) {
      lua_pushnil(rawState);
      while (lua_next(rawState, -2) != 0) {
        lua_pop(rawState, 1);
        if (lua_istable(rawState, -1)) {
          // a user that isn't held is not told again, and neither is anything behind it
          lua_rawgeti(rawState, -1, 1);
          const bool held = !lua_isnil(rawState, -1);
          lua_pop(rawState, 1);
          if (held && !CallsNothingBelow(rawState, engineHandler, budget)) {
            nothing = false;
            lua_pop(rawState, 1);
            break;
          }
        }
      }
    }
    lua_pop(rawState, 1);
    return nothing;
  }
} // namespace

bool moho::UiLazyVarHoldsPlain(
  LuaPlus::LuaState* const state,
  const LuaPlus::LuaObject& lazyVarObject,
  const float next
)
{
  if (lazyVarObject.m_object.tt != LUA_TTABLE) {
    return false;
  }
  Table* const table = static_cast<Table*>(lazyVarObject.m_object.value.p);
  const LuaPlus::TObject* const slot = luaH_getnum(table, 1);
  if (slot->tt != LUA_TNUMBER) {
    return false;
  }
  const float held = platform::NanFromPc(static_cast<float>(slot->value.n));
  if (std::memcmp(&held, &next, sizeof(float)) != 0 || luaH_getnum(table, 4)->tt != LUA_TNIL) {
    return false;
  }
  lua_State* const rawState = state->m_state;
  lazyVarObject.PushStack(state);
  lua_pushstring(rawState, "compute");
  lua_rawget(rawState, -2);
  const bool plain = lua_isnil(rawState, -1);
  lua_pop(rawState, 2);
  return plain;
}

bool moho::UiLazyVarSetCallsNothing(
  LuaPlus::LuaState* const state,
  const LuaPlus::LuaObject& lazyVarObject,
  const lua_CFunction engineHandler
)
{
  if (lazyVarObject.m_object.tt != LUA_TTABLE) {
    return false;
  }
  lua_State* const rawState = state->m_state;
  lazyVarObject.PushStack(state);
  int budget = kUiLazyVarWalkLimit;
  const bool nothing = CallsNothingBelow(rawState, engineHandler, budget);
  lua_pop(rawState, 1);
  return nothing;
}
