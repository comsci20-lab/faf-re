// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitMeleeAttackTargetTask;

  /**
   * Type-info owner for `CUnitMeleeAttackTargetTask`.
   */
  class CUnitMeleeAttackTargetTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitMeleeAttackTargetTask` RTTI into the reflection
     * lookup table.
     */
    CUnitMeleeAttackTargetTaskTypeInfo();

    ~CUnitMeleeAttackTargetTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for
     * `CUnitMeleeAttackTargetTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size (0x90), wires allocator callbacks, registers base
     * lanes, then finalizes reflection metadata.
     */
    void Init() override;

    /**
     * Registers `CCommandTask` as the primary reflection base.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers `Listener<EAiAttackerEvent>` as a secondary base at offset
     * `0x34`.
     */
    static void AddBase_Listener_EAiAttackerEvent(scfa::RType* typeInfo);

    /**
     * Registers `Listener<ECommandEvent>` as a secondary base at offset
     * `0x44`.
     */
    static void AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Allocates one `CUnitMeleeAttackTargetTask` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CUnitMeleeAttackTargetTask` in caller-provided
     * storage and returns typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitMeleeAttackTargetTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs in-place destructor for one `CUnitMeleeAttackTargetTask` without
     * deallocating storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the static `CUnitMeleeAttackTargetTaskTypeInfo` descriptor in
   * place and returns it.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitMeleeAttackTargetTaskTypeInfo();
} // namespace moho
