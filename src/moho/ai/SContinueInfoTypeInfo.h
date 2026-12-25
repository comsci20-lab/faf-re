// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SContinueInfoTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `SContinueInfo` RTTI so lookup resolves to this type
     * helper.
     */
    SContinueInfoTypeInfo();

    ~SContinueInfoTypeInfo() override;

    /**
     * Returns the reflection type name literal for `SContinueInfo`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes object size and finalizes metadata.
     */
    void Init() override;
  };

  /**
   * Constructs startup-owned `SContinueInfoTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_SContinueInfoTypeInfo();
} // namespace moho
