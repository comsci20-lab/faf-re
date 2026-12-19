// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class EAiPathNavigatorStateTypeInfo : public scfa::REnumType
  {
  public:
    ~EAiPathNavigatorStateTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAiPathNavigatorState.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width and finalizes metadata.
     */
    void Init() override;
  };

  /**
   * Constructs and preregisters `EAiPathNavigatorState` type-info.
   */
  void register_EAiPathNavigatorStateTypeInfo();
} // namespace moho
