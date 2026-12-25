// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/ai/ECompareType.h"

namespace moho
{
  class ECompareTypeTypeInfo final : public scfa::REnumType
  {
  public:
    ~ECompareTypeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs startup-owned `ECompareTypeTypeInfo` storage and preregisters RTTI.
   */
  [[nodiscard]] scfa::REnumType* preregister_ECompareTypeTypeInfo();

  /**
   * Runs preregistration for `ECompareTypeTypeInfo`.
   */
  void register_ECompareTypeTypeInfoStartup();
} // namespace moho
