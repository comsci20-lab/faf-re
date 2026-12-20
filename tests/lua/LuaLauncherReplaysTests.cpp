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
        ui = { Colors = {}, Scale = function(n) return n end }
        widgets = { MapTitle = function(map) return map == 'scmp_007' and 'Open Palms' or map end }
        function import(path)
            if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then return widgets end
            return ui
        end
        function ui.Group() return Control() end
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
    VaultLinksUseTheSelectedServerAndOnlyAvailableGameIds
  )
  {
    Run("item = { id = '28261612', available = true }");
    EXPECT_EQ(Str("return VaultReplayLink(item, 'main')"), "https://replay.faforever.com/28261612");
    EXPECT_EQ(Str("return VaultReplayLink(item, 'test')"), "https://replay.faforever.xyz/28261612");
    EXPECT_TRUE(Bool("return VaultReplayLink({ id = '1', available = false }) == nil"));
    EXPECT_TRUE(Bool("return VaultReplayLink({ available = true }) == nil"));
    for (const std::string id : {"", "0", "-1", "1.5", "123/456", "1?test"}) {
      EXPECT_TRUE(Bool("return VaultReplayLink({ id = '" + id + "', available = true }) == nil")) << id;
    }
  }

  TEST_F(
    LuaLauncherReplays,
    DetailsFollowSelectionAndMenuKeepsTheClickedReplay
  )
  {
    Run(R"(
      local function Noop() end
      local edge = setmetatable({ Set = Noop }, { __call = function() return 100 end })
      function Control()
        return { Left = edge, Right = edge, Top = edge, Bottom = edge, Width = edge, Height = edge,
                 edit = { SetText = Noop, GetText = function() return '' end }, OnChange = Noop,
                 SetText = Noop, SetLabel = Noop, SetOn = Noop, SetEnabled = Noop, SetMap = Noop, Set = Noop,
                 DisableHitTest = Noop, Refresh = Noop, GetStringAdvance = function() return 1 end }
      end
      setmetatable(ui, { __index = function() return Control end })
      ui.GetFromCurrentProfile = Noop
      function ui.Low() return false end
      function ui.SetVisible(control, visible) control.visible = visible end
      function ui.SetText(control, text) control.text = text end
      function ui.Button(parent, label, click)
        if label == 'Copy' then linkRow, copy = parent, click
        elseif parent == linkRow then open = click end
        return Control()
      end
      function widgets.VirtualList(parent, columns, pick, opts)
        return { pick = pick, menu = opts.onContext, ResetScroll = function(self) self.top = 1 end }
      end
      widgets.MapPicture, widgets.Tabs, widgets.PlayerTag = Noop, Control, Control
      function widgets.Heading() return edge end
      function widgets.ListAndDetails() return Control(), Control() end
      function widgets.ScrollMark(area) teamArea = area return { Update = Noop } end
      function widgets.Dropdown(row, items, callback) command, choose = items[1][1], callback end
      function GetSystemTimeSeconds() return 1 end
      function CopyToClipboard(url) copied = url return true end
      function OpenURL(url) opened = url end
      function LOG() end
      function Replay(id, available)
        return { id = id, available = available, mapName = 'Map', featuredMod = 'faf', reviews = 0, players = {} }
      end
      first, second, missing = Replay('41', true), Replay('42', true), Replay('43', false)
      function FafLibrary_Job() return { state = 'done', items = { first, second, missing } } end
      view = Build({}, Control())
      view.tab, view.searchJob, view.searchPage = 'vault', 1, 1
      view:Poll()
      view.vaultList.pick(first, false)
      view.vaultList.menu(first, {}, {})
      view.vaultList.pick(second, false)
      open()
      copy()
    )");
    EXPECT_TRUE(Bool("return linkRow.visible and view.localList.menu == nil and view.liveList.menu == nil"));
    EXPECT_EQ(Str("return command"), "Copy replay link");
    EXPECT_EQ(Str("return opened"), "https://replay.faforever.com/42");
    EXPECT_EQ(Str("return copied"), "https://replay.faforever.com/42");
    Run("choose() command = nil view.vaultList.pick(missing, false) view.vaultList.menu(missing, {}, {})");
    EXPECT_EQ(Str("return copied"), "https://replay.faforever.com/41");
    EXPECT_TRUE(Bool("return not linkRow.visible and command == nil and view.link == nil"));
    Run(R"(
      for i = 1, 6 do first.players[i] = { name = 'Player' .. i, team = 2 } end
      first.players[1].rated, first.players[1].rating = true, 1563.6319580078
      first.players[2].rated, first.players[2].rating = true, 1273.0889892578
      view.vaultList.pick(first, false)
    )");
    EXPECT_EQ(Str("return view.teamRows[1].value.text"), "avg 1418");
    EXPECT_EQ(Str("return view.teamRows[2].value.text"), "1564");
    EXPECT_EQ(Str("return view.teamRows[3].value.text"), "1273");
    EXPECT_EQ(Str("return view.teamRows[4].value.text"), "");
    Run("teamArea:ScrollTo(10)");
    EXPECT_TRUE(Bool("return table.getn(view.teamRows) == 4 and teamArea.top == 4"));
    Run("view.vaultList.pick(second, false)");
    EXPECT_EQ(Num("return teamArea.top"), 1);
  }

  TEST_F(
    LuaLauncherReplays,
    LiveRowsReuseUnchangedTeamsAndAdvanceTheWatchClock
  )
  {
    Run(
      R"(
      local game = Game('80', 295)
      game.liveDelay = 4.25
      revision, reads, page = '1', 0, {}
      function FafOnline_Games(mode, known)
          assert(mode == 'live')
          if known == revision then return nil, revision end
          reads = reads + 1
          return {game}, revision
      end
      first = LiveRows(page, '', 100)
      assert(LiveRows(page, '', 100.5)[1].delay == 4)
      second = LiveRows(page, '', 102)
      )"
    );
    EXPECT_TRUE(Bool("return first == second and reads == 1 and second[1].elapsed == 297 and second[1].delay == 3"));
    EXPECT_EQ(Num("return LiveRows(page, '', 106)[1].delay"), 0);
    EXPECT_EQ(Num("return table.getn(LiveRows(page, 'absent', 106))"), 0);
    Run("revision = '2'; LiveRows(page, 'absent', 107)");
    EXPECT_EQ(Num("return reads"), 3);
  }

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
