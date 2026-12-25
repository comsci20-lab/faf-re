// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/SCR_Trace.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/lua/CScrLuaInitForm.h"

#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"

namespace
{
  constexpr const char* kTraceHelpText = "Trace(true) -- turns on debug tracing\nTrace(false) -- turns it off again";

} // namespace

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_TraceL`.
 */
int moho::cfunc_Trace(
  lua_State* const luaContext
)
{
  return cfunc_TraceL(moho::SCR_ResolveBindingState(luaContext));
}

/**
 * Validates one boolean argument for the `Trace` Lua API and returns no
 * Lua values.
 */
int moho::cfunc_TraceL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kTraceHelpText);

  const LuaPlus::LuaStackObject traceToggle(state, 1);
  (void)traceToggle.GetBoolean();
  return 0;
}

/**
 * Publishes the global Lua binder definition for `Trace`.
 */
moho::CScrLuaInitForm* moho::func_Trace_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_CoreLuaInitSet(), "Trace", &moho::cfunc_Trace, nullptr, "<global>", kTraceHelpText
  );
  return &binder;
}

/**
 * Startup thunk that forwards registration to `func_Trace_LuaFuncDef`.
 */
moho::CScrLuaInitForm* moho::register_Trace_LuaFuncDef()
{
  return func_Trace_LuaFuncDef();
}

namespace
{
  /**
   * Drives this file's Lua binder registrations.
   *
   * Nothing in this tree reproduces that array, so a thunk that no source line
   * names is simply never run - the binder is never constructed, the form never
   * joins its init-form set, and the global it publishes is missing at runtime
   * with no diagnostic beyond FAF's own "access to nonexistent global
   * variable".
   *
   * This object is that call, and it is also the source-level invocation
   * that keeps the thunks out of the linker's dead-strip.
   */
  struct SCRTraceLuaBinderBootstrap
  {
    SCRTraceLuaBinderBootstrap()
    {
      (void)::moho::register_Trace_LuaFuncDef();
    }
  };

  const SCRTraceLuaBinderBootstrap gSCRTraceLuaBinderBootstrap{};
} // namespace
