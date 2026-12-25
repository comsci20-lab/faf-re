// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitCommandTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflection metadata for `CUnitCommand`.
     */
    CUnitCommandTypeInfo();

    ~CUnitCommandTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    static void AddBase_CScriptObject(scfa::RType* typeInfo);

    static void AddBase_Broadcaster_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Applies the base registration pair and version lane.
     */
    static void ApplyLegacyBaseVersionLane(scfa::RType* typeInfo);
  };

  /**
   * Ensures `CUnitCommandTypeInfo` is constructed and registers teardown.
   */
  void register_CUnitCommandTypeInfo();
} // namespace moho
