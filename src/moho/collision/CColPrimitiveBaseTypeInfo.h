// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CColPrimitiveBaseTypeInfo : public scfa::RType
  {
  public:
    ~CColPrimitiveBaseTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `CColPrimitiveBase`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CColPrimitiveBase`
     * (`sizeof = 0x04`) and finalizes type setup.
     */
    void Init() override;
  };

  /**
   * Installs the startup-owned `CColPrimitiveBaseTypeInfo` instance.
   */
  void register_CColPrimitiveBaseTypeInfo();
} // namespace moho
