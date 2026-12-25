// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Reflection type descriptor for the AI platoon aggregate `moho::CPlatoon`.
   */
  class CPlatoonTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CPlatoon` RTTI so lookup resolves to this type helper.
     */
    CPlatoonTypeInfo();

    ~CPlatoonTypeInfo() override;

    /**
     * Returns the reflection type name literal for CPlatoon.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes `size_` for CPlatoon, runs base-init, registers the
     * `CScriptObject` reflected base, then finalizes the descriptor.
     */
    void Init() override;

  private:
    /**
     * Resolves (and caches) the `CScriptObject` reflection type, then appends
     * it as a zero-offset reflected base of this descriptor.
     */
    void AddBaseCScriptObject();
  };

  /**
   * Registers the `CPlatoon` type-info object and installs process-exit cleanup.
   */
  void register_CPlatoonTypeInfo();
} // namespace moho
