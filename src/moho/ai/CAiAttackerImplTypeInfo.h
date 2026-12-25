// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiAttackerImplTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters `CAiAttackerImpl` RTTI into the reflection lookup table.
     */
    CAiAttackerImplTypeInfo();

    ~CAiAttackerImplTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    /**
     * Registers `IAiAttacker` as the primary reflected base at offset 0.
     */
    static void AddBase_IAiAttacker(scfa::RType* typeInfo);

    /**
     * Registers the `CScriptObject` sub-object base.
     */
    static void AddBase_CScriptObject(scfa::RType* typeInfo);
  };

  /**
   * Constructs the `CAiAttackerImpl` type-info helper and installs process-exit
   * cleanup.
   */
  void register_CAiAttackerImplTypeInfo();
} // namespace moho
