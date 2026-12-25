// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RD3DTextureResourceTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base state and preregisters `RD3DTextureResource` metadata.
     */
    RD3DTextureResourceTypeInfo();

    ~RD3DTextureResourceTypeInfo() override;

    /**
     * Returns reflection type-name literal for `RD3DTextureResource`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes `RD3DTextureResource` reflection metadata and registers
     * `ID3DTextureSheet` as base metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `ID3DTextureSheet` as reflection base metadata at offset `0`.
     */
    static void AddBase_ID3DTextureSheet(scfa::RType* typeInfo);
  };

  /**
   * Constructs the process-global `RD3DTextureResourceTypeInfo` object.
   */
  void register_RD3DTextureResourceTypeInfo();
} // namespace moho
