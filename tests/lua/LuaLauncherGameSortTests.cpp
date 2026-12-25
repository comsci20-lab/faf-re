// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The custom games' sorting in data/scfa/modules/lua/ui/launcher/launcher.lua: the tiles and the list show the order
// the list's titles and the Sort by menu pick, a pick of the same column keeps its direction, and the menu's text is in
// the player's language. The checks are appended to the module's source so they reach its local functions.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  using LuaLauncherGameSort = scfa_lua_tests::LuaFixture;

  [[nodiscard]] std::string ReadLuaFile(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  TEST_F(
    LuaLauncherGameSort,
    BothViewsShowTheSortedOrderAndTheMenuKeepsTheDirectionOfTheSameColumn
  )
  {
    LoadLauncherLang();
    state.GetGlobals().SetString("ruSource", ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/lang/ru.lua").c_str());
    Run(R"LUA(
      ruModule = setmetatable({}, { __index = _G })
      local chunk = assert(loadstring(ruSource, 'ru.lua'))
      setfenv(chunk, ruModule)
      chunk()
      function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if string.find(path, '/lang/ru.lua', 1, true) then return ruModule end
          return { Sorted = function(items, key, down)
              local out = {}
              for i, item in ipairs(items) do out[i] = item end
              table.sort(out, function(a, b)
                  if down then return key(a) > key(b) end
                  return key(a) < key(b)
              end)
              return out
          end }
      end
      function LOG() end
    )LUA");
    Run(ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/launcher.lua") + R"LUA(
      local games = { { title = 'b', host = 'z' }, { title = 'a', host = 'y' }, { title = 'c', host = 'x' } }
      -- No column: the launcher's own order, the same table.
      assert(SortedGames(games, { down = false }) == games)
      local byTitle = SortedGames(games, { column = 'Title', down = false })
      assert(byTitle[1].title == 'a' and byTitle[3].title == 'c')
      local byHost = SortedGames(games, { column = 'Host', down = true })
      assert(byHost[1].host == 'z' and byHost[3].host == 'x')

      -- The same column keeps its direction, another starts ascending, the default order clears the direction.
      local column, down = PickedSort({ column = 'Title', down = true }, 'Title')
      assert(column == 'Title' and down == true)
      column, down = PickedSort({ column = 'Title', down = true }, 'Host')
      assert(column == 'Host' and down == false)
      column, down = PickedSort({ down = true }, nil)
      assert(column == nil and down == false, 'the default order kept a direction')

      assert(SortLabel({}) == 'Sort by')
      assert(SortLabel({ column = 'Avg. rating' }) == 'Sort by Avg. rating')
      __language = 'ru'
      assert(SortLabel({}) == 'Сортировка')
      assert(SortLabel({ column = 'Avg. rating' }) == 'Сортировка: Ср. рейтинг', SortLabel({ column = 'Avg. rating' }))
    )LUA");
  }

  TEST_F(
    LuaLauncherGameSort,
    ToolbarUsesTheSpaceBesideTheDetailsAndWrapsBeforeTheFiltersOverlap
  )
  {
    LoadLauncherLang();
    Run(R"LUA(
      function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          return { Scale = function(units) return units end }
      end
      function LOG() end
    )LUA");
    Run(ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/launcher.lua") + R"LUA(
      local function Fixed(value) return function() return value end end
      local view = {
          games = { Left = Fixed(36) }, search = { Right = Fixed(350) },
          listButton = { Left = Fixed(682) }, gridButton = { Right = Fixed(754) },
          sortBy = { Width = Fixed(156) }, sortDirection = { Width = Fixed(34) },
          filterButton = { Width = Fixed(110) },
          filterList = { { Width = Fixed(150) }, { Width = Fixed(180) }, { Width = Fixed(160) } },
      }

      -- Low window, one Filters button. The controls just fit beside the details until a longer label is picked.
      assert(ToolbarRows(view, true) == 1)
      view.sortBy.Width = Fixed(157)
      assert(ToolbarRows(view, true) == 2)

      -- Regular window, three translated checkboxes. First a wide toolbar, then the narrowest 860-unit window
      -- with a margin of 36 on either side: 788 left for the filters and sorting, one pixel less than the last case.
      view.search.Right = Fixed(474)
      view.sortBy.Width = Fixed(206)
      view.listButton.Left = Fixed(1292)
      view.gridButton.Right = Fixed(1364)
      assert(ToolbarRows(view, false) == 1)
      view.listButton.Left = Fixed(752)
      view.gridButton.Right = Fixed(824)
      assert(ToolbarRows(view, false) == 2)
      view.sortBy.Width = Fixed(207)
      assert(ToolbarRows(view, false) == 3)
    )LUA");
  }
} // namespace
