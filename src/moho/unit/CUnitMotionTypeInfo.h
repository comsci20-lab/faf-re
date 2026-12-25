// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitMotionTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters `CUnitMotion` reflection type metadata.
     */
    CUnitMotionTypeInfo();

    /**
     * Scalar deleting destructor thunk for CUnitMotionTypeInfo.
     */
    ~CUnitMotionTypeInfo() override;

    /**
     * Returns the reflection type label for CUnitMotion.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CUnitMotion size metadata and finalizes reflection type setup.
     */
    void Init() override;
  };

  /**
   * Forces `CUnitMotionTypeInfo` startup construction and installs `atexit`
   * cleanup.
   */
  void register_CUnitMotionTypeInfo();
} // namespace moho
