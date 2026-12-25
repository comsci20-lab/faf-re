// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IAiNavigatorTypeInfo : public scfa::RType
  {
  public:
    /**
     * Preregisters `IAiNavigator` RTTI so lookup resolves to this type helper.
     */
    IAiNavigatorTypeInfo();

    ~IAiNavigatorTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

    /**
     * Registers the navigator-event broadcaster as a reflected base at its
     * subobject offset, the only non-zero base offset in this family.
     */
    static void AddBase_Broadcaster_EAiNavigatorEvent(scfa::RType* typeInfo);
  };

  /**
   * Constructs startup-owned `IAiNavigatorTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_IAiNavigatorTypeInfo();
} // namespace moho
