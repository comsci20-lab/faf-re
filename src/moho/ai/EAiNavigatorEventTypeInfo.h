// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class EAiNavigatorEventTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Pre-registers the enum type descriptor for EAiNavigatorEvent.
     */
    EAiNavigatorEventTypeInfo();

    ~EAiNavigatorEventTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAiNavigatorEvent.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width, registers enum values, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers EAiNavigatorEvent enum option names/values.
     */
    void AddEnums();
  };

  /**
   * Preregisters startup construction for the `EAiNavigatorEvent` enum RTTI
   * descriptor and installs exit-time teardown.
   */
  void register_EAiNavigatorEventTypeInfo();
} // namespace moho
