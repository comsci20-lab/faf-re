// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class EAiTransportEventTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Preregisters `EAiTransportEvent` enum metadata with the reflection runtime.
     */
    EAiTransportEventTypeInfo();

    ~EAiTransportEventTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAiTransportEvent.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width, registers enum values, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers EAiTransportEvent enum option names/values.
     */
    void AddEnums();
  };

  /**
   * Registers `EAiTransportEvent` enum type-info.
   */
  void register_EAiTransportEventTypeInfo();
} // namespace moho
