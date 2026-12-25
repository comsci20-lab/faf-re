// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitFerryTask;

  class CUnitFerryTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CUnitFerryTask` RTTI into the reflection lookup table.
     */
    CUnitFerryTaskTypeInfo();

    ~CUnitFerryTaskTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  void register_CUnitFerryTaskTypeInfo();
} // namespace moho
