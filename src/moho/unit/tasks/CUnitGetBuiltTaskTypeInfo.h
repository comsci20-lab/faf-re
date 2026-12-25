// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitGetBuiltTask;

  class CUnitGetBuiltTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitGetBuiltTask` RTTI into the reflection lookup table.
     */
    CUnitGetBuiltTaskTypeInfo();

    ~CUnitGetBuiltTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitGetBuiltTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size (0x30) and wires base / allocator callbacks.
     */
    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Allocates one `CUnitGetBuiltTask` and returns a reflection reference to
     * the constructed object.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `CUnitGetBuiltTask` in caller-provided storage and
     * returns a reflection reference to it.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes a `CUnitGetBuiltTask` through its deleting-destructor path.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the non-deleting `CUnitGetBuiltTask` destructor body on placement
     * storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitGetBuiltTaskTypeInfo();
} // namespace moho
