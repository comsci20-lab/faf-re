// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IEffectManagerTypeInfo : public scfa::RType
  {
  public:
    ~IEffectManagerTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets interface object size metadata and finalizes RTTI registration.
     */
    void Init() override;
  };
} // namespace moho
