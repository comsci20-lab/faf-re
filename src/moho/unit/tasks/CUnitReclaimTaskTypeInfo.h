// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitReclaimTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Returns the reflected type name literal for `CUnitReclaimTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reclaim-task reflected size/callback lanes, registers reflected base
     * slices, and finalizes type-info initialization.
     */
    void Init() override;

    /**
     * Assigns all lifecycle callbacks (`NewRef`, `CtrRef`, delete, destruct)
     * to one reclaim-task type descriptor.
     */
    static scfa::RType* AssignAllLifecycleCallbacks(scfa::RType* typeInfo);

    /**
     * Assigns constructor-lane callbacks (`NewRef`, `CtrRef`) to one reclaim-task
     * type descriptor.
     */
    static scfa::RType* AssignCtorCallbacks(scfa::RType* typeInfo);

    /**
     * Assigns destructor-lane callbacks (delete + in-place destruct) to one
     * reclaim-task type descriptor.
     */
    static scfa::RType* AssignDtorCallbacks(scfa::RType* typeInfo);

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static void __stdcall AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };
} // namespace moho
