// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RDebugOverlayClassTypeInfo : public scfa::RType
  {
  public:
    ~RDebugOverlayClassTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `RDebugOverlayClass`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `RDebugOverlayClass`
     * (`sizeof = 0xA8`) and registers the `scfa::RType` base.
     */
    void Init() override;

  private:
    /**
     * Registers `scfa::RType` as reflection base for `RDebugOverlayClass`.
     */
    static void AddBase_RType(scfa::RType* typeInfo);
  };
} // namespace moho
