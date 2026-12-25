// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SEfxCurveTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `SEfxCurve`.
     */
    SEfxCurveTypeInfo();

    ~SEfxCurveTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets `SEfxCurve` size metadata and finalizes reflection setup.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `SEfxCurveTypeInfo`.
   */
  void register_SEfxCurveTypeInfo();
} // namespace moho
