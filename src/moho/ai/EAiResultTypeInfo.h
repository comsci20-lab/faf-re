// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/EAiResult.h"

namespace moho
{
  class EAiResultTypeInfo : public scfa::REnumType
  {
  public:
    ~EAiResultTypeInfo() override;

    /**
     * Returns the reflection type name literal for EAiResult.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Writes enum width and finalizes metadata.
     */
    void Init() override;
  };
} // namespace moho
