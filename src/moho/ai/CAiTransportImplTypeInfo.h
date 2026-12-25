// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiTransportImplTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiTransportImpl` RTTI so lookup resolves to this type
     * helper.
     */
    CAiTransportImplTypeInfo();

    ~CAiTransportImplTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `CAiTransportImpl` type-info object and installs process-exit
   * cleanup.
   */
  void register_CAiTransportImplTypeInfo();
} // namespace moho
