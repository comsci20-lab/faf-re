// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflected descriptor for `moho::CUIWorldView`.
   *
   * Without it `scfa::LookupRType` cannot name the class, so every
   * `SCR_FromLua_CUIWorldView` in the world-view binder family fails to resolve
   * the control Lua hands it and raises out of the binding - the same failure
   * that kept `CMauiLuaDragger` from ever running a button's `OnClick`.
   */
  class CUIWorldViewTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Pre-registers the reflected `CUIWorldView` descriptor.
     */
    CUIWorldViewTypeInfo();

    ~CUIWorldViewTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  void register_CUIWorldViewTypeInfoStartup();
} // namespace moho
