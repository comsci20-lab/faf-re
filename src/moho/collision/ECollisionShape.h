// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum ECollisionShape : int32_t
  {
    COLSHAPE_None = 0x0,
    COLSHAPE_Box = 0x1,
    COLSHAPE_Sphere = 0x2,
  };

  class ECollisionShapeTypeInfo final : public scfa::REnumType
  {
  public:
    ~ECollisionShapeTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

    void AddEnums();
  };

  /**
   * Materializes/preregisters startup RTTI storage for `ECollisionShape`.
   */
  [[nodiscard]] scfa::REnumType* preregister_ECollisionShapeTypeInfo();

  /**
   * Runs `ECollisionShape` type preregistration.
   */
  void register_ECollisionShapeTypeInfo();
} // namespace moho
