// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CEconStorageTypeInfo final : public scfa::RType
  {
  public:
    CEconStorageTypeInfo();

    ~CEconStorageTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  void register_CEconStorageTypeInfoStartup();
} // namespace moho
