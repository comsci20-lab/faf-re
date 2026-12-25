// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/lua/CScrLuaBinderFwd.h"

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus
struct lua_State;

namespace moho
{
  /**
   * Forwards startup registration to `func_AITarget_LuaFuncDef`.
   */
  void register_AITarget_LuaFuncDef();

  /**
   * Unwraps Lua callback context and forwards to `cfunc_AITargetL`.
   */
  int cfunc_AITarget(lua_State* luaContext);

  /**
   * Builds one `CAiTarget` from optional Lua arg#1 (`Entity` object or
   * position table) and returns the Lua target object payload.
   */
  int cfunc_AITargetL(LuaPlus::LuaState* state);

  /**
   * Initializes the `AITarget` Lua binder record and links it into the global
   * script init list.
   */
  void func_AITarget_LuaFuncDef();

  using AITarget_LuaFuncDef = ::moho::CScrLuaBinder;
} // namespace moho
