// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Owns reflected metadata for the `EUIState` enum.
   */
  class EUIStateTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the reflected `EUIState` enum metadata.
     */
    EUIStateTypeInfo();

    /**
     * Releases the reflected `EUIState` enum descriptor.
     */
    ~EUIStateTypeInfo() override;

    /**
     * Returns the reflected type label for `EUIState`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets enum width, registers enum entries, and finalizes the type.
     */
    void Init() override;

  private:
    /**
     * Registers the `UIS_` enum name/value map in reflected metadata.
     */
    void AddEnums();
  };

  /**
   * Constructs the EUIState enum type info, which is what runs
   * PreRegisterRType for the enum.
   */
  void register_EUIStateTypeInfoStartup();
} // namespace moho
