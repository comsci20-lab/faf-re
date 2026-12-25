// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SMassInfoTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `SMassInfo` RTTI for this type-info helper.
     */
    SMassInfoTypeInfo();

    ~SMassInfoTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets size = 0x0C and finalizes.
     */
    void Init() override;
  };

  /**
   * Ensures startup construction of `SMassInfoTypeInfo` and installs process-exit cleanup.
   */
  void register_SMassInfoTypeInfoStartup();
} // namespace moho
