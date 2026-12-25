// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EReconFlags : std::int32_t;

  class EReconFlagsTypeInfo final : public scfa::REnumType
  {
  public:
    EReconFlagsTypeInfo();
    ~EReconFlagsTypeInfo() override;
    [[nodiscard]] const char* GetName() const override;
    void Init() override;

  private:
    static void AddEnums(scfa::REnumType* enumType);
  };

  void register_EReconFlagsTypeInfoStartup();
} // namespace moho
