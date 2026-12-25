// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/lua/CScrLuaBinderFwd.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/script/CScriptObject.h"

struct lua_State;

namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  class CPathDebugger : public CScriptObject
  {
  public:
    static scfa::RType* sType;

    /**
     * Constructs CScriptObject base state, and binds the provided Lua object.
     */
    explicit CPathDebugger(const LuaPlus::LuaObject& luaObject);

    /**
     * Returns cached reflection descriptor for `CPathDebugger`.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference.
     */
    scfa::RRef GetDerivedObjectRef() override;

    ~CPathDebugger() override;
  };

  template <>
  class CScrLuaMetatableFactory<CPathDebugger> final : public CScrLuaObjectFactory
  {
  public:
    [[nodiscard]]
    static CScrLuaMetatableFactory& Instance();

  protected:
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    static CScrLuaMetatableFactory sInstance;
  };

  using CPathDebuggerDestroy_LuaFuncDef = ::moho::CScrLuaBinder;
  using CCreatePathDebugger_LuaFuncDef = ::moho::CScrLuaBinder;

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc__c_CreatePathDebuggerL`.
   */
  int cfunc__c_CreatePathDebugger(lua_State* luaContext);

  /**
   * Publishes global Lua binder metadata for `_c_CreatePathDebugger`.
   */
  CScrLuaInitForm* func__c_CreatePathDebugger_LuaFuncDef();

  /**
   * Validates `(luaobj, spec)` argument shape, creates one `CPathDebugger`
   * script object from the first argument, and pushes its Lua object.
   */
  int cfunc__c_CreatePathDebuggerL(LuaPlus::LuaState* state);

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc_CPathDebuggerDestroyL`.
   */
  int cfunc_CPathDebuggerDestroy(lua_State* luaContext);

  /**
   * Publishes Lua binder metadata for `CPathDebugger:Destroy`.
   */
  CScrLuaInitForm* func_CPathDebuggerDestroy_LuaFuncDef();

  /**
   * Validates one `CPathDebugger` argument from Lua, resolves object ownership,
   * and deletes the script object when it is still alive.
   */
  int cfunc_CPathDebuggerDestroyL(LuaPlus::LuaState* state);
} // namespace moho
