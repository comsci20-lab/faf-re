// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

namespace moho
{
  enum class EAiTargetType : int32_t
  {
    AITARGET_None = 0x0,
    AITARGET_Entity = 0x1,
    AITARGET_Ground = 0x2,
  };
} // namespace moho
