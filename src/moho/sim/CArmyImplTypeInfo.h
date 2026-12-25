// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CArmyImplTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base lanes and preregisters `CArmyImpl` type metadata.
     */
    CArmyImplTypeInfo();

    ~CArmyImplTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `CArmyImpl`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CArmyImpl`
     * (`sizeof = 0x288`) and registers `SimArmy` as a base type.
     */
    void Init() override;

  private:
    /**
     * Assigns reflected construction/destruction callback lanes for `CArmyImpl`.
     */
    static CArmyImplTypeInfo* AssignFactoryCallbacks(CArmyImplTypeInfo* typeInfo);

    /**
     * Allocates and constructs a reflected `CArmyImpl` object reference.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs a reflected `CArmyImpl` object reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Invokes deleting-dtor callback path for reflected `CArmyImpl` storage.
     */
    static void Delete(void* objectStorage);

    /**
     * Invokes non-deleting destructor callback path for reflected `CArmyImpl` storage.
     */
    static void Destruct(void* objectStorage);

    /**
     * Registers `SimArmy` as reflection base for `CArmyImpl`.
     */
    static void AddBase_SimArmy(scfa::RType* typeInfo);
  };
} // namespace moho
