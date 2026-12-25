// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CArmyStatItemTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base lanes and preregisters `CArmyStatItem` type metadata.
     */
    CArmyStatItemTypeInfo();

    /**
     * Scalar deleting destructor thunk for CArmyStatItemTypeInfo.
     */
    ~CArmyStatItemTypeInfo() override;

    /**
     * Returns the reflection type label for CArmyStatItem.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CArmyStatItem size metadata, binds object lifecycle callbacks,
     * adds StatItem as reflection base, and finalizes type setup.
     */
    void Init() override;

  private:
    /**
     * Installs CArmyStatItem allocation/construct/delete/destruct callback
     * slots on one reflected type descriptor.
     */
    static scfa::RType* AssignLifecycleCallbacks(scfa::RType* typeInfo);

    /**
     * Allocates and default-constructs a CArmyStatItem ("Root") and returns
     * it as a reflected object reference.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs a CArmyStatItem ("Root") in caller-provided
     * storage and returns it as a reflected object reference.
     */
    static scfa::RRef CtrRef(void* objectPtr);

    /**
     * Invokes deleting destructor path for CArmyStatItem.
     */
    static void Delete(void* objectPtr);

    /**
     * Invokes non-deleting destructor path for CArmyStatItem.
     */
    static void Destruct(void* objectPtr);

    /**
     * Registers StatItem as reflection base for CArmyStatItem.
     */
    static void AddBase_StatItem(scfa::RType* typeInfo);
  };
} // namespace moho
