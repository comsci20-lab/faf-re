// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"

namespace moho
{
  class CScrLuaClassBinder : public CScrLuaInitForm
  {
  public:
    /**
     * Creates a class/object binder that publishes a factory object at a dotted Lua path.
     */
    CScrLuaClassBinder(
      CScrLuaInitFormSet& set,
      const char* name,
      CScrLuaObjectFactory* classFactory,
      const char* groupName,
      const char* docString
    );

    /**
     * Copy-constructs class binder metadata and class factory pointer.
     */
    CScrLuaClassBinder(const CScrLuaClassBinder& other);

    /**
     * Walks/creates nested tables for dotted prefixes and stores the factory object at the final segment.
     */
    void Run(LuaPlus::LuaState* state) override;

  public:
    CScrLuaObjectFactory* mClassFactory;
  };
} // namespace moho
