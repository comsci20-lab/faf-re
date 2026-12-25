// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/debug/RDebugOverlayClass.h"

namespace moho
{
  class RDebugNavPathTypeInfo : public RDebugOverlayClass
  {
  public:
    ~RDebugNavPathTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `RDebugNavPath`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `RDebugNavPath`
     * (`sizeof = 0x0C`) and registers the `RDebugOverlay` base.
     */
    void Init() override;

  private:
    /**
     * Allocates and default-constructs a `RDebugNavPath` reflected object.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs a `RDebugNavPath` in caller-provided storage.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Invokes deleting-dtor path for `RDebugNavPath`.
     */
    static void Delete(void* objectStorage);

    /**
     * Invokes non-deleting destructor path for `RDebugNavPath`.
     */
    static void Destruct(void* objectStorage);

    /**
     * Registers `RDebugOverlay` as reflection base for `RDebugNavPath`.
     */
    static void AddBase_RDebugOverlay(scfa::RType* typeInfo);
  };
} // namespace moho
