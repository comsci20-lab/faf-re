// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/math/Sphere3.h"

namespace moho
{
  class Sphere3fTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for `moho::math::Sphere3<float>`.
     */
    Sphere3fTypeInfo();

    /**
     * Releases dynamic field/base reflection metadata storage.
     */
    ~Sphere3fTypeInfo() override;

    /**
     * Returns the reflection type name string for Sphere3f.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets runtime reflection size and finalizes base `RType` initialization.
     */
    void Init() override;
  };

  /**
   * Constructs startup-owned Sphere3f type metadata and installs process-exit
   * teardown.
   */
  void register_Sphere3fTypeInfo();
} // namespace moho
