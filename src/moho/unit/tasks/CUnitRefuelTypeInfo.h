// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitRefuel;

  class CUnitRefuelTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitRefuel` RTTI into the reflection lookup table.
     */
    CUnitRefuelTypeInfo();

    ~CUnitRefuelTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs startup-owned `CUnitRefuelTypeInfo`.
   */
  void register_CUnitRefuelTypeInfo();
} // namespace moho
