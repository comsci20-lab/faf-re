// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CLuaVectorMetatableFactory.h"

namespace
{
  constexpr const char* kVectorExpectedError = "Vector required";
  constexpr const char* kVectorKeyExpectedError = "required 'x', 'y', or 'z'";

  /**
   * Metamethod for vector tables (`__index`):
   * validates `x`/`y`/`z` key and forwards to `lua_rawgeti`.
   */
  int cfunc_LuaVectorIndex(
    lua_State* const state
  )
  {
    if (lua_type(state, 1) != LUA_TTABLE) {
      luaL_argerror(state, 1, kVectorExpectedError);
    }

    const char* const key = lua_tostring(state, 2);
    if (!key) {
      luaL_argerror(state, 2, kVectorKeyExpectedError);
    }

    const int luaIndex = static_cast<int>(key[0]) - 'w';
    if ((static_cast<unsigned int>(static_cast<int>(key[0]) - 'x') > 2U) || key[1] != '\0') {
      luaL_argerror(state, 2, kVectorKeyExpectedError);
    }

    lua_rawgeti(state, 1, luaIndex);
    return 1;
  }

  /**
   * Metamethod for vector tables (`__newindex`):
   * validates `x`/`y`/`z` key and forwards to `lua_rawseti`.
   */
  int cfunc_LuaVectorNewIndex(
    lua_State* const state
  )
  {
    if (lua_type(state, 1) != LUA_TTABLE) {
      luaL_argerror(state, 1, kVectorExpectedError);
    }

    const char* const key = lua_tostring(state, 2);
    if (!key) {
      luaL_argerror(state, 2, kVectorKeyExpectedError);
    }

    const int luaIndex = static_cast<int>(key[0]) - 'w';
    if ((static_cast<unsigned int>(static_cast<int>(key[0]) - 'x') > 2U) || key[1] != '\0') {
      luaL_argerror(state, 2, kVectorKeyExpectedError);
    }

    lua_rawseti(state, 1, luaIndex);
    return 0;
  }
} // namespace

namespace moho
{
  CLuaVectorMetatableFactory CLuaVectorMetatableFactory::sInstance{};
}

moho::CLuaVectorMetatableFactory::CLuaVectorMetatableFactory()
  : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
{}

moho::CLuaVectorMetatableFactory& moho::CLuaVectorMetatableFactory::Instance()
{
  return sInstance;
}

LuaPlus::LuaObject moho::CLuaVectorMetatableFactory::Create(
  LuaPlus::LuaState* const state
)
{
  LuaPlus::LuaObject metatable;
  metatable.AssignNewTable(state, 0, 0);
  metatable.Register("__index", cfunc_LuaVectorIndex, 0);
  metatable.Register("__newindex", cfunc_LuaVectorNewIndex, 0);
  return metatable;
}
