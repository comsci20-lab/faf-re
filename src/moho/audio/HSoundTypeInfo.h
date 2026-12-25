// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class HSoundTypeInfo : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters `HSound` reflection type metadata.
     */
    HSoundTypeInfo();

    ~HSoundTypeInfo() override;

    /**
     * Returns reflection type-name literal for `HSound`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `HSound` (`sizeof = 0x58`)
     * and registers `CScriptEvent` as base metadata.
     */
    void Init() override;

  private:
    /**
     * Registers `CScriptEvent` as reflection base at subobject offset `0`.
     */
    static void AddBase_CScriptEvent(scfa::RType* typeInfo);
  };

  /**
   * Forces `HSoundTypeInfo` startup construction and installs `atexit` cleanup.
   */
  void register_HSoundTypeInfo();
} // namespace moho
