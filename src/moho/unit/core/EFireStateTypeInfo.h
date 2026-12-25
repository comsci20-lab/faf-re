// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EFireState : std::int32_t
  {
    FIRESTATE_Mix = -1,
    FIRESTATE_ReturnFire = 0,
    FIRESTATE_HoldFire = 1,
    FIRESTATE_HoldGround = 2,
  };

  class EFireStateTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the enum type descriptor for `EFireState` with the reflection registry.
     */
    EFireStateTypeInfo();

    ~EFireStateTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };

  /**
   * Constructs the static `EFireStateTypeInfo` descriptor in place and returns
   * it; construction preregisters `EFireState` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_EFireStateTypeInfo();
} // namespace moho
