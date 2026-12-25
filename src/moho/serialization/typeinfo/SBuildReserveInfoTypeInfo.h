// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "moho/serialization/SBuildReserveInfo.h"

namespace moho
{
  class SBuildReserveInfoTypeInfo final : public scfa::RType
  {
  public:
    ~SBuildReserveInfoTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  /**
   * Constructs startup-owned `SBuildReserveInfoTypeInfo` storage and preregisters RTTI.
   */
  [[nodiscard]] scfa::RType* preregister_SBuildReserveInfoTypeInfo();

  /**
   * Runs preregistration for `SBuildReserveInfoTypeInfo`.
   */
  void register_SBuildReserveInfoTypeInfoStartup();
} // namespace moho
