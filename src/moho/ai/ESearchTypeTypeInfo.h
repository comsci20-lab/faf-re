// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ESearchTypeTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Preregisters `ESearchType` enum metadata with the reflection runtime.
     */
    ESearchTypeTypeInfo();

    ~ESearchTypeTypeInfo() override;

    /**
     * Returns the reflection type name literal for `ESearchType`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width and finalizes metadata.
     */
    void Init() override;
  };

  /**
   * Constructs/preregisters startup RTTI descriptor for `ESearchType`.
   */
  void register_ESearchTypeTypeInfo();
} // namespace moho
