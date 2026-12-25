// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ID3DTextureSheetTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base state and preregisters `ID3DTextureSheet` metadata.
     */
    ID3DTextureSheetTypeInfo();

    ~ID3DTextureSheetTypeInfo() override;

    /**
     * Returns reflection type-name literal for `ID3DTextureSheet`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets object-size metadata for `ID3DTextureSheet` and finalizes base
     * reflection initialization.
     */
    void Init() override;
  };

  /**
   * Constructs the process-global `ID3DTextureSheetTypeInfo` object.
   */
  void register_ID3DTextureSheetTypeInfo();
} // namespace moho
