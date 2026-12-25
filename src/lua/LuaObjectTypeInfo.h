// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace LuaPlus
{
  class LuaObjectTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs the LuaObject runtime type descriptor and preregisters it
     * with reflection registry using `typeid(LuaObject)`.
     */
    LuaObjectTypeInfo();

    ~LuaObjectTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs the static `LuaObjectTypeInfo` descriptor in place, which
   * preregisters `LuaObject`, and hands its destructor to `atexit`.
   */
  scfa::RType* register_LuaObjectTypeInfo();
} // namespace LuaPlus
