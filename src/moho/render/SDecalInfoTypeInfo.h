// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the world decal descriptor `moho::SDecalInfo`.
   */
  class SDecalInfoTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `SDecalInfo` RTTI so lookup resolves to this type helper.
     */
    SDecalInfoTypeInfo();

    ~SDecalInfoTypeInfo() override;

    /**
     * Returns the reflection type name literal for SDecalInfo.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for SDecalInfo, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `SDecalInfo` type-info object and installs process-exit cleanup.
   */
  void register_SDecalInfoTypeInfo();
} // namespace moho
