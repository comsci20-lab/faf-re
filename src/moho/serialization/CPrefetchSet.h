// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/serialization/PrefetchHandleBase.h"

namespace moho
{
  class CPrefetchSet
  {
  public:
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<CPrefetchSet>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive, int version, const scfa::RRef& ownerRef);

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<CPrefetchSet>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive, int version, const scfa::RRef& ownerRef);

    static scfa::RType* sType;

    /**
     * Rebuilds the prefetch-handle vector from one Lua table grouped by
     * prefetch-kind keys.
     */
    void Update(LuaPlus::LuaObject prefetchTable, LuaPlus::LuaState* state);

    /**
     * Clears all currently tracked prefetch handles.
     */
    void Reset();

    [[nodiscard]] static scfa::RType* StaticGetClass();

  public:
    fa::vector<PrefetchHandleBase> mHandles;
  };

  template <>
  class CScrLuaMetatableFactory<CPrefetchSet> final : public CScrLuaObjectFactory
  {
  public:
    [[nodiscard]] static CScrLuaMetatableFactory& Instance();

  protected:
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    static CScrLuaMetatableFactory sInstance;
  };

  /**
   * Creates one Lua userdata wrapper around a newly allocated `CPrefetchSet`.
   */
  LuaPlus::LuaObject func_CreatePrefetchSet(LuaPlus::LuaState* state);

  /**
   * Resolves native `CPrefetchSet*` from one Lua object or table `_c_object` lane.
   */
  CPrefetchSet* func_GetCObj_CPrefetchSet(LuaPlus::LuaObject object);

  int cfunc_CreatePrefetchSet(lua_State* luaContext);

  int cfunc_CreatePrefetchSetL(LuaPlus::LuaState* state);

  CScrLuaInitForm* func_CreatePrefetchSet_LuaFuncDef();

  /**
   * Startup thunk that forwards to `func_CreatePrefetchSet_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CreatePrefetchSet_LuaFuncDef();

  int cfunc_CPrefetchSetUpdate(lua_State* luaContext);

  int cfunc_CPrefetchSetUpdateL(LuaPlus::LuaState* state);

  CScrLuaInitForm* func_CPrefetchSetUpdate_LuaFuncDef();

  /**
   * Startup thunk that forwards to `func_CPrefetchSetUpdate_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CPrefetchSetUpdate_LuaFuncDef();

  int cfunc_CPrefetchSetReset(lua_State* luaContext);

  int cfunc_CPrefetchSetResetL(LuaPlus::LuaState* state);

  CScrLuaInitForm* func_CPrefetchSetReset_LuaFuncDef();

  /**
   * Startup thunk that forwards to `func_CPrefetchSetReset_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CPrefetchSetReset_LuaFuncDef();

  /**
   * Allocates one Lua metatable-factory index and stores it in
   * `CScrLuaMetatableFactory<CPrefetchSet>::sInstance`.
   */
  int register_CScrLuaMetatableFactory_CPrefetchSet_Index();

} // namespace moho
