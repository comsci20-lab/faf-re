// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class RScmResourceTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for
     * `RScmResource`.
     */
    RScmResourceTypeInfo();

    ~RScmResourceTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `RScmResource`
     * (`binary object size = 0x4C`) and finalizes indices.
     */
    void Init() override;
  };

  /**
   * Materializes and startup-registers `RScmResourceTypeInfo`.
   */
  void register_RScmResourceTypeInfo();
} // namespace moho
