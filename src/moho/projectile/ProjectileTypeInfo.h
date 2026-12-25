// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class ProjectileTypeInfo final : public scfa::RType
  {
  public:
    ProjectileTypeInfo();

    ~ProjectileTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    static void AddBase_Entity(scfa::RType* typeInfo);
  };

  /**
   * Constructs the startup `ProjectileTypeInfo` object.
   */
  void register_ProjectileTypeInfo();
} // namespace moho
