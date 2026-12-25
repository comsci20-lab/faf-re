// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitCaptureTask;

  /**
   * Type-info owner for `CUnitCaptureTask`.
   */
  class CUnitCaptureTaskTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected object size/callback lanes, then registers
     * `CCommandTask` and `Listener<ECommandEvent>` bases.
     */
    void Init() override;

    /**
     * Allocates one `CUnitCaptureTask` and returns a typed reflection ref.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `CUnitCaptureTask` in caller-provided storage and returns
     * a typed reflection ref.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitCaptureTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the in-place `CUnitCaptureTask` destructor on placement storage.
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
   * Constructs/preregisters the startup `CUnitCaptureTaskTypeInfo`
   * reflection lane.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitCaptureTaskTypeInfo();
} // namespace moho
