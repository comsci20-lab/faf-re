// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaObjectFactory.h"

namespace moho
{
  /**
   * Owns the shared Lua metatable used by vector-like Lua tables
   * (`Vector`, `Vector2`, `Quaternion` conversion helpers).
   */
  class CLuaVectorMetatableFactory final : public CScrLuaObjectFactory
  {
  public:
    /**
     * Initializes the singleton factory object and assigns
     * a unique `CScrLuaObjectFactory` cache index.
     */
    CLuaVectorMetatableFactory();

    [[nodiscard]]
    static CLuaVectorMetatableFactory& Instance();

  protected:
    /**
     * Creates vector metatable and binds metamethods: - `__index` -> vector component getter (`x`,`y`,`z`) -
     * `__newindex` -> vector component setter (`x`,`y`,`z`)
     */
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    static CLuaVectorMetatableFactory sInstance;
  };
} // namespace moho
