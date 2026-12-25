// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/debug/CPathDebugger.h"
#include "moho/lua/CScrLuaObjectFactory.h"

#include <typeinfo>

#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaClassBinder.h"
#include "moho/script/CScriptEvent.h"
#include "moho/debug/RDebugOverlayReflectionHelpers.h"

namespace
{
  constexpr const char* kCreatePathDebuggerName = "_c_CreatePathDebugger";
  constexpr const char* kCreatePathDebuggerHelpText = "_c_CreatePathDebugger(luaobj,spec)";
  constexpr const char* kCPathDebuggerLuaClassName = "CPathDebugger";
  constexpr const char* kCPathDebuggerDestroyName = "Destroy";
  constexpr const char* kCPathDebuggerDestroyHelpText = "Destroy the path debugger";

} // namespace

namespace moho
{
  CScrLuaMetatableFactory<CPathDebugger> CScrLuaMetatableFactory<CPathDebugger>::sInstance{};
  scfa::RType* CPathDebugger::sType = nullptr;

  CScrLuaMetatableFactory<CPathDebugger>& CScrLuaMetatableFactory<CPathDebugger>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CPathDebugger>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  /**
   * Allocates and stores the startup Lua metatable-factory index for
   * `CPathDebugger`.
   */
  int register_CScrLuaMetatableFactory_CPathDebugger_Index()
  {
    auto& instance = CScrLuaMetatableFactory<CPathDebugger>::Instance();
    instance.SetFactoryObjectIndexForRecovery(CScrLuaObjectFactory::AllocateFactoryObjectIndex());
    return 0;
  }

  namespace
  {
    struct CPathDebuggerFactoryIndexBootstrap
    {
      CPathDebuggerFactoryIndexBootstrap()
      {
        (void)moho::register_CScrLuaMetatableFactory_CPathDebugger_Index();
      }
    };

    CPathDebuggerFactoryIndexBootstrap gCPathDebuggerFactoryIndexBootstrap;
  } // namespace

  CPathDebugger::CPathDebugger(
    const LuaPlus::LuaObject& luaObject
  )
  {
    SetLuaObject(luaObject);
  }

  scfa::RType* CPathDebugger::GetClass() const
  {
    return debug_reflection::ResolveObjectType<CPathDebugger>(sType);
  }

  scfa::RRef CPathDebugger::GetDerivedObjectRef()
  {
    return debug_reflection::MakeRef(this, GetClass());
  }

  CPathDebugger::~CPathDebugger() = default;

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc__c_CreatePathDebuggerL`.
   */
  int cfunc__c_CreatePathDebugger(
    lua_State* const luaContext
  )
  {
    return cfunc__c_CreatePathDebuggerL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes global Lua binder metadata for `_c_CreatePathDebugger`.
   */
  CScrLuaInitForm* func__c_CreatePathDebugger_LuaFuncDef()
  {
    static CCreatePathDebugger_LuaFuncDef binder(
      moho::SCR_UserLuaInitSet(),
      kCreatePathDebuggerName,
      &cfunc__c_CreatePathDebugger,
      nullptr,
      "<global>",
      kCreatePathDebuggerHelpText
    );
    return &binder;
  }

  /**
   * Validates `(luaobj, spec)` argument shape, creates one `CPathDebugger`
   * script object from the first argument, and pushes its Lua object.
   */
  int cfunc__c_CreatePathDebuggerL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 2, kCreatePathDebuggerHelpText);

    CPathDebugger* pathDebugger = nullptr;
    {
      const LuaPlus::LuaObject luaObjectArgument(LuaPlus::LuaStackObject(state, 1));
      pathDebugger = new CPathDebugger(luaObjectArgument);
    }

    pathDebugger->mLuaObj.PushStack(state);
    return 1;
  }

  /**
   * Unwraps raw Lua callback context and forwards to
   * `cfunc_CPathDebuggerDestroyL`.
   */
  int cfunc_CPathDebuggerDestroy(
    lua_State* const luaContext
  )
  {
    return cfunc_CPathDebuggerDestroyL(moho::SCR_ResolveBindingState(luaContext));
  }

  /**
   * Publishes Lua binder metadata for `CPathDebugger:Destroy`.
   */
  CScrLuaInitForm* func_CPathDebuggerDestroy_LuaFuncDef()
  {
    static CPathDebuggerDestroy_LuaFuncDef binder(
      moho::SCR_UserLuaInitSet(),
      kCPathDebuggerDestroyName,
      &cfunc_CPathDebuggerDestroy,
      &CScrLuaMetatableFactory<CPathDebugger>::Instance(),
      kCPathDebuggerLuaClassName,
      kCPathDebuggerDestroyHelpText
    );
    return &binder;
  }

  /**
   * Validates one `CPathDebugger` argument from Lua, resolves object ownership,
   * and deletes the script object when it is still alive.
   */
  int cfunc_CPathDebuggerDestroyL(
    LuaPlus::LuaState* const state
  )
  {
    moho::SCR_ExpectExactArgs(state, 1, kCPathDebuggerDestroyHelpText);

    CPathDebugger* pathDebugger = nullptr;
    {
      const LuaPlus::LuaObject pathDebuggerObject(LuaPlus::LuaStackObject(state, 1));
      pathDebugger = SCR_FromLua_CPathDebugger(pathDebuggerObject, state);
    }

    if (pathDebugger != nullptr) {
      delete pathDebugger;
    }

    return 0;
  }

  /**
   * Registers the class binder for the `moho.PathDebugger` method table.
   */
  CScrLuaInitForm* register_moho_PathDebugger_methods_ClassBinder()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_UserLuaInitSet(),
      "moho.PathDebugger_methods",
      &CScrLuaMetatableFactory<CPathDebugger>::Instance(),
      kCPathDebuggerLuaClassName,
      ""
    );
    return &binder;
  }
} // namespace moho

namespace
{
  /**
   * Drives this file's Lua binder definitions.
   *
   * Each `func_*_LuaFuncDef` builds a function-local `CScrLuaBinder` and links
   * it into its init-form set.
   *
   * This object is that call, and the source-level invocation that keeps these
   * definitions off the linker's dead-strip list.
   */
  struct CPathDebuggerLuaFuncDefBootstrap
  {
    CPathDebuggerLuaFuncDefBootstrap()
    {
      (void)::moho::func__c_CreatePathDebugger_LuaFuncDef();
      (void)::moho::register_moho_PathDebugger_methods_ClassBinder();
      (void)::moho::func_CPathDebuggerDestroy_LuaFuncDef();
    }
  };

  const CPathDebuggerLuaFuncDefBootstrap gCPathDebuggerLuaFuncDefBootstrap{};
} // namespace
