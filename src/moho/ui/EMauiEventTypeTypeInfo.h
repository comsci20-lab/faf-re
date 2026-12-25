// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Owns reflected metadata for the `EMauiEventType` enum.
   */
  class EMauiEventTypeTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the reflected `EMauiEventType` enum metadata.
     */
    EMauiEventTypeTypeInfo();

    /**
     * Scalar deleting-destructor lane for MAUI event enum metadata.
     */
    ~EMauiEventTypeTypeInfo() override;

    /**
     * Returns the reflected type label for MAUI event values.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes enum width, installs event labels, and finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers the `MET_` event name/value map in reflected enum metadata.
     */
    void AddEnums();
  };
} // namespace moho
