// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RRuleGameRulesTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RRuleGameRules`.
     */
    RRuleGameRulesTypeInfo();

    /**
     * Scalar deleting destructor thunk for RRuleGameRulesTypeInfo.
     */
    ~RRuleGameRulesTypeInfo() override;

    /**
     * Returns the reflection type label for RRuleGameRules.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets RRuleGameRules size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `RRuleGameRulesTypeInfo`.
   */
  void register_RRuleGameRulesTypeInfoStartup();
} // namespace moho
