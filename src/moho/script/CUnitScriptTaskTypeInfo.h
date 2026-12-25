// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CUnitScriptTaskTypeInfo : public scfa::RType
  {
  public:
    ~CUnitScriptTaskTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Registers `CCommandTask` as the primary base at offset 0.
     */
    static void AddBase_CCommandTask(scfa::RType* typeInfo);

    /**
     * Registers the `CScriptObject` sub-object base.
     */
    static void AddBase_CScriptObject(scfa::RType* typeInfo);

    /**
     * Registers the `Listener<ECommandEvent>` sub-object base.
     */
    static void AddBase_Listener_ECommandEvent(scfa::RType* typeInfo);

    void Init() override;
  };

  /**
   * Constructs/preregisters the static CUnitScriptTask type descriptor.
   */
  [[nodiscard]] scfa::RType* register_CUnitScriptTaskTypeInfo();

  /**
   * Registers CUnitScriptTask typeinfo at startup.
   */
  void register_CUnitScriptTaskTypeInfoStartup();
} // namespace moho
