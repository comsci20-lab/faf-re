// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"

namespace moho
{
  class CScrLuaBinder : public CScrLuaInitForm
  {
  public:
    using LuaFunction = int(__cdecl*)(lua_State*);

    /**
     * Builds a function binder init-form, wiring Lua C function and optional destination object factory.
     */
    CScrLuaBinder(
      CScrLuaInitFormSet& set,
      const char* name,
      LuaFunction function,
      CScrLuaObjectFactory* ownerFactory,
      const char* groupName,
      const char* docString
    );

    /**
     * Copy-constructs binder metadata and all trailing binder fields.
     */
    CScrLuaBinder(const CScrLuaBinder& other);

    /**
     * Registers a Lua C function either on globals or on a factory-provided object table.
     */
    void Run(LuaPlus::LuaState* state) override;

  public:
    LuaFunction mFunction;
    CScrLuaObjectFactory* mOwnerFactory;
  };
} // namespace moho
