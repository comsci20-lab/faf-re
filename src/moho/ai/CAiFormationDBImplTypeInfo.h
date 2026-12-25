// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiFormationDBImplTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiFormationDBImpl` RTTI so lookup resolves to this type
     * helper.
     */
    CAiFormationDBImplTypeInfo();

    ~CAiFormationDBImplTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

    /**
     * Registers `IAiFormationDB` as this type's reflected base at offset 0.
     */
    static void AddBase_IAiFormationDB(scfa::RType* typeInfo);

  private:
    /**
     * Wires `newRef/ctorRef/delete/dtr` callback lanes for
     * `CAiFormationDBImpl` reflection ownership.
     */
    static scfa::RType* InitializeAllocationCallbacks(scfa::RType* typeInfo);

    /**
     * Allocates a reflected `CAiFormationDBImpl`, clears its owned AI-sim lane,
     * and returns the object as a typed `scfa::RRef`.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs one `CAiFormationDBImpl` in caller storage, resets
     * its owned sim lane, and returns a typed `scfa::RRef`.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Runs deleting-dtor behavior for one reflected `CAiFormationDBImpl`
     * storage lane.
     */
    static void Delete(void* objectStorage);

    /**
     * Runs in-place teardown for one reflected `CAiFormationDBImpl` storage
     * lane without freeing the backing allocation.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs startup-owned `CAiFormationDBImplTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_CAiFormationDBImplTypeInfo();

} // namespace moho
