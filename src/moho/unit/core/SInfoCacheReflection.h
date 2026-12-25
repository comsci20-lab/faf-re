// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  struct SerHelperBase;
}

namespace moho
{
  class SInfoCacheTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters RTTI metadata for `SInfoCache`.
     */
    SInfoCacheTypeInfo();

    /**
     * Releases reflected `SInfoCacheTypeInfo` field/base vectors and restores the
     * base `RObject` vtable lane during teardown.
     */
    ~SInfoCacheTypeInfo() override;

    /**
     * Sets reflected size metadata for `SInfoCache` and finalizes the type.
     */
    void Init() override;

    /**
     * Returns the reflection type-name literal for `SInfoCache`.
     */
    [[nodiscard]] const char* GetName() const override;
  };
} // namespace moho
