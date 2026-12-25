// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class EAiAttackerEventTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Preregisters `EAiAttackerEvent` enum metadata with the reflection runtime.
     */
    EAiAttackerEventTypeInfo();

    ~EAiAttackerEventTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAiAttackerEvent.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width, registers enum values, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers EAiAttackerEvent enum option names/values.
     */
    void AddEnums();
  };

  /**
   * Registers `EAiAttackerEvent` enum type-info.
   */
  void register_EAiAttackerEventTypeInfo();
} // namespace moho
