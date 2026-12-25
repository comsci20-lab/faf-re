// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/unit/EUnitCommandQueueStatus.h"

namespace moho
{
  class EUnitCommandQueueStatusTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Constructs and preregisters the reflected enum descriptor for
     * `EUnitCommandQueueStatus`.
     */
    EUnitCommandQueueStatusTypeInfo();

    ~EUnitCommandQueueStatusTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected enum size metadata and finalizes the descriptor.
     */
    void Init() override;
  };

  /**
   * Ensures the descriptor is constructed and schedules cleanup at process exit.
   */
  void register_EUnitCommandQueueStatusTypeInfo();
} // namespace moho
