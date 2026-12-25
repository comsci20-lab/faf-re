// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitRepairTask;

  class CUnitRepairTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitRepairTask` RTTI into the reflection lookup table.
     */
    CUnitRepairTaskTypeInfo();

    ~CUnitRepairTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitRepairTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size (0x9C) and wires base / allocator callbacks.
     */
    void Init() override;

    /**
     * Registers `CCommandTask` as the primary reflection base at offset 0.
     */
    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers `Listener<ECommandEvent>` as the secondary reflection base at
     * offset `0x34`.
     */
    static void __stdcall AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Allocates one repair-task reflection object and returns its typed
     * reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one repair-task reflection object in caller-provided
     * storage and returns its typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned repair-task reflection object through the deleting
     * destructor lane.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the non-deleting destructor lane for one repair-task reflection
     * object.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitRepairTaskTypeInfo();
} // namespace moho
