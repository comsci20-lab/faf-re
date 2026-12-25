// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "lua/LuaObject.h"
#include "server/RoomSignaller.h"

// Added in our engine implementation, dedicated server: what the launch of a game a player hosts is made of: the map
// its host picked in the lobby (`--host-maps`) and the players who are in.

namespace scfa::server
{
  /** The name a scenario gives its map, without its `<LOC id>`; `otherwise` when it gives none. */
  [[nodiscard]] std::string ScenarioName(const LuaPlus::LuaObject& scenario, const std::string& otherwise);

  /**
   * The map whose scenario file is `scenario`, which the lobby's host picked; see `CheckMap`. One that came into
   * `mapsFolder`, the folder of the host's maps, since this server started is mounted. `news`: lines for the console.
   */
  [[nodiscard]] SMapFacts ReadMapFacts(
    const std::string& scenario,
    const std::filesystem::path& mapsFolder,
    LuaPlus::LuaState* state,
    std::vector<std::string>& news
  );

  /**
   * A player-hosted game is played by the players who are in, with no army for a seat left empty. `config`'s
   * `PlayerOptions` become the host's slots (`hostLaunch`; the match's own without it) for the humans in `playing` and
   * every AI; the match's other humans are listed first among the observers, so each player keeps their place in the
   * order the launch numbers clients by and the server's own observer entry stays last. `firstSlots`: whoever is in
   * the match's own slots takes the first ones, in that order, for a map that may have fewer.
   */
  void SeatThePlayers(
    LuaPlus::LuaState* state,
    LuaPlus::LuaObject& config,
    const LuaPlus::LuaObject* hostLaunch,
    const std::set<std::int32_t>& playing,
    bool firstSlots
  );
} // namespace scfa::server
