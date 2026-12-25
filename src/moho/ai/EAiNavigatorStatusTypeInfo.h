// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class EAiNavigatorStatusTypeInfo : public scfa::REnumType
  {
  public:
    /**
     * Runs the `scfa::REnumType` base constructor. The class previously declared no constructor at all, so the implicit
     * one built the base and stopped.
     */
    EAiNavigatorStatusTypeInfo();

    ~EAiNavigatorStatusTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAiNavigatorStatus.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width, registers enum values, then finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers EAiNavigatorStatus enum option names/values.
     */
    void AddEnums();
  };

  /**
   * Preregisters startup construction for the `EAiNavigatorStatus` enum RTTI
   * descriptor and installs exit-time teardown.
   */
  void register_EAiNavigatorStatusTypeInfo();
} // namespace moho
