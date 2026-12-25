// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class RTypeTypeInfo final : public scfa::RType
  {
  public:
    RTypeTypeInfo();
    ~RTypeTypeInfo() override;
    [[nodiscard]] const char* GetName() const override;
    void Init() override;

    /**
     * Registers `RObject` as `RType`'s reflected base at offset 0.
     */
    static void AddBase_RObject(scfa::RType* typeInfo);
  };

  void register_RTypeTypeInfoStartup();
} // namespace scfa
