// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CBuildTaskHelper;

  class CBuildTaskHelperTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CBuildTaskHelper` RTTI into the reflection lookup table.
     */
    CBuildTaskHelperTypeInfo();

    ~CBuildTaskHelperTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CBuildTaskHelper`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size (0x44) and finalizes metadata.
     */
    void Init() override;
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CBuildTaskHelperTypeInfo();
} // namespace moho
