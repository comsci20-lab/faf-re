// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CLuaWldUIProviderTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Pre-registers the reflected `CLuaWldUIProvider` descriptor.
     */
    CLuaWldUIProviderTypeInfo();

    ~CLuaWldUIProviderTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs the `CLuaWldUIProvider` type-info object.
   */
  void register_CLuaWldUIProviderTypeInfoStartup();
} // namespace moho
