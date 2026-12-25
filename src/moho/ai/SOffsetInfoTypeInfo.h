// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the formation offset-slot descriptor `moho::SOffsetInfo`.
   */
  class SOffsetInfoTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `SOffsetInfo` RTTI so lookup resolves to this type helper.
     */
    SOffsetInfoTypeInfo();

    ~SOffsetInfoTypeInfo() override;

    /**
     * Returns the reflection type name literal for SOffsetInfo.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for SOffsetInfo, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `SOffsetInfo` type-info object and installs process-exit cleanup.
   */
  void register_SOffsetInfoTypeInfo();
} // namespace moho
