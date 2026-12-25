// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaBinder.h"

#include "scfa/core/profiling/ProfileNames.h"

namespace moho
{
  /**
   * Initializes a CScrLuaBinder instance and links it into the set via CScrLuaInitForm.
   */
  CScrLuaBinder::CScrLuaBinder(
    CScrLuaInitFormSet& set,
    const char* name,
    const LuaFunction function,
    CScrLuaObjectFactory* ownerFactory,
    const char* groupName,
    const char* docString
  )
    : CScrLuaInitForm(set, name, groupName, docString)
    , mFunction(function)
    , mOwnerFactory(ownerFactory)
  {
#if defined(TRACY_ENABLE)
    // Profile builds: the Lua call path names its zone after the bound function.
    scfa::profiling::NameLuaCFunction(reinterpret_cast<const void*>(function), groupName, name);
#endif
  }

  /**
   * Copies base form metadata and all binder-local fields.
   */
  CScrLuaBinder::CScrLuaBinder(
    const CScrLuaBinder& other
  )
    : CScrLuaInitForm(other)
    , mFunction(other.mFunction)
    , mOwnerFactory(other.mOwnerFactory)
  {}

  /**
   * Registers the bound function on either a factory-produced object table or Lua globals.
   */
  void CScrLuaBinder::Run(
    LuaPlus::LuaState* const state
  )
  {
    if (mOwnerFactory) {
      LuaPlus::LuaObject owner = mOwnerFactory->Get(state);
      owner.Register(mName, mFunction, 0);
      return;
    }

    LuaPlus::LuaObject globals = state->GetGlobals();
    globals.Register(mName, mFunction, 0);
  }
} // namespace moho
