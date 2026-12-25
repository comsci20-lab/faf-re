// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "lua/LuaError.h"

#include "lua/LuaCrashDump.h"

/**
 * Constructs a `lua_Error` by forwarding `err` to `fa::runtime_error`, then stores `lua_state` in `L` and `errcode` in
 * `code`. The vtable is set by the usual C++ construction sequence.
 */
lua::lua_Error::lua_Error(
  lua_State* const lua_state,
  const int errcode,
  const char* const err
)
  : fa::runtime_error(err)
  , L(lua_state)
  , code(errcode)
{
  // Crash-report ring (deviation, documented): record the error so a later
  // crash report shows the failing script history. Log-only, bounded.
  RecordLuaError(lua_state, err);
}

/**
 * Takes the message from the value on top of the Lua stack. This is the form luaG_errormsg uses: by the time it throws,
 * the message - possibly rewritten by a _TRACEBACK handler - is already sitting there.
 */
lua::lua_Error::lua_Error(
  lua_State* const lua_state,
  const int errcode
)
  : fa::runtime_error(luaL_checklstring(lua_state, -1, nullptr))
  , L(lua_state)
  , code(errcode)
{
  // See the (state, errcode, err) overload for the diagnostics ring.
  RecordLuaError(lua_state, what());
}

/**
 * Copy-constructs one Lua error payload and preserves the source state's
 * `code` and `L` fields.
 */
lua::lua_Error::lua_Error(
  const lua::lua_Error& error
)
  : fa::runtime_error(error)
  , L(error.L)
  , code(error.code)
{}

/**
 * Implements base Lua error destruction by delegating to normal
 * `fa::runtime_error` teardown.
 */
lua::lua_Error::~lua_Error() = default;

/**
 * Copy-constructs one runtime-error lane from an existing Lua error payload.
 */
lua_RuntimeError::lua_RuntimeError(
  const lua::lua_Error& error
)
  : lua::lua_Error(error)
{}

/**
 * Implements the `lua_RuntimeError` virtual destruction lanes.
 */
lua_RuntimeError::~lua_RuntimeError() = default;

/**
 * Copy-constructs one error-error lane from an existing Lua error payload.
 */
lua_ErrorError::lua_ErrorError(
  const lua::lua_Error& error
)
  : lua::lua_Error(error)
{}

/**
 * Implements the `lua_ErrorError` virtual destruction lanes.
 */
lua_ErrorError::~lua_ErrorError() = default;

/**
 * Copies the base Lua error state into a syntax-error exception object and
 * leaves the derived syntax-error vtable installed.
 */
lua_SyntaxError::lua_SyntaxError(
  const lua::lua_Error& error
)
  : lua::lua_Error(error)
{}

/**
 * Implements the `lua_SyntaxError` virtual destruction lane.
 */
lua_SyntaxError::~lua_SyntaxError() = default;

/**
 * Copy-constructs one memory-error lane from an existing Lua error payload.
 */
lua_MemError::lua_MemError(
  const lua::lua_Error& error
)
  : lua::lua_Error(error)
{}

/**
 * Implements the `lua_MemError` virtual destruction lane.
 */
lua_MemError::~lua_MemError() = default;
