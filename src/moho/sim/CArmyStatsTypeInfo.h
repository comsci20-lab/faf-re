// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CArmyStatsTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes RTTI base lanes and preregisters `CArmyStats` type metadata.
     */
    CArmyStatsTypeInfo();

    /**
     * Scalar deleting destructor thunk for CArmyStatsTypeInfo.
     */
    ~CArmyStatsTypeInfo() override;

    /**
     * Returns the reflection type label for CArmyStats.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CArmyStats size metadata, adds Stats<CArmyStatItem> as reflection
     * base, and finalizes type setup.
     */
    void Init() override;

  private:
    /**
     * Registers Stats<CArmyStatItem> as reflection base for CArmyStats.
     */
    static void AddBase_StatsCArmyStatItem(scfa::RType* typeInfo);
  };
} // namespace moho
