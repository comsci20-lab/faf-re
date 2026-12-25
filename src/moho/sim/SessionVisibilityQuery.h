// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/sim/CWldMap.h"

namespace moho
{
  /**
   * Legacy compatibility aliases:
   * - session visibility query interface owner is `CWldMap`.
   * - slot 62 query method is `IWldTerrainRes::GetPlayableMapRect`.
   */
  using SessionVisibilityQuery = IWldTerrainRes;
  using SessionVisibilityQueryRoot = CWldMap;
} // namespace moho
