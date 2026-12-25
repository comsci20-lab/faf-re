// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class ReadArchive;
  struct SerHelperBase;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class EPathTypeTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Runs the `scfa::REnumType` base constructor. Byte-identical shape to
     * `EAiNavigatorStatusTypeInfo::EAiNavigatorStatusTypeInfo`: the class declared no constructor.
     */
    EPathTypeTypeInfo();

    ~EPathTypeTypeInfo() override;

    /**
     * Returns the reflection type name literal for `EPathType`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width and finalizes metadata.
     */
    void Init() override;
  };

  /**
   * Constructs/preregisters startup RTTI descriptor for `EPathType`.
   */
  void register_EPathTypeTypeInfo();
} // namespace moho
