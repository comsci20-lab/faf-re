// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitLoadUnits;

  class CUnitLoadUnitsTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Chains the `scfa::RType` base constructor and preregisters
     * `CUnitLoadUnits` into the reflection lookup table.
     */
    CUnitLoadUnitsTypeInfo();

    ~CUnitLoadUnitsTypeInfo() override;

    /**
     * Returns the reflected type name literal for `CUnitLoadUnits`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected size/callback lanes, registers `CCommandTask` as the base
     * slice, and finalizes initialization.
     */
    void Init() override;

    static void __stdcall AddBase_CCommandTask(scfa::RType* typeInfo);

    static scfa::RRef NewRef();

    static scfa::RRef CtrRef(void* objectStorage);

    static void Delete(void* objectStorage);

    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs the static `CUnitLoadUnitsTypeInfo` descriptor in place and
   * returns it.
   */
  [[nodiscard]] scfa::RType* preregister_CUnitLoadUnitsTypeInfo();
} // namespace moho

namespace scfa
{
  /**
   * Builds one typed reflection reference for `moho::CUnitLoadUnits*`,
   * preserving dynamic-derived ownership and base-offset adjustment.
   */
  scfa::RRef* RRef_CUnitLoadUnits(scfa::RRef* outRef, moho::CUnitLoadUnits* value);
} // namespace scfa
