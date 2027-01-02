// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Added in our engine implementation (issue #480): what the touch scheme Griff shows that the touch layer and the game
// know of (src/moho/ui/GriffShown.h): the numbers each piece had last, which FAF's UI reads each frame of the
// session's UI and draws in FAF's look (griffmap.lua, Griff_Shown).

#include "moho/ui/GriffShown.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <mutex>
#include <utility>
#include <vector>

#include "moho/lua/CScrLuaBinder.h"
#include "moho/ui/UiPlacement.h"

namespace
{
  std::mutex gShownMutex;
  std::array<std::vector<float>, moho::griff::shown::kPieces> gShown;

  /**
   * Where the places begin among a piece's numbers, an x and a y in turn, and how many numbers they are; a stroke's
   * label has one, and its points begin after their count.
   */
  void PlacesToUnits(
    const int piece,
    std::vector<float>& values
  )
  {
    namespace shown = moho::griff::shown;
    const moho::UiPlacement units = moho::UI_InterfacePlacement();
    const auto turn = [&units, &values](const std::size_t from, const std::size_t until) {
      for (std::size_t at = from; at + 1 < (std::min)(until, values.size()); at += 2) {
        const moho::math::Vector2f place = units.ToLayout(values[at], values[at + 1]);
        values[at] = place.x;
        values[at + 1] = place.y;
      }
    };
    switch (piece) {
    case shown::kHandle:
    case shown::kBox:
      turn(0, 4);
      break;
    case shown::kRing:
      turn(0, 2);
      break;
    case shown::kStroke:
      turn(2, 4);
      turn(5, values.size());
      break;
    default:
      break;
    }
  }

  constexpr char kShownHelp[] = "Griff_Shown(piece, values) - what Griff shows of the touch layer's and the game's "
                                "(GriffShown.h): the piece's numbers into "
                                "values; how many";

  int Shown(
    lua_State* const lua
  )
  {
    const int piece = static_cast<int>(lua_tonumber(lua, 1));
    std::vector<float> values;
    if (piece >= 0 && piece < moho::griff::shown::kPieces) {
      const std::lock_guard<std::mutex> lock(gShownMutex);
      values = gShown[static_cast<std::size_t>(piece)];
    }
    PlacesToUnits(piece, values);
    if (lua_istable(lua, 2)) {
      for (std::size_t at = 0; at < values.size(); ++at) {
        lua_pushnumber(lua, values[at]);
        lua_rawseti(lua, 2, static_cast<int>(at) + 1);
      }
    }
    lua_pushnumber(lua, static_cast<lua_Number>(values.size()));
    return 1;
  }

  moho::CScrLuaBinder gShownBinder(moho::SCR_UserLuaInitSet(), "Griff_Shown", &Shown, nullptr, "<global>", kShownHelp);
} // namespace

void moho::griff::shown::Set(
  const Piece piece,
  std::vector<float> values
)
{
  if (piece < 0 || piece >= kPieces) {
    return;
  }
  const std::lock_guard<std::mutex> lock(gShownMutex);
  gShown[static_cast<std::size_t>(piece)] = std::move(values);
}
