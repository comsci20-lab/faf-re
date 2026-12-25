// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  struct SPhysConstants;

  class SPhysConstantsTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `SPhysConstants`.
     */
    SPhysConstantsTypeInfo();

    /**
     * Releases the reflected `SPhysConstantsTypeInfo` object.
     */
    ~SPhysConstantsTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `SPhysConstants`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected `SPhysConstants` size metadata and finalizes the type.
     */
    void Init() override;

  private:
    /**
     * Allocates and default-initializes a `SPhysConstants` reflection object.
     */
    static scfa::RRef NewRef();

    /**
     * Placement-constructs a `SPhysConstants` reflection object in caller-provided storage.
     */
    static scfa::RRef CtrRef(void* objectPtr);

    /**
     * Invokes deleting-dtor cleanup for `SPhysConstants`.
     */
    static void Delete(void* objectPtr);

    /**
     * Invokes the non-deleting destructor lane for `SPhysConstants`.
     */
    static void Destruct(void* objectPtr);
  };

  /**
   * Forces `SPhysConstantsTypeInfo` construction and schedules exit cleanup.
   */
  void register_SPhysConstantsTypeInfo();
} // namespace moho
