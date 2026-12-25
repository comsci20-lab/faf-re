// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiFormationInstanceTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base lanes and preregisters `CAiFormationInstance`
     * reflection ownership.
     */
    CAiFormationInstanceTypeInfo();

    ~CAiFormationInstanceTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    /**
     * Wires `newRef/ctorRef/delete/dtr` callback lanes for
     * `CAiFormationInstance` reflection ownership.
     */
    static scfa::RType* InitializeAllocationCallbacks(scfa::RType* typeInfo);

    /**
     * Allocates and default-constructs one `CAiFormationInstance`, then returns
     * it as a typed reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CAiFormationInstance` in caller-provided
     * storage and returns it as a typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Invokes slot-0 deleting lane (`deleteFlags=1`) when storage is non-null.
     */
    static void Delete(void* objectStorage);

    /**
     * Invokes slot-0 non-deleting lane (`deleteFlags=0`) for in-place teardown.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs startup-owned `CAiFormationInstanceTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_CAiFormationInstanceTypeInfo();
} // namespace moho
