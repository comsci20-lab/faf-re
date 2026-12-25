// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinderFwd.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/misc/IConOutputHandler.h"

namespace moho
{
  /**
   * Bases: `IConOutputHandler`, then `scfa::RObject`.
   */
  class CLuaConOutputHandler final : public IConOutputHandler, public scfa::RObject
  {
  public:
    /**
     * Initializes intrusive-list linkage and stores one Lua callback object.
     */
    explicit CLuaConOutputHandler(const LuaPlus::LuaObject& callback);

    ~CLuaConOutputHandler() override;

    [[nodiscard]]
    scfa::RType* GetClass() const override;

    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Forwards one console line into stored Lua callback.
     */
    void Handle(const char* text) override;

  public:
    static scfa::RType* sType;
    static scfa::RType* sPointerType;

    /**
     * Returns the reflection descriptor for `CLuaConOutputHandler*`, resolving
     * it into `sPointerType` on first use.
     */
    [[nodiscard]]
    static scfa::RType* GetPointerType();

    LuaPlus::LuaFunction<void> mCallback;
  };

  template <>
  class CScrLuaMetatableFactory<CLuaConOutputHandler*> final : public CScrLuaObjectFactory
  {
  public:
    /**
     * Initializes object-factory metadata for CLuaConOutputHandler userdata.
     */
    CScrLuaMetatableFactory();

    [[nodiscard]]
    static CScrLuaMetatableFactory& Instance();

  protected:
    /**
     * Builds a simple metatable (`__index = self`) for handler userdata.
     */
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    static CScrLuaMetatableFactory sInstance;
  };

  class CLuaConOutputHandlerTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregistered RTTI constructor for the CLuaConOutputHandler reflection type.
     */
    CLuaConOutputHandlerTypeInfo();

    ~CLuaConOutputHandlerTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Registers `scfa::RObject` as base class.
     */
    static void AddBaseRObject(scfa::RType* typeInfo);
  };

  using AddConsoleOutputReciever_LuaFuncDef = ::moho::CScrLuaBinder;

  using RemoveConsoleOutputReciever_LuaFuncDef = ::moho::CScrLuaBinder;

  /**
   * Returns the global Lua binder definition for AddConsoleOutputReciever.
   */
  [[nodiscard]]
  CScrLuaInitForm* func_AddConsoleOutputReciever_LuaFuncDef();

  /**
   * Returns the global Lua binder definition for RemoveConsoleOutputReciever.
   */
  [[nodiscard]]
  CScrLuaInitForm* func_RemoveConsoleOutputReciever_LuaFuncDef();

  /**
   * Startup thunk that forwards to `func_AddConsoleOutputReciever_LuaFuncDef`.
   */
  [[nodiscard]]
  CScrLuaInitForm* register_AddConsoleOutputReciever_LuaFuncDef();

  /**
   * Startup thunk that forwards to `func_RemoveConsoleOutputReciever_LuaFuncDef`.
   */
  [[nodiscard]]
  CScrLuaInitForm* register_RemoveConsoleOutputReciever_LuaFuncDef();

  /**
   * Wraps a native handler pointer into Lua userdata with CLuaConOutputHandler
   * metatable.
   */
  [[nodiscard]]
  LuaPlus::LuaObject SCR_CreateLuaConOutputHandlerObject(LuaPlus::LuaState* state, CLuaConOutputHandler* handler);

  /**
   * Resolves `_c_object` from Lua table/userdata payload and returns pointer
   * slot (`CLuaConOutputHandler**`) encoded in userdata RTTI reference.
   */
  [[nodiscard]]
  CLuaConOutputHandler** SCR_GetLuaConOutputHandlerSlot(const LuaPlus::LuaObject& object);

  /**
   * Unwraps Lua binding context and dispatches to LuaState overload.
   */
  int cfunc_AddConsoleOutputReciever(lua_State* luaContext);

  /**
   * Adds one Lua callback receiver and returns wrapped userdata.
   */
  int cfunc_AddConsoleOutputRecieverL(LuaPlus::LuaState* state);

  /**
   * Unwraps Lua binding context and dispatches to LuaState overload.
   */
  int cfunc_RemoveConsoleOutputReciever(lua_State* luaContext);

  /**
   * Removes one registered output receiver and destroys it.
   */
  int cfunc_RemoveConsoleOutputRecieverL(LuaPlus::LuaState* state);
} // namespace moho
