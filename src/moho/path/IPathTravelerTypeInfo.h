// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IPathTravelerTypeInfo : public scfa::RType
  {
  public:
    /**
     * Scalar deleting destructor thunk for IPathTravelerTypeInfo.
     */
    ~IPathTravelerTypeInfo() override;

    /**
     * Returns the reflection type label for IPathTraveler.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets IPathTraveler size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };
} // namespace moho
