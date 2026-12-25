// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IAiTransportTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `IAiTransport` RTTI so lookup resolves to this type
     * helper.
     */
    IAiTransportTypeInfo();

    ~IAiTransportTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `IAiTransport` type-info object and installs process-exit
   * cleanup.
   */
  void register_IAiTransportTypeInfo();
} // namespace moho
