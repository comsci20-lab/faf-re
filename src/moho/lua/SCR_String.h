// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/String.h"

struct lua_State;

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus

namespace moho
{
  class CScrLuaInitForm;

  /**
   * Wraps a contiguous std::string payload in an in-memory MemBufferStream and deserializes one tagged Lua value out of
   * it through SCR_FromByteStream. Returns the populated LuaObject by output parameter (RVO slot).
   */
  LuaPlus::LuaObject* SCR_FromString(LuaPlus::LuaObject* outObject, const fa::string& source, LuaPlus::LuaState* state);

  /**
   * Builds the fixed engine version string used by Lua and console callbacks.
   */
  [[nodiscard]] fa::string GetEngineVersion();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_STR_xtoiL`.
   */
  int cfunc_STR_xtoi(lua_State* luaContext);

  /**
   * Converts one hexadecimal string argument to a numeric value.
   */
  int cfunc_STR_xtoiL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `STR_xtoi`.
   */
  CScrLuaInitForm* func_STR_xtoi_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_STR_xtoi_LuaFuncDef`.
   */
  CScrLuaInitForm* register_STR_xtoi_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_STR_itoxL`.
   */
  int cfunc_STR_itox(lua_State* luaContext);

  /**
   * Validates one integer-like Lua arg and pushes its uppercase hexadecimal
   * string representation.
   */
  int cfunc_STR_itoxL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `STR_itox`.
   */
  CScrLuaInitForm* func_STR_itox_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_STR_itox_LuaFuncDef`.
   */
  CScrLuaInitForm* register_STR_itox_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_STR_Utf8LenL`.
   */
  int cfunc_STR_Utf8Len(lua_State* luaContext);

  /**
   * Returns UTF-8 codepoint count for one input string.
   */
  int cfunc_STR_Utf8LenL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `STR_Utf8Len`.
   */
  CScrLuaInitForm* func_STR_Utf8Len_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_STR_Utf8Len_LuaFuncDef`.
   */
  CScrLuaInitForm* register_STR_Utf8Len_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_STR_Utf8SubStringL`.
   */
  int cfunc_STR_Utf8SubString(lua_State* luaContext);

  /**
   * Validates `(string, start, count)` Lua args, returns the UTF-8 substring
   * at one-based `start` for `count` codepoints.
   */
  int cfunc_STR_Utf8SubStringL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `STR_Utf8SubString`.
   */
  CScrLuaInitForm* func_STR_Utf8SubString_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_STR_Utf8SubString_LuaFuncDef`.
   */
  CScrLuaInitForm* register_STR_Utf8SubString_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_STR_GetTokensL`.
   */
  int cfunc_STR_GetTokens(lua_State* luaContext);

  /**
   * Splits one input string by delimiter and returns a Lua table of tokens.
   */
  int cfunc_STR_GetTokensL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `STR_GetTokens`.
   */
  CScrLuaInitForm* func_STR_GetTokens_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_STR_GetTokens_LuaFuncDef`.
   */
  CScrLuaInitForm* register_STR_GetTokens_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_existsL`.
   */
  int cfunc_exists(lua_State* luaContext);

  /**
   * Returns Lua boolean indicating whether a resource path exists.
   */
  int cfunc_existsL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `exists`.
   */
  CScrLuaInitForm* func_exists_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_exists_LuaFuncDef`.
   */
  CScrLuaInitForm* register_exists_LuaFuncDef();

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc_GetVersionL`.
   */
  int cfunc_GetVersion(lua_State* luaContext);

  /**
   * Pushes one engine-version string and returns it.
   */
  int cfunc_GetVersionL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `GetVersion`.
   */
  CScrLuaInitForm* func_GetVersion_LuaFuncDef();

  /**
   * Startup thunk that forwards registration to `func_GetVersion_LuaFuncDef`.
   */
  CScrLuaInitForm* register_GetVersion_LuaFuncDef();
} // namespace moho
