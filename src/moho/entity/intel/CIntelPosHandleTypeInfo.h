// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CIntelPosHandleTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs `CIntelPosHandle` type-info storage and preregisters its RTTI mapping.
     */
    CIntelPosHandleTypeInfo();

    /**
     * Scalar deleting destructor thunk for CIntelPosHandleTypeInfo.
     */
    ~CIntelPosHandleTypeInfo() override;

    /**
     * Returns the reflection type label for CIntelPosHandle.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CIntelPosHandle size metadata and finalizes the reflected type.
     */
    void Init() override;
  };

  /**
   * Builds the startup `CIntelPosHandleTypeInfo` object.
   */
  void register_CIntelPosHandleTypeInfo();
} // namespace moho
