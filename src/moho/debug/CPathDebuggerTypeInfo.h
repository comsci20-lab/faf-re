// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CPathDebuggerTypeInfo : public scfa::RType
  {
  public:
    ~CPathDebuggerTypeInfo() override;

    /**
     * Returns the reflection type-name literal for `CPathDebugger`.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CPathDebugger`
     * (`sizeof = 0x34`) and registers the `CScriptObject` base.
     */
    void Init() override;

  private:
    /**
     * Registers `CScriptObject` as base metadata at subobject offset `0`.
     */
    static void AddBase_CScriptObject(scfa::RType* typeInfo);
  };
} // namespace moho
