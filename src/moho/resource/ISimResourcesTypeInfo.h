// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ISimResourcesTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes base reflection state and preregisters RTTI ownership for
     * `ISimResources`.
     */
    ISimResourcesTypeInfo();

    ~ISimResourcesTypeInfo() override;

    /**
     * Returns reflection type-name literal for `ISimResources`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes `ISimResources` reflection metadata and registers
     * `IResources` as base metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `IResources` as reflection base metadata at offset `0`.
     */
    static void AddBase_IResources(scfa::RType* typeInfo);
  };

  /**
   * Constructs startup-owned `ISimResourcesTypeInfo` storage and registers
   * process-exit teardown.
   */
  void register_ISimResourcesTypeInfo();
} // namespace moho
