// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitGuardTask;

  /**
   * Type-info owner for `CUnitGuardTask`.
   */
  class CUnitGuardTaskTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected object size/callback lanes, then registers
     * `CCommandTask` and `Listener<ECommandEvent>` bases.
     */
    void Init() override;

    /**
     * Allocates one `CUnitGuardTask` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `CUnitGuardTask` in caller-provided storage and returns a
     * typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitGuardTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the in-place `CUnitGuardTask` destructor on placement storage.
     */
    static void Destruct(void* objectStorage);

    /**
     * Registers `CCommandTask` as the primary reflection base.
     */
    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers `Listener<ECommandEvent>` as the secondary reflection base at
     * offset `0x34`.
     */
    static void __stdcall AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);
  };

  /**
   * Constructs/preregisters the startup `CUnitGuardTaskTypeInfo` reflection
   * lane.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitGuardTaskTypeInfo();
} // namespace moho
