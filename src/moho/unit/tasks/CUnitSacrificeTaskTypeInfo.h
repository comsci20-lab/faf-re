// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitSacrificeTask;

  class CUnitSacrificeTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitSacrificeTask` RTTI into the reflection lookup table.
     */
    CUnitSacrificeTaskTypeInfo();

    ~CUnitSacrificeTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitSacrificeTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size (0x4C) and wires base / allocator callbacks.
     */
    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static void __stdcall AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    /**
     * Allocates and initializes one `CUnitSacrificeTask` for reflection use,
     * then returns its typed reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one `CUnitSacrificeTask` in caller-provided storage and
     * returns its typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes a `CUnitSacrificeTask` through its deleting-destructor path.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the non-deleting `CUnitSacrificeTask` destructor body on placement
     * storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitSacrificeTaskTypeInfo();
} // namespace moho
