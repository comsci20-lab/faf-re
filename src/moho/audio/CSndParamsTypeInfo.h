// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CSndParamsTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters `CSndParams` reflection type metadata.
     */
    CSndParamsTypeInfo();

    ~CSndParamsTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  void register_CSndParamsTypeInfo();
} // namespace moho
