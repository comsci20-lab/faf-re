// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlayClass.h"

namespace moho
{
  class RDebugWeaponsTypeInfo : public RDebugOverlayClass
  {
  public:
    ~RDebugWeaponsTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `RDebugWeapons`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `RDebugWeapons`
     * (`sizeof = 0x0C`) and registers the `RDebugOverlay` base.
     */
    void Init() override;

  private:
    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);

    static void AddBase_RDebugOverlay(scfa::RType* typeInfo);
  };
} // namespace moho
