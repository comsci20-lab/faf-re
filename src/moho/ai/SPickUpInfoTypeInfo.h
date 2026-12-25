// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the transport pickup-candidate entry `moho::SPickUpInfo`.
   */
  class SPickUpInfoTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `SPickUpInfo` RTTI so lookup resolves to this type helper.
     */
    SPickUpInfoTypeInfo();

    ~SPickUpInfoTypeInfo() override;

    /**
     * Returns the reflection type name literal for SPickUpInfo.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for SPickUpInfo, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `SPickUpInfo` type-info object and installs process-exit cleanup.
   */
  void register_SPickUpInfoTypeInfo();
} // namespace moho
