// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitMoveTask;

  /**
   * Type-info owner for `CUnitMoveTask`.
   */
  class CUnitMoveTaskTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets move-task reflected size/callback lanes, registers reflected base
     * slices, and finalizes type-info initialization.
     */
    void Init() override;

    /**
     * Allocates one `CUnitMoveTask` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CUnitMoveTask` in caller storage and returns
     * a typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);

  private:
    /**
     * Assigns all lifecycle callbacks (`NewRef`, `CtrRef`, delete, destruct)
     * onto one move-task type descriptor.
     */
    static void AssignAllLifecycleCallbacks(CUnitMoveTaskTypeInfo& typeInfo);

    /**
     * Assigns constructor-lane callbacks (`NewRef`, `CtrRef`) to one move-task
     * type descriptor.
     */
    static void AssignCtorCallbacks(CUnitMoveTaskTypeInfo& typeInfo);

    /**
     * Assigns destructor-lane callbacks (delete + in-place destruct) to one
     * move-task type descriptor.
     */
    static void AssignDtorCallbacks(CUnitMoveTaskTypeInfo& typeInfo);

    /**
     * Registers the `CCommandTask` primary base at offset 0.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers the `Listener<EAiNavigatorEvent>` sub-object base.
     */
    static void AddBase_Listener_EAiNavigatorEvent(scfa::RType* typeInfo);

    /**
     * Registers the `Listener<EFormationdStatus>` sub-object base.
     */
    static void AddBase_Listener_EFormationdStatus(scfa::RType* typeInfo);

    /**
     * Registers the `Listener<ECommandEvent>` sub-object base.
     */
    static void AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);
  };

  /**
   * Constructs/preregisters the startup `CUnitMoveTaskTypeInfo` reflection
   * lane.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitMoveTaskTypeInfo();
} // namespace moho
