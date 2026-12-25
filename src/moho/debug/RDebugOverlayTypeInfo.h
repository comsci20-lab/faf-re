// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RDebugOverlayTypeInfo : public scfa::RType
  {
  public:
    ~RDebugOverlayTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `RDebugOverlay`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `RDebugOverlay`
     * (`sizeof = 0x0C`) and registers the `scfa::RObject` base.
     */
    void Init() override;

  private:
    /**
     * Registers `scfa::RObject` as reflection base for `RDebugOverlay`.
     */
    static void AddBase_RObject(scfa::RType* typeInfo);
  };
} // namespace moho
