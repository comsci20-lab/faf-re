// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class BVIntSetTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the BVIntSet reflection descriptor.
     */
    BVIntSetTypeInfo();

    ~BVIntSetTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected BVIntSet size metadata and finalizes the descriptor.
     */
    void Init() override;
  };

  /**
   * Constructs the static `BVIntSetTypeInfo` object.
   */
  void register_BVIntSetTypeInfo();
} // namespace moho
