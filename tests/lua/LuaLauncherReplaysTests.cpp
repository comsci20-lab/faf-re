// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherReplays : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/replays.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      Run(
        R"(
        function import(path)
            if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then
                return { MapTitle = function(map) return map == 'scmp_007' and 'Open Palms' or map end }
            end
            return { Colors = {} }
        end
        function Game(uid, seconds)
            return { uid = uid, state = 'playing', visibility = 'public', playingSeconds = seconds,
                     title = 'Evening match', map = 'scmp_007', host = 'HostOnly', teams = {
                         { team = '-1', players = { { login = 'Observer' } } },
                         { team = '2', players = { { login = 'Scout', rating = 1400 } } },
                         { team = '3', players = { { login = 'Pilot' } } }
                     } }
        end)"
      );
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
  };

  TEST_F(
    LuaLauncherReplays,
    OnlyPublicRunningGamesWithValidIdsAppearLongestFirst
  )
  {
    Run(
      R"(
      local open, closed, friends, locked = Game('4'), Game('5'), Game('6'), Game('7')
      open.state, closed.state, friends.visibility, locked.password = 'open', 'closed', 'friends', true
      rows = LiveItems({ Game('1'), Game('2', 0), Game('3', 300), open, closed, friends, locked,
                         Game('0'), Game('-2'), Game('1.5'), Game('bad'), Game('') }, '')
      )"
    );
    ASSERT_EQ(Num("return table.getn(rows)"), 3);
    EXPECT_EQ(Str("return rows[1].key .. rows[2].key .. rows[3].key"), "321");
    EXPECT_EQ(Num("return rows[1].elapsed"), 300);
    EXPECT_TRUE(Bool("return rows[3].elapsed == nil"));
  }

  TEST_F(
    LuaLauncherReplays,
    SearchesMapTitleFolderGameHostAndPlayersWithoutObservers
  )
  {
    Run("games = { Game('82', 420) } row = LiveItems(games, '')[1]");
    EXPECT_EQ(Str("return row.map"), "scmp_007");
    EXPECT_EQ(Str("return row.title"), "Evening match");
    EXPECT_EQ(Str("return row.host"), "HostOnly");
    ASSERT_EQ(Num("return table.getn(row.players)"), 2);
    EXPECT_EQ(Str("return row.players[1].name"), "Scout");
    EXPECT_EQ(Num("return row.players[1].rating"), 1400);
    EXPECT_EQ(Num("return tonumber(row.players[1].team)"), 2);
    EXPECT_EQ(Str("return row.teamsText"), "Scout  vs  Pilot");
    for (const std::string filter : {"PALMS", "SCMP_007", "EVENING", "hostonly", "pILot"}) {
      EXPECT_EQ(Num("return table.getn(LiveItems(games, '" + filter + "'))"), 1) << filter;
    }
    EXPECT_EQ(Num("return table.getn(LiveItems(games, 'observer'))"), 0);
  }
} // namespace
