// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EVisibilityMode : std::int32_t
  {
    VIZMODE_Never = 1,
    VIZMODE_Always = 2,
    VIZMODE_Intel = 4,
  };

  class EVisibilityModeTypeInfo final : public scfa::REnumType
  {
  public:
    ~EVisibilityModeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    void AddEnums();
  };

  /**
   * Constructs/preregisters startup-owned RTTI descriptor storage for
   * `EVisibilityMode`.
   */
  [[nodiscard]] scfa::REnumType* preregister_EVisibilityModeTypeInfo();

  /**
   * Runs `EVisibilityMode` typeinfo preregistration.
   */
  void register_EVisibilityModeTypeInfo();
} // namespace moho
