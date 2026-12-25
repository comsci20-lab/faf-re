// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct SBatchTextureData;

  class SBatchTextureDataTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for `SBatchTextureData`.
     */
    SBatchTextureDataTypeInfo();

    ~SBatchTextureDataTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Forces `SBatchTextureData` reflection preregistration bootstrap.
   */
  void register_SBatchTextureDataTypeInfo();
} // namespace moho
