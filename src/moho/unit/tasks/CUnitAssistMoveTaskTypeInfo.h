// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitAssistMoveTask;

  class CUnitAssistMoveTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitAssistMoveTask` RTTI into the reflection lookup table.
     */
    CUnitAssistMoveTaskTypeInfo();

    ~CUnitAssistMoveTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitAssistMoveTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size and wires base / allocator callbacks.
     */
    void Init() override;

    /**
     * Registers `CCommandTask` as the reflected base lane.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Allocates one `CUnitAssistMoveTask` and returns typed reflection
     * reference for it.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CUnitAssistMoveTask` in caller-provided
     * storage and returns typed reflection reference for it.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one heap-owned `CUnitAssistMoveTask`.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs in-place destructor for one `CUnitAssistMoveTask` without
     * deallocating storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitAssistMoveTaskTypeInfo();
} // namespace moho
