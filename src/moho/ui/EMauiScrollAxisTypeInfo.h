// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  enum EMauiScrollAxis : std::int32_t
  {
    MSA_Vert = 0,
    MSA_Horz = 1,
  };

  class EMauiScrollAxisTypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Pre-registers the reflected `EMauiScrollAxis` enum metadata.
     */
    EMauiScrollAxisTypeInfo();

    ~EMauiScrollAxisTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    void AddEnums();
  };
} // namespace moho
