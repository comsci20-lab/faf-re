// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IResourcesTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes base reflection state and preregisters RTTI ownership for
     * `IResources`.
     */
    IResourcesTypeInfo();

    ~IResourcesTypeInfo() override;

    /**
     * Returns reflection type-name literal for `IResources`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `IResources` (`sizeof = 0x04`).
     */
    void Init() override;
  };

  /**
   * Constructs startup-owned `IResourcesTypeInfo` storage and registers
   * process-exit teardown.
   */
  void register_IResourcesTypeInfo();
} // namespace moho
