// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SAttachPointTypeInfo : public scfa::RType
  {
  public:
    ~SAttachPointTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `SAttachPoint` type-info.
   */
  void register_SAttachPointTypeInfo();
} // namespace moho
