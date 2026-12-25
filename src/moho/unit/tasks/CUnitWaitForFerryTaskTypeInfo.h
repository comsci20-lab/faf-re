// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitWaitForFerryTask;

  class CUnitWaitForFerryTaskTypeInfo final : public scfa::RType
  {
  public:
    CUnitWaitForFerryTaskTypeInfo();

    ~CUnitWaitForFerryTaskTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    /**
     * Placement-constructs one wait-for-ferry task runtime lane in caller
     * storage and returns typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  void register_CUnitWaitForFerryTaskTypeInfo();
} // namespace moho
