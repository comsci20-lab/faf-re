// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SBlackListInfoTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `SBlackListInfo`.
     */
    SBlackListInfoTypeInfo();

    /**
     * Releases the reflected `SBlackListInfoTypeInfo` object.
     */
    ~SBlackListInfoTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `SBlackListInfo`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected `SBlackListInfo` size metadata and finalizes the type.
     */
    void Init() override;
  };
} // namespace moho
