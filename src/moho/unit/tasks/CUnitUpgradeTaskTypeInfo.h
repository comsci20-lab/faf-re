// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitUpgradeTask;

  class CUnitUpgradeTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitUpgradeTask` RTTI into the reflection lookup table.
     */
    CUnitUpgradeTaskTypeInfo();

    ~CUnitUpgradeTaskTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the startup-owned `CUnitUpgradeTaskTypeInfo` instance.
   */
  void register_CUnitUpgradeTaskTypeInfo();
} // namespace moho
