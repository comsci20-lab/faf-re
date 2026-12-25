// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitMobileBuildTask;

  class CUnitMobileBuildTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitMobileBuildTask` RTTI into the reflection lookup table.
     */
    CUnitMobileBuildTaskTypeInfo();

    ~CUnitMobileBuildTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitMobileBuildTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size (0xE8) and wires base / allocator callbacks.
     */
    void Init() override;

    /**
     * Allocates one `CUnitMobileBuildTask` and returns its typed reflection
     * reference.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `CUnitMobileBuildTask` in caller-provided storage and
     * returns its typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitMobileBuildTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the non-deleting `CUnitMobileBuildTask` destructor body on
     * placement storage.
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
   * Constructs the global type-info owner.
   */
  void register_CUnitMobileBuildTaskTypeInfo();
} // namespace moho
