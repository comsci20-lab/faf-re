// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/command/SSTICommandIssueData.h"

namespace moho
{
  class EUnitCommandTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the enum type descriptor for `EUnitCommandType` with the reflection registry.
     */
    EUnitCommandTypeTypeInfo();

    ~EUnitCommandTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs the static `EUnitCommandTypeTypeInfo` descriptor -- construction preregisters `EUnitCommandType` with
   * the reflection registry.
   */
  void register_EUnitCommandTypeTypeInfo();
} // namespace moho
