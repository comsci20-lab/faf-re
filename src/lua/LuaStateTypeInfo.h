// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace LuaPlus
{
  class LuaStateTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs the LuaState runtime type descriptor and preregisters it
     * with reflection registry using `typeid(LuaState)`.
     */
    LuaStateTypeInfo();

    ~LuaStateTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs the static `LuaStateTypeInfo` descriptor in place, which
   * preregisters `LuaState`, and hands its destructor to `atexit`.
   */
  scfa::RType* register_LuaStateTypeInfo();
} // namespace LuaPlus
