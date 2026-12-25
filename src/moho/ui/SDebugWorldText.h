// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/math/Vector3.h"

namespace moho
{
  /**
   * Carries one world-space text label entry submitted to `CDebugCanvas`.
   */
  struct SDebugWorldText
  {
    moho::math::Vector3f position;
    fa::string text;
    std::int32_t style;
    std::uint32_t depth;
  };
} // namespace moho
