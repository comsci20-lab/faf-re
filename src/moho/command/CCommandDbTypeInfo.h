// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CCommandDBTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs/preregisters RTTI ownership for `CCommandDB`.
     */
    CCommandDBTypeInfo();

    ~CCommandDBTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Ensures `CCommandDBTypeInfo` is constructed.
   */
  void register_CCommandDBTypeInfo();
} // namespace moho
