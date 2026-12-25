// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CSndVarTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters `CSndVar` reflection type metadata.
     */
    CSndVarTypeInfo();

    ~CSndVarTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  void register_CSndVarTypeInfo();
} // namespace moho
