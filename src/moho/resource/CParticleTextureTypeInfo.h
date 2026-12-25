// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CParticleTextureTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `CParticleTexture`.
     */
    CParticleTextureTypeInfo();

    ~CParticleTextureTypeInfo() override;

    /**
     * Returns reflection type-name literal for `CParticleTexture`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CParticleTexture` (`sizeof = 0x2C`)
     * and finalizes field/base indices.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `CParticleTextureTypeInfo`.
   */
  void register_CParticleTextureTypeInfo();
} // namespace moho
