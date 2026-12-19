// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiPersonalityTypeInfo : public scfa::RType
  {
  public:
    ~CAiPersonalityTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs/preregisters CAiPersonality RTTI storage.
   */
  void register_CAiPersonalityTypeInfo();
} // namespace moho
