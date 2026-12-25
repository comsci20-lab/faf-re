// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitCallAirStagingPlatform;

  class CUnitCallAirStagingPlatformTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters RTTI metadata for `CUnitCallAirStagingPlatform`.
     */
    CUnitCallAirStagingPlatformTypeInfo();

    ~CUnitCallAirStagingPlatformTypeInfo() override;

    /**
     * Returns the reflected type name literal for
     * `CUnitCallAirStagingPlatform`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size/callbacks and binds `CCommandTask` as base type.
     */
    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner.
   */
  void register_CUnitCallAirStagingPlatformTypeInfo();
} // namespace moho
