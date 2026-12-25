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
   * Unwraps raw Lua callback context and forwards to `cfunc_TraceL`.
   */
  int cfunc_Trace(lua_State* luaContext);

  /**
   * Validates one boolean argument for the `Trace` Lua API and returns no
   * Lua values.
   */
  int cfunc_TraceL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `Trace`.
   */
  CScrLuaInitForm* func_Trace_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_Trace_LuaFuncDef`.
   */
  CScrLuaInitForm* register_Trace_LuaFuncDef();
} // namespace moho
