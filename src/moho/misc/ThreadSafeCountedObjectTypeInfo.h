// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ThreadSafeCountedObjectTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `ThreadSafeCountedObject`.
     */
    ThreadSafeCountedObjectTypeInfo();

    ~ThreadSafeCountedObjectTypeInfo() override;

    /**
     * Returns reflection type-name literal for `ThreadSafeCountedObject`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected object size metadata and finalizes type registration.
     */
    void Init() override;
  };

  /**
   * Constructs the startup `ThreadSafeCountedObjectTypeInfo` object.
   */
  void register_ThreadSafeCountedObjectTypeInfo();
} // namespace moho
