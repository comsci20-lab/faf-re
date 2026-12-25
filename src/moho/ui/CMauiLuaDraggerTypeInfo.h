// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflected descriptor for `moho::CMauiLuaDragger`.
   *
   * Without it `scfa::LookupRType`/`scfa::REF_FindTypeNamed` cannot name the
   * class, so `SCR_FromLua_CMauiLuaDragger` fails to resolve the dragger Lua
   * hands to `PostDragger` and raises out of the binder. That kills the
   * `ButtonPress` handler in `lua/maui/button.lua` on its last statement, which
   * is why a front-end button lit up and depressed but its `OnClick` never ran.
   */
  class CMauiLuaDraggerTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Pre-registers the reflected `CMauiLuaDragger` descriptor.
     */
    CMauiLuaDraggerTypeInfo();

    ~CMauiLuaDraggerTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  void register_CMauiLuaDraggerTypeInfoStartup();
} // namespace moho
