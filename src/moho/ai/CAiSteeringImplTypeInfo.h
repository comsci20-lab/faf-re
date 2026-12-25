// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiSteeringImplTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiSteeringImpl` RTTI so lookup resolves to this type
     * helper.
     */
    CAiSteeringImplTypeInfo();

    ~CAiSteeringImplTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

    /**
     * Registers `IAiSteering` as a reflected base at offset 0.
     */
    static void AddBase_IAiSteering(scfa::RType* typeInfo);

    /**
     * Registers `CTask` as the second reflected base.
     */
    static void AddBase_CTask(scfa::RType* typeInfo);

    /**
     * Placement-constructs one `CAiSteeringImpl` in caller storage and returns
     * a typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);
  };

  /**
   * Constructs startup-owned `CAiSteeringImplTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_CAiSteeringImplTypeInfo();
} // namespace moho
