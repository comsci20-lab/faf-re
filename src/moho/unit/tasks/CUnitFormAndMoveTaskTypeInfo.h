// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitFormAndMoveTask;

  /**
   * Type-info owner for `CUnitFormAndMoveTask`.
   */
  class CUnitFormAndMoveTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs one type-info owner and preregisters
     * `CUnitFormAndMoveTask` RTTI binding.
     */
    CUnitFormAndMoveTaskTypeInfo();

    ~CUnitFormAndMoveTaskTypeInfo() override;

    /**
     * Returns the reflected type-name literal for `CUnitFormAndMoveTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size/callback lanes, registers reflected base slices, and
     * finalizes type-info initialization.
     */
    void Init() override;

    /**
     * Registers `CCommandTask` as the reflected primary base.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers `Listener<EAiNavigatorEvent>` as reflected secondary base at
     * offset `0x34`.
     */
    static void AddBase_Listener_EAiNavigatorEvent(scfa::RType* typeInfo);

    /**
     * Registers `Listener<EFormationdStatus>` as reflected secondary base at
     * offset `0x44`.
     */
    static void AddBase_Listener_EFormationdStatus(scfa::RType* typeInfo);

    /**
     * Registers `Listener<ECommandEvent>` as reflected secondary base at
     * offset `0x54`.
     */
    static void AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Allocates one `CUnitFormAndMoveTask` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CUnitFormAndMoveTask` in caller storage and
     * returns a typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitFormAndMoveTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs in-place destructor for one `CUnitFormAndMoveTask` without
     * deallocating storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitFormAndMoveTaskTypeInfo();
} // namespace moho
