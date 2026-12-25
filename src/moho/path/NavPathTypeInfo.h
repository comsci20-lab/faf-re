// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the packed grid-cell path payload
   * `moho::SNavPath`.
   */
  class NavPathTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the NavPath reflection descriptor.
     */
    NavPathTypeInfo();

    ~NavPathTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected NavPath size metadata and finalizes the descriptor.
     */
    void Init() override;
  };

  /**
   * Constructs the startup `NavPathTypeInfo` object, which preregisters it.
   */
  void register_NavPathTypeInfo();
} // namespace moho
