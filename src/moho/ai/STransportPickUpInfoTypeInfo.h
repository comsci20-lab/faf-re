// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class STransportPickUpInfoTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `STransportPickUpInfo` RTTI so lookup resolves to this
     * type helper.
     */
    STransportPickUpInfoTypeInfo();

    ~STransportPickUpInfoTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `STransportPickUpInfo` type-info and installs process-exit
   * cleanup.
   */
  void register_STransportPickUpInfoTypeInfo();
} // namespace moho
