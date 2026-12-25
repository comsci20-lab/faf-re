// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IAiAttackerTypeInfo : public scfa::RType
  {
  public:
    ~IAiAttackerTypeInfo() override;

    /**
     * Registers `Broadcaster<EAiAttackerEvent>` as a reflected base of
     * `typeInfo`, at the subobject's offset inside `IAiAttacker`.
     */
    static void AddBase_Broadcaster_EAiAttackerEvent(scfa::RType* typeInfo);

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Registers `IAiAttacker` type-info and installs process-exit cleanup.
   */
  void register_IAiAttackerTypeInfo();
} // namespace moho
