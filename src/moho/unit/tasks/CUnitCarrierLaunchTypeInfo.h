// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitCarrierLaunch;

  /**
   * Type-info owner for `CUnitCarrierLaunch`.
   */
  class CUnitCarrierLaunchTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;
    void Init() override;

    /**
     * Registers `CCommandTask` as this type's reflected base at offset 0.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Allocates one `CUnitCarrierLaunch` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CUnitCarrierLaunch` in caller storage and
     * returns a typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);
  };

  /**
   * Constructs/preregisters the startup `CUnitCarrierLaunchTypeInfo`
   * reflection lane.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitCarrierLaunchTypeInfo();
} // namespace moho
