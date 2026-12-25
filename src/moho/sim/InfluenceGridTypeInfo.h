// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class InfluenceGridTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `InfluenceGrid` reflection metadata at startup.
     */
    InfluenceGridTypeInfo();

    /**
     * Scalar deleting destructor thunk for InfluenceGridTypeInfo.
     */
    ~InfluenceGridTypeInfo() override;

    /**
     * Returns the reflection type label for InfluenceGrid.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets InfluenceGrid size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };

  /**
   * Constructs the static `InfluenceGridTypeInfo` descriptor in place and returns it; construction preregisters
   * `InfluenceGrid` with the reflection registry.
   */
  [[nodiscard]] scfa::RType* preregister_InfluenceGridTypeInfo();
} // namespace moho
