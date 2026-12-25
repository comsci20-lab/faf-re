// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * Address evidence:
   * - ESquadClassTypeInfo::AddEnums registers lexical options.
   *
   * Encodes platoon squad-role classification used by AI platoon queries.
   */
  enum class ESquadClass : std::int32_t
  {
    Unassigned = 0,
    Attack = 1,
    Artillery = 2,
    Guard = 3,
    Support = 4,
    Scout = 5,
  };
} // namespace moho
