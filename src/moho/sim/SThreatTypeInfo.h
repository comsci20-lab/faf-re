// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class SThreatTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `SThreat` reflection metadata at startup.
     */
    SThreatTypeInfo();

    /**
     * Scalar deleting destructor thunk for SThreatTypeInfo.
     */
    ~SThreatTypeInfo() override;

    /**
     * Returns the reflection type label for SThreat.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets SThreat size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };

  /**
   * Constructs the static `SThreatTypeInfo` descriptor in place and returns it;
   * construction preregisters `SThreat` with the reflection registry.
   */
  [[nodiscard]] scfa::RType* preregister_SThreatTypeInfo();
} // namespace moho
