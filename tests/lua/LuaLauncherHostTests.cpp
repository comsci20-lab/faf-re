// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The launcher's Create game dialog and its background battle, without a renderer or a real game server.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherHost : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      LoadLauncherLang();
      Run(R"(
        function noop() end
        LOG, ConExecute, FafOnline_RequestServerGame = noop, noop, noop
        data = {}
        function GetFrontEndData(key) return data[key] end
        function SetFrontEndData(key, value) data[key] = value end
        function SessionIsActive() return session ~= nil end
        function SessionGetScenarioInfo() return { Options = { ScfaMenuBattle = session == 'menu' } } end
        exits, calls = 0, 0
        function ExitGame() exits = exits + 1 end
        function FafOnline_Status() return { serverCount = 1, login = 'Player', loadedMod = 'faf' } end
        function FafOnline_HostServerGame(request)
          calls = calls + 1
          if SessionIsActive() then return false, 'a game is already running' end
          if refusal then return false, refusal end
          hosted = request
          return true
        end

        scenario = '/maps/setons_clutch/setons_clutch_scenario.lua'
        function DiskFindFiles() return { scenario } end
        local edge = { Set = noop }
        local function Control()
          return { Left = edge, Right = edge, Top = edge, Bottom = edge, Width = edge, Height = edge,
                   SetLabel = noop, SetMap = noop, Paint = noop, Quiet = noop, Destroy = noop }
        end
        local theme = { Colors = {}, Low = function() return false end, Scale = function(n) return n end,
          SetVisible = noop, SetColor = noop,
          SetText = noop, Title = Control, Text = Control, Caption = Control, Cell = Control, Panel = Control,
          Tip = Control, Checkbox = Control, Paragraph = function()
            return { Left = edge, Right = edge, Top = edge, SetText = function(self, text) inlineError = text end }
          end }
        function theme.TextField(parent, width, hint)
          local field = Control()
          local text = hint == 'None: anyone signed in can join' and '1234' or ''
          field.edit = { SetText = function(self, value) text = value end, GetText = function() return text end }
          field.Refresh, field.OnChange = noop, noop
          return field
        end
        function theme.Button(parent, name, click) local c = Control() c.onClick = click return c end
        function theme.Choice(parent, name, width, pick) local c = Control() c.onPick = pick return c end
        local widgets = { FrameUnits = function() return 1280, 720 end, MapPicture = noop, LocalScenario = noop,
          Modal = function() return { panel = Control(), Destroy = noop } end,
          Message = function(root, title, text) message = text end }
        function widgets.VirtualList()
          local list = Control()
          function list:SetItems(items) self.items = items end
          function list:Selected() return self.items[1] end
          function list:IndexOf() return 1 end
          list.ScrollSetTop = noop
          return list
        end
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/battle.lua' then return battle end
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then return theme end
          if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then return widgets end
          if path == '/scfa/modules/lua/ui/launcher/gamecards.lua' then
            return { FeaturedMods = {}, ModName = function(mod) return mod end } end
          -- The dialog's fixed parts are built from layout specs: fields through the theme's stand-in, so the join
          -- code still gets its text, and everything else as a plain control.
          if path == '/scfa/modules/lua/ui/core/ui.lua' then return { Build = function(parent, specs)
            local built = {}
            for _, spec in specs do
              if spec.id then
                built[spec.id] = spec[1] == 'field' and theme.TextField(parent, spec.width, spec.hint) or Control()
              end
            end
            return built
          end } end
          if path == '/lua/maui/layouthelpers.lua' then return { AtLeftTopIn = noop, AtRightTopIn = noop,
            AtTopIn = noop, AtRightIn = noop, AtBottomIn = noop } end
          if path == '/lua/user/prefs.lua' then return { GetFromCurrentProfile = noop, SetToCurrentProfile = noop } end
          if path == '/lua/ui/uimain.lua' then return { SetEscapeHandler = noop } end
          if path == '/lua/ui/maputil.lua' then return { LoadScenario = function()
            return { Configurations = { standard = { teams = { { armies = { 1, 2, 3, 4 } } } } } }
          end } end
          return {}
        end
      )");
      std::ifstream battle(SCFA_LAUNCHER_LUA_DIR "/battle.lua", std::ios::binary);
      std::ifstream launcher(SCFA_LAUNCHER_LUA_DIR "/launcher.lua", std::ios::binary);
      ASSERT_TRUE(battle.good() && launcher.good());
      Run(std::string(std::istreambuf_iterator<char>(battle), {}) + R"(
        battle = { Leave = Leave, TakePending = TakePending }
        function StartLoading() loading = true end
      )");
      Run(std::string(std::istreambuf_iterator<char>(launcher), {}) + R"(
        function CreateOnPC()
          current = setmetatable({ page = 'online', Refresh = noop }, Launcher)
          local dialog = OpenHostDialog(current)
          for _, choice in dialog.whereChoices do
            if choice.value == 'own' then choice.onPick(choice) end
          end
          assert(dialog.PickMap('setons_clutch'))
          dialog.SetPlayers(3)
          dialog.createButton.onClick()
        end
        function NewLauncher(fields) return setmetatable(fields, Launcher) end
        function Resume()
          session = nil
          local action = Battle.TakePending()
          if action then setmetatable({ Refresh = noop }, Launcher):ResumeAfterBattle(action) end
        end
      )");
    }
  };

  TEST_F(
    LuaLauncherHost,
    StartingAgainOnAnotherModLeavesTheScreenUntilTheCallerIsDone
  )
  {
    // The dialog or page that asked goes on after it, and repaints controls of the launcher's screen.
    Run(R"(
      threads, quits = {}, 0
      function ForkThread(run) table.insert(threads, run) end
      function ExitApplication() quits = quits + 1 end
      function FafOnline_RestartOn(mod, action) restarted = mod .. ' ' .. action.kind return true end
      root = { Destroy = function(self) self.gone = true end }
      launcher = NewLauncher({ page = 'online', root = root, StopSounds = noop })
      assert(launcher:HostRequest({ map = 'scmp_009', mod = 'coop' }))
      assert(restarted == 'coop host')
    )");
    EXPECT_TRUE(Bool("return root.gone == nil"));
    EXPECT_EQ(Num("return quits"), 0.0);
    Run("for _, run in threads do run() end");
    EXPECT_TRUE(Bool("return root.gone == true"));
    EXPECT_EQ(Num("return quits"), 1.0);
  }

  // On co-op's files a skirmish map has no start positions: after a co-op game was joined, the lobby had two closed
  // slots.
  TEST_F(
    LuaLauncherHost,
    ASkirmishLeavesTheFilesOfCoopFirst
  )
  {
    Run(R"(
      ForkThread = noop
      function FafOnline_Status() return { loadedMod = loaded } end
      function FafOnline_RestartOn(mod, action)
        if refusal then return false, refusal end
        restarts, asked = restarts + 1, action
        return mod == 'faf'
      end
      function On(mod)
        loaded, restarts, opened, page = mod, 0, 0, nil
        launcher = NewLauncher({ page = 'online', StopSounds = noop,
          TutorialPrompt = function(self, go) go() end,
          OpenScreen = function(self, name) assert(name == 'Skirmish') opened = opened + 1 end,
          ShowPage = function(self, name) page = name end })
        return launcher
      end)");
    for (const char* const mod : {"coop", "tutorials"}) {
      Run("On('" + std::string(mod) + "'):Skirmish()");
      EXPECT_EQ(Num("return restarts"), 1.0) << mod;
      EXPECT_EQ(Num("return opened"), 0.0) << mod;
    }
    // The new start goes on with it, on the page it was asked for on, without a sign-in to FAF. A join waits for one.
    Run(R"(
      function GetSystemTimeSeconds() return 10 end
      On('faf')
      launcher.resume, launcher.resumeSince = asked, 0
      launcher:ResumeWithoutLobby())");
    EXPECT_EQ(Num("return opened"), 1.0);
    EXPECT_EQ(Num("return restarts"), 0.0);
    EXPECT_EQ(Str("return page"), "online");
    Run(R"(
      launcher.resume = { kind = 'join' }
      launcher:ResumeWithoutLobby())");
    EXPECT_EQ(Str("return launcher.resume.kind"), "join");
    // Any other featured mod keeps its skirmish, and so does co-op when the game can't start again.
    Run("On('nomads'):Skirmish()");
    EXPECT_EQ(Num("return opened + restarts * 10"), 1.0);
    Run("refusal = 'a match is running' On('coop'):Skirmish()");
    EXPECT_EQ(Num("return opened + restarts * 10"), 1.0);
  }

  TEST_F(
    LuaLauncherHost,
    EndsTheMenuBattleBeforeHostingOnceWithTheChosenSettings
  )
  {
    Run("session = 'menu' CreateOnPC()");
    EXPECT_EQ(Num("return exits"), 1);
    EXPECT_EQ(Num("return calls"), 0);
    Run("Resume() Resume()");
    EXPECT_EQ(Num("return calls"), 1);
    EXPECT_TRUE(Bool(R"(
      return hosted ~= nil and hosted.map == 'setons_clutch' and hosted.scenario == scenario and
             hosted.name == "Player's game" and hosted.seats == 3 and hosted.code == '1234'
    )"));
  }

  TEST_F(
    LuaLauncherHost,
    AlsoWaitsForALoadingBattleAndReportsALaterRefusal
  )
  {
    Run("StartLoading() CreateOnPC()");
    EXPECT_EQ(Num("return exits"), 1);
    EXPECT_EQ(Num("return calls"), 0);
    Run("refusal = 'port in use' Resume()");
    EXPECT_EQ(Num("return calls"), 1);
    EXPECT_EQ(Str("return message"), "Could not start the server: port in use");
  }

  TEST_F(
    LuaLauncherHost,
    HostsImmediatelyWithoutABattle
  )
  {
    Run("CreateOnPC()");
    EXPECT_EQ(Num("return exits"), 0);
    EXPECT_EQ(Num("return calls"), 1);
    EXPECT_TRUE(Bool("return hosted ~= nil and battle.TakePending() == nil"));
  }

  TEST_F(
    LuaLauncherHost,
    NeverEndsAPlayerGameAndKeepsTheRefusalInTheDialog
  )
  {
    Run("session = 'player' CreateOnPC()");
    EXPECT_EQ(Num("return exits"), 0);
    EXPECT_EQ(Str("return inlineError"), "Could not start the server: a game is already running");
    EXPECT_TRUE(Bool("return hosted == nil and battle.TakePending() == nil"));
  }
} // namespace
