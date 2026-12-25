// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IAiFormationDBTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `IAiFormationDB` RTTI so lookup resolves to this type helper.
     */
    IAiFormationDBTypeInfo();

    ~IAiFormationDBTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs startup-owned `IAiFormationDBTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_IAiFormationDBTypeInfo();
} // namespace moho
