// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CDecalHandleTypeInfo : public scfa::RType
  {
  public:
    /**
     * Initializes the base `scfa::RType` lane, installs the `CDecalHandleTypeInfo` vtable, and pre-registers this type
     * against `typeid(CDecalHandle)` into the scfa pre-RType map.
     */
    CDecalHandleTypeInfo();

    ~CDecalHandleTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets `CDecalHandle` size metadata and hook function pointers for
     * reflection construction/destruction lanes, then finalizes the type.
     */
    void Init() override;

  private:
    /**
     * Registers `CScriptObject` as base metadata at subobject offset `0`.
     */
    static void AddBase_CScriptObject(scfa::RType* typeInfo);
  };

  /**
   * Constructs and pre-registers the CDecalHandle type descriptor.
   */
  void register_CDecalHandleTypeInfo();
} // namespace moho
