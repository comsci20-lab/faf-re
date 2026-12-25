// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CScriptObjectTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs runtime type info and preregisters reflected `CScriptObject`.
     */
    CScriptObjectTypeInfo();

    /**
     * Scalar deleting destructor thunk for CScriptObjectTypeInfo.
     */
    ~CScriptObjectTypeInfo() override;

    /**
     * Returns the reflection type label for CScriptObject.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets CScriptObject object size metadata, registers RObject as reflection
     * base at offset 0, and finalizes type initialization.
     */
    void Init() override;
  };

  /**
   * Materializes the global CScriptObject reflection type-info singleton at
   * startup.
   */
  void register_CScriptObjectTypeInfo();
} // namespace moho
