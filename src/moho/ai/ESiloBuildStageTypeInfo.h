// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/CAiSiloBuildImpl.h"

namespace moho
{
  class ESiloBuildStageTypeInfo : public scfa::REnumType
  {
  public:
    ~ESiloBuildStageTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `ESiloBuildStage` enum type-info.
   */
  void register_ESiloBuildStageTypeInfo();
} // namespace moho
