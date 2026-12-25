// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/unit/ECommandEvent.h"

namespace moho
{
  /**
   * Owns the reflected enum descriptor for `ECommandEvent`.
   */
  class ECommandEventTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters `ECommandEvent` enum RTTI.
     */
    ECommandEventTypeInfo();

    ~ECommandEventTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Ensures `ECommandEvent` type-info is constructed and registered.
   */
  void register_ECommandEventTypeInfo();
} // namespace moho
