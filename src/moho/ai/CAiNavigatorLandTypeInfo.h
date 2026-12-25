// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiNavigatorLandTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiNavigatorLand` RTTI so lookup resolves to this type
     * helper.
     */
    CAiNavigatorLandTypeInfo();

    ~CAiNavigatorLandTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs startup-owned `CAiNavigatorLandTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_CAiNavigatorLandTypeInfo();
} // namespace moho
