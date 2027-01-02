// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  /**
   * Who the players in the chat are to this one and what they play (people.lua, chatpage.lua), and who searches in a
   * matchmaker queue (matchpage.lua): what the pages make of the lobby's answers, without their controls.
   */
  class LuaLauncherPeople : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      LoadLauncherLang();
      Run(R"(
        local function Any()
          return setmetatable({}, { __call = Any,
            __index = function(self, key) local value = Any() rawset(self, key, value) return value end })
        end
        theme = Any()
        theme.Colors = { gold = 'gold', accent = 'accent', good = 'good' }
        widgets = { MapTitle = function(map) return map == 'scmp_007' and 'Open Palms' or '' end,
                    PlayerFacts = function(login) return facts and facts[login] or {} end }
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then return theme end
          if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then return widgets end
          return Any()
        end
        now, reads = 10, 0
        function GetSystemTimeSeconds() return now end
        told = { friends = {}, foes = {}, clan = {}, games = {} }
        function FafOnline_Roster() reads = reads + 1 return told end
        function LOG() end
      )");
    }

    void Load(
      const std::string& file
    )
    {
      std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/" + file, std::ios::binary);
      ASSERT_TRUE(in.good()) << file;
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    }
  };

  TEST_F(
    LuaLauncherPeople,
    EachPlayerIsInOneGameAndAnOpenOneComesBeforeOneLeft
  )
  {
    Load("people.lua");
    Run(R"(
      told.games = {
        { uid = '1', title = 'Evening', map = 'scmp_007', host = 'Ann', state = 'open', visibility = 'public',
          logins = { 'Ann', 'Bob' } },
        { uid = '2', title = 'Long one', map = 'x', host = 'Bob', state = 'playing', visibility = 'public',
          playingSeconds = 130, logins = { 'Bob', 'Cid' } },
      }
    )");
    EXPECT_EQ(Str("return GameOf('Ann').state .. ' ' .. GameOf('Ann').game.uid"), "hosting 1");
    EXPECT_EQ(Str("return GameOf('Bob').state .. ' ' .. GameOf('Bob').game.uid"), "lobby 1");
    EXPECT_EQ(Str("return GameOf('Cid').state .. ' ' .. GameOf('Cid').game.uid"), "playing 2");
    EXPECT_TRUE(Bool("return GameOf('Dan') == nil and GameOf(nil) == nil and GameCell('Dan') == nil"));
    EXPECT_EQ(Str("return (GameText('Ann'))"), "Hosting: Evening  -  Open Palms");
    EXPECT_EQ(Str("return (GameText('Bob'))"), "In the lobby of Ann: Evening  -  Open Palms");
    EXPECT_EQ(Str("return (GameText('Cid'))"), "Playing for 2 min: Long one");
    EXPECT_EQ(Str("return GameCell('Ann').map"), "scmp_007");
    EXPECT_EQ(Num("return reads"), 1.0) << "one answer serves everybody for two seconds";
    Run("now = 12.5 told.games = {}");
    EXPECT_TRUE(Bool("return GameOf('Ann') == nil and reads == 2"));
  }

  TEST_F(
    LuaLauncherPeople,
    TheMenuOffersWhatCanBeDoneWithThatPlayer
  )
  {
    Load("people.lua");
    Run(R"(
      launcher = { lastStatus = { login = 'Me', lobby = 'signedin' } }
      function FafChat_Status() return { state = 'joined' } end
      function FafOnline_PartyInvite() return true end
      function FafOnline_LiveReplay() end
      function FafOnline_Social() return { friends = { ['7'] = true }, foes = {} } end
      function CopyToClipboard(text) copied = text end
      facts = { Ann = { id = '7' }, Cid = { id = '8' }, Me = { id = '1' } }
      told.friends = { Ann = true }
      told.games = {
        { uid = '1', title = 'A', map = '', host = 'Ann', state = 'open', visibility = 'friends', logins = { 'Ann' } },
        { uid = '2', title = 'B', map = '', host = 'Cid', state = 'playing', visibility = 'public', playingSeconds = 130,
          logins = { 'Cid' } },
      }
      function Labels(login, profile)
        local labels = {}
        for _, item in MenuItems(launcher, login, profile) do table.insert(labels, item[1]) end
        return table.concat(labels, ', ')
      end
    )");
    EXPECT_EQ(
      Str("return Labels('Ann')"),
      "View profile, Message, Join game, Replays, Remove friend, Add foe, Invite to party, Report, Copy name"
    );
    EXPECT_EQ(
      Str("return Labels('Cid')"),
      "View profile, Message, Watch in 3 min, Replays, Add friend, Add foe, Invite to party, Report, Copy name"
    );
    EXPECT_EQ(Str("return Labels('Me')"), "View profile, Replays, Copy name");
    EXPECT_EQ(Str("return Labels('Zed')"), "View profile, Message, Replays, Copy name") << "nobody the lobby knows";
    // From a profile, which closes before another page shows; its id serves for a player who is offline.
    Run(R"(
      order = ''
      profile = { player = { id = '7' }, Close = function() order = order .. 'closed ' end }
      function launcher:ShowReplaysOf(login) order = order .. 'replays of ' .. login end
      offline = Labels('Zed', profile)
      for _, item in MenuItems(launcher, 'Zed', profile) do
        if item[1] == 'Replays' then item.act() end
      end
    )");
    EXPECT_EQ(Str("return offline"), "Message, Replays, Remove friend, Add foe, Report, Copy name");
    EXPECT_EQ(Str("return order"), "closed replays of Zed");
    Run("launcher.lastStatus.lobby = 'off' launcher.hosted = {}");
    EXPECT_EQ(Str("return Labels('Ann')"), "View profile, Message, Replays, Copy name");
  }

  TEST_F(
    LuaLauncherPeople,
    TheChannelsPlayersStandInGroups
  )
  {
    Load("chatpage.lua");
    Run(R"(
      roster = { friends = { Bob = true, Away = true, Mod = true }, foes = { Eve = true, Mod2 = true },
                 clan = { Cid = true } }
      users = { 'zed', 'Bob', '@Mod', '@Mod2', 'Eve', 'Cid', '+Me', 'Dan' }
      function Rows(closed, filter)
        local out = {}
        for _, row in RosterRows(users, 'Me', roster, closed or {}, filter) do
          table.insert(out, row.group and (row.title .. ' ' .. row.count .. (row.open and '' or ' closed') .. ':') or
            (row.login .. (row.away and '?' or '')))
        end
        return table.concat(out, ' ')
      end
    )");
    EXPECT_EQ(
      Str("return Rows()"),
      "You 1: Me Moderators 1: Mod Friends 2: Bob Away? Your clan 1: Cid Players 2: Dan zed Foes 2: Eve Mod2"
    );
    EXPECT_EQ(
      Str("return Rows({ players = true, foes = true })"),
      "You 1: Me Moderators 1: Mod Friends 2: Bob Away? Your clan 1: Cid Players 2 closed: Foes 2 closed:"
    );
    EXPECT_EQ(
      Str("return Rows({ players = true }, 'D')"), "Moderators 1: Mod Your clan 1: Cid Players 2: Dan zed Foes 1: Mod2"
    );
    // A heading's key is no player's: nobody's name begins with #.
    EXPECT_EQ(Str("return RosterRows(users, 'Me', roster, {}, '')[1].key"), "#you");
  }

  TEST_F(
    LuaLauncherPeople,
    AQueueSaysWhoSearchesByTheirRatings
  )
  {
    Load("matchpage.lua");
    EXPECT_EQ(
      Str("return WhoSearches({ players = 5, ratings = { 1850, 1400, 1400, 700 } })"),
      "4 searches: ~1850, ~1400 x2, ~700"
    );
    EXPECT_EQ(Str("return WhoSearches({ players = 2, ratings = { 900 } })"), "1 search: ~900");
    EXPECT_EQ(
      Str("return WhoSearches({ players = 9, ratings = { 9, 8, 8, 7, 7, 6 } }, 2)"), "6 searches: ~9, ~8 x2, 3 more"
    );
    EXPECT_EQ(Str("return WhoSearches({ players = 0, ratings = {} })"), "Nobody is searching now.");
    EXPECT_EQ(Str("return WhoSearches({ players = 3 })"), "") << "a server that gives no ratings";
  }
} // namespace
