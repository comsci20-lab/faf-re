// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitPatrolTask;

  /**
   * Type-info owner for `CUnitPatrolTask`.
   */
  class CUnitPatrolTaskTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;
    void Init() override;

    /**
     * Registers `CCommandTask` as a reflected base.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers `Listener<ECommandEvent>` as a reflected base.
     */
    static void AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Registers `Listener<EFormationdStatus>` as a reflected base.
     */
    static void AddBase_Listener_EFormationdStatus(scfa::RType* typeInfo);
  };

  /**
   * Constructs/preregisters the startup `CUnitPatrolTaskTypeInfo` reflection
   * lane.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitPatrolTaskTypeInfo();
} // namespace moho
