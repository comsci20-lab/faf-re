// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CMauiScrollbarTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Pre-registers the reflected `CMauiScrollbar` descriptor.
     */
    CMauiScrollbarTypeInfo();

    ~CMauiScrollbarTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs the `CMauiScrollbar` type-info object.
   */
  void register_CMauiScrollbarTypeInfoStartup();
} // namespace moho
