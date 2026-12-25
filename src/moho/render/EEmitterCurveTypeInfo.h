// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class EEmitterCurveTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the reflected `EEmitterCurve` enum metadata.
     */
    EEmitterCurveTypeInfo();

    ~EEmitterCurveTypeInfo() override;

    /**
     * Returns the reflection type name literal for EEmitterCurve.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width, registers enum values, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers EEmitterCurve enum option names/values.
     */
    void AddEnums();
  };

  /**
   * Constructs the static `EEmitterCurveTypeInfo` descriptor in place and returns it; construction preregisters
   * `EEmitterCurve` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_EEmitterCurveTypeInfo();
} // namespace moho
