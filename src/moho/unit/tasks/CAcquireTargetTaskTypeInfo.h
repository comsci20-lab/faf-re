// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAcquireTargetTask;

  class CAcquireTargetTaskTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters RTTI metadata for `CAcquireTargetTask`.
     */
    CAcquireTargetTaskTypeInfo();

    ~CAcquireTargetTaskTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CAcquireTargetTask`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets the reflected size and wires base / allocator callbacks.
     */
    void Init() override;

    static void AddBase_CTask(scfa::RType* typeInfo);

    static void AddBase_ManyToOneListener_EProjectileImpactEvent(scfa::RType* typeInfo);

    static void AddBase_ManyToOneListener_ECollisionBeamEvent(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the global type-info owner and schedules process-exit cleanup.
   */
  void register_CAcquireTargetTaskTypeInfo();
} // namespace moho
