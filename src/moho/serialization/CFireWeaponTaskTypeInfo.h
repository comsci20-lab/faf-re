// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CFireWeaponTask;

  /**
   * Forces `CFireWeaponTaskTypeInfo` construction.
   */
  void register_CFireWeaponTaskTypeInfo();

  class CFireWeaponTaskTypeInfo final : public scfa::RType
  {
  public:
    CFireWeaponTaskTypeInfo();

    ~CFireWeaponTaskTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    /**
     * Adds `CTask` as the reflected base type for `CFireWeaponTask`.
     */
    static void __stdcall AddBase_CTask(scfa::RType* typeInfo);

    /**
     * Allocates and default-constructs one reflected `CFireWeaponTask`.
     */
    static scfa::RRef NewRef();

    /**
     * Constructs one reflected `CFireWeaponTask` in caller-provided storage.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Deletes one reflected `CFireWeaponTask` allocation.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs the `CFireWeaponTask` destructor without freeing storage.
     */
    static void Destruct(void* objectStorage);
  };
} // namespace moho
