// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "remote/wire/OrdinalTable.h"

// Added in our engine implementation, server mode (plan WP7.2): the content tables of the
// wire format, built from the game rules a session loaded. Server and client build them on
// their own from the same game data and mods, and compare `Hash()` in the handshake
// (`SWireHello`).

namespace moho
{
  class RRuleGameRules;
}

namespace scfa::remote
{
  /**
   * Blueprints: every unit, prop and projectile blueprint id (one ordinal space, as an entity of any kind names one).
   * Meshes: every mesh blueprint id.
   */
  [[nodiscard]] wire::SContentTables BuildContentTables(moho::RRuleGameRules& rules);
} // namespace scfa::remote
