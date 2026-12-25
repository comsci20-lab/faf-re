// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CFormationInstance;

  /**
   * Owns reflected metadata for `CFormationInstance`, the un-AI-specialized
   * formation-instance base. `CAiFormationInstanceTypeInfo::Init`
   * (`CAiFormationInstanceTypeInfo.cpp`) resolves this type by name
   * ("CFormationInstance") and registers it as `CAiFormationInstance`'s
   * reflected base.
   */
  class CFormationInstanceTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters the `CFormationInstance` RTTI descriptor during startup.
     */
    CFormationInstanceTypeInfo();

    /**
     * Defaulted in source: the compiler-generated `~RType()` reproduces this
     * behavior.
     */
    ~CFormationInstanceTypeInfo() override = default;

    /**
     * Returns the reflected type label for `CFormationInstance`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected width to `sizeof(CFormationInstance)`, adds `IFormationInstance` as the reflected base
     * (matching `CFormationInstance : public IFormationInstance`), and finalizes the type metadata.
     */
    void Init() override;
  };

  /**
   * Constructs the startup-owned `CFormationInstanceTypeInfo` singleton.
   * Dispatched from `.CRT$XCL` (`__xc_a`).
   */
  void register_CFormationInstanceTypeInfo();
} // namespace moho
