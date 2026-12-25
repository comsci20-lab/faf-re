// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CRandomStreamTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters the reflection descriptor for `CRandomStream`.
     */
    CRandomStreamTypeInfo();

    ~CRandomStreamTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected CRandomStream size metadata and installs object lifecycle callbacks.
     */
    void Init() override;
  };
} // namespace moho
