// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ETrailParamTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the reflected `ETrailParam` enum metadata.
     */
    ETrailParamTypeInfo();

    ~ETrailParamTypeInfo() override;

    /**
     * Returns the reflection type name literal for ETrailParam.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width, registers enum values, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers ETrailParam enum option names/values.
     */
    void AddEnums();
  };

  /**
   * Constructs the static `ETrailParamTypeInfo` descriptor in place and returns
   * it; construction preregisters `ETrailParam` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_ETrailParamTypeInfo();
} // namespace moho
