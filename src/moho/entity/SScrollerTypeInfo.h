// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the texture-scroll lane descriptor `moho::SScroller`.
   */
  class SScrollerTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `SScroller` RTTI so lookup resolves to this type helper.
     */
    SScrollerTypeInfo();

    ~SScrollerTypeInfo() override;

    /**
     * Returns the reflection type name literal for SScroller.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for SScroller, then performs base-init/finalization.
     */
    void Init() override;
  };

  /**
   * Registers the `SScroller` type-info object and installs process-exit cleanup.
   */
  void register_SScrollerTypeInfo();
} // namespace moho
