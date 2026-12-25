// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CIntelCounterHandleTypeInfo : public scfa::RType
  {
  public:
    /**
     * Scalar deleting destructor thunk for CIntelCounterHandleTypeInfo.
     */
    ~CIntelCounterHandleTypeInfo() override;

    /**
     * Returns the reflection type label for CIntelCounterHandle.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CIntelCounterHandle size metadata, registers CIntelPosHandle as
     * reflected base, and finalizes the reflected type.
     */
    void Init() override;

  private:
    /**
     * Adds CIntelPosHandle base metadata to the CIntelCounterHandle type.
     */
    static void AddBase_CIntelPosHandle(scfa::RType* typeInfo);
  };
} // namespace moho
