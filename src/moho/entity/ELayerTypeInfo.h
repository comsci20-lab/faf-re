// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "moho/entity/Entity.h"

namespace moho
{
  class ELayerTypeInfo final : public scfa::REnumType
  {
  public:
    ~ELayerTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    void AddEnums();
  };

  /**
   * Constructs/preregisters startup-owned RTTI descriptor storage for `ELayer`.
   */
  [[nodiscard]] scfa::REnumType* preregister_ELayerTypeInfo();

  /**
   * Runs `ELayer` typeinfo preregistration.
   */
  void register_ELayerTypeInfo();
} // namespace moho
