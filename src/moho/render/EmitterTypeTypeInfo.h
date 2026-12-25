// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/render/EmitterType.h"

namespace moho
{
  class EmitterTypeTypeInfo : public scfa::REnumType
  {
  public:
    ~EmitterTypeTypeInfo() override;

    /**
     * Returns the reflection type name literal for EmitterType.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width and finalizes metadata.
     */
    void Init() override;
  };

  /**
   * Constructs/preregisters startup RTTI metadata for `moho::EmitterType`.
   */
  scfa::RType* register_EmitterTypeTypeInfo_00();

  /**
   * Registers `EmitterType` RTTI bootstrap and installs process-exit cleanup.
   */
  void register_EmitterTypeTypeInfo();
} // namespace moho
