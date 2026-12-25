// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitAttackTargetTask;

  class CUnitAttackTargetTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitAttackTargetTask` RTTI into the reflection lookup table.
     */
    CUnitAttackTargetTaskTypeInfo();

    ~CUnitAttackTargetTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitAttackTargetTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size (0x90) and wires base / allocator callbacks.
     */
    void Init() override;

    /**
     * Registers `CCommandTask` as the primary reflection base.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers `Listener<EAiAttackerEvent>` as a secondary reflection base at
     * offset `0x34`.
     */
    static void AddBase_Listener_EAiAttackerEvent(scfa::RType* typeInfo);

    /**
     * Registers `Listener<ECommandEvent>` as a secondary reflection base at
     * offset `0x44`.
     */
    static void AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Allocates one `CUnitAttackTargetTask` and returns typed reflection
     * reference for it.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CUnitAttackTargetTask` in caller-provided
     * storage and returns typed reflection reference for it.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitAttackTargetTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs in-place destructor for one `CUnitAttackTargetTask` without
     * deallocating storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitAttackTargetTaskTypeInfo();
} // namespace moho
