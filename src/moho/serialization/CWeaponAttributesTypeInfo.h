// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct CWeaponAttributes;

  class CWeaponAttributesTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for `CWeaponAttributes`.
     */
    CWeaponAttributesTypeInfo();

    /**
     * Releases the reflected type-info payload and its dynamic vectors.
     */
    ~CWeaponAttributesTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `CWeaponAttributes`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected `CWeaponAttributes` size metadata and finalizes the type.
     */
    void Init() override;
  };

  void preregister_CWeaponAttributesTypeInfo();

} // namespace moho
