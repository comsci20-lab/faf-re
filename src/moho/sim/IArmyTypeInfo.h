// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class IArmyTypeInfo : public scfa::RType
  {
  public:
    ~IArmyTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs/preregisters startup-owned RTTI descriptor storage for `IArmy`.
   */
  [[nodiscard]] scfa::RType* preregister_IArmyTypeInfo();

  /**
   * Runs `IArmy` typeinfo preregistration.
   */
  void register_IArmyTypeInfo();
} // namespace moho
