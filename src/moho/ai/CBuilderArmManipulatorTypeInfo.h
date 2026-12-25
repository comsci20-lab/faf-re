// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CBuilderArmManipulator;

  /**
   * Type-info owner for `CBuilderArmManipulator`.
   */
  class CBuilderArmManipulatorTypeInfo final : public scfa::RType
  {
  public:
    ~CBuilderArmManipulatorTypeInfo() override;

    /**
     * Returns the reflected type-name literal for `CBuilderArmManipulator`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size/callback lanes, registers reflected
     * `IAniManipulator` base, and finalizes type-info initialization.
     */
    void Init() override;

    /**
     * Allocates one `CBuilderArmManipulator` and returns a typed reflection
     * reference.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CBuilderArmManipulator` in caller storage and
     * returns a typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

  private:
    /**
     * Assigns all lifecycle callback slots (`NewRef`, `CtrRef`, `Delete`,
     * `Destruct`) on one type descriptor.
     */
    static void AssignAllLifecycleCallbacks(CBuilderArmManipulatorTypeInfo& typeInfo);

    /**
     * Assigns constructor-lane callback slots (`NewRef`, `CtrRef`) on one type
     * descriptor.
     */
    static void AssignCtorCallbacks(CBuilderArmManipulatorTypeInfo& typeInfo);

    /**
     * Assigns destructor-lane callback slots (`Delete`, `Destruct`) on one
     * type descriptor.
     */
    static void AssignDtorCallbacks(CBuilderArmManipulatorTypeInfo& typeInfo);

    static void Delete(void* objectStorage);
    static void Destruct(void* objectStorage);
    static void AddBase_IAniManipulator(scfa::RType* typeInfo);
  };

  /**
   * Constructs the startup-owned `CBuilderArmManipulatorTypeInfo` object.
   */
  void register_CBuilderArmManipulatorTypeInfo();
} // namespace moho
