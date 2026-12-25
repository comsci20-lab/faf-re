// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class InfluenceMapEntryTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters InfluenceMapEntry RTTI with the reflection system.
     */
    InfluenceMapEntryTypeInfo();

    /**
     * Scalar deleting destructor thunk for InfluenceMapEntryTypeInfo.
     */
    ~InfluenceMapEntryTypeInfo() override;

    /**
     * Returns the reflection type label for InfluenceMapEntry.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets InfluenceMapEntry size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };
} // namespace moho
