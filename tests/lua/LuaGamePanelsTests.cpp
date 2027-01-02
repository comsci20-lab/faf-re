// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The battle's panels and what meets them: the lines of a closed chat (feedplace.lua), the panels over the chat
// (paneldepth.lua) and the icon a ping flashes (pingflash.lua). Also what a lobby option stands at (optionvalue.lua),
// and the battle behind the launcher, which plays without the player's interface mods (lua/mods.lua).

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  std::string Text(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  class LuaGamePanels : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        function Edge(value)
          return setmetatable({Set = function(self, to) value = to end}, {__call = function() return value end})
        end
        function Panel(left, top, right, bottom, depth)
          return {Left = Edge(left), Top = Edge(top), Right = Edge(right), Bottom = Edge(bottom), Depth = Edge(depth)}
        end
        function IsDestroyed(control) return control.destroyed == true end
        modules = {
          ['/lua/ui/game/unitview.lua'] = {controls = {bg = Panel(0, 800, 300, 1000, 5)}},
          ['/lua/ui/game/orders.lua'] = {controls = {bg = Panel(300, 900, 600, 1000, 5)}},
          ['/lua/ui/game/construction.lua'] = {controls = {constructionGroup = Panel(600, 880, 1500, 1000, 5)}},
          ['/lua/ui/game/borders.lua'] = {controls = {controlClusterGroup = Panel(0, 0, 1, 1, 3),
            statusClusterGroup = Panel(0, 0, 1, 1, 4)}},
          ['/lua/ui/game/minimap.lua'] = {controls = {}},
          ['/lua/ui/game/score.lua'] = {controls = {bg = Panel(0, 0, 1, 1, 120)}},
        }
        function import(path) return modules[path] or error('no module ' .. path) end)");
    }

    void Module(
      const std::string& name
    )
    {
      Run(Text(std::string(SCFA_HOOK_LUA_DIR) + "/../modules/lua/ui/" + name));
    }
  };
} // namespace

TEST_F(
  LuaGamePanels,
  AClosedChatsLinesEndAboveThePanelsUnderThem
)
{
  Module("game/feedplace.lua");
  Run(R"(
    assert(Bottom(Panel(10, 600, 250, 700, 1)) == 700, 'clear of every panel')
    assert(Bottom(Panel(10, 600, 250, 950, 1)) == 800, 'over the unit view')
    assert(Bottom(Panel(310, 600, 590, 950, 1)) == 900, 'over the orders alone')
    assert(Bottom(Panel(310, 600, 900, 950, 1)) == 880, 'over two: the higher one')
    -- a panel reached only once the lines have moved up
    modules['/lua/ui/game/construction.lua'].controls.constructionGroup = Panel(600, 700, 1500, 850, 5)
    assert(Bottom(Panel(10, 600, 900, 950, 1)) == 700, 'moved from one onto the next')
    modules['/lua/ui/game/unitview.lua'].controls.bg.destroyed = true
    modules['/lua/ui/game/orders.lua'].controls.bg = nil
    modules['/lua/ui/game/construction.lua'].controls.constructionGroup = false
    assert(Bottom(Panel(10, 600, 250, 950, 1)) == 950, 'no panels'))");
}

TEST_F(
  LuaGamePanels,
  PanelsAreLiftedOverTheChatOnce
)
{
  Module("game/paneldepth.lua");
  Run(R"(
    LiftAll()
    LiftAll()
    local borders = modules['/lua/ui/game/borders.lua'].controls
    assert(borders.controlClusterGroup.Depth() == 43 and borders.statusClusterGroup.Depth() == 44, 'their order stays')
    assert(modules['/lua/ui/game/unitview.lua'].controls.bg.Depth() == 45)
    assert(modules['/lua/ui/game/score.lua'].controls.bg.Depth() == 120, 'over the chat already')
    borders.controlClusterGroup.Depth:Set(3)
    Lift(borders.controlClusterGroup)
    assert(borders.controlClusterGroup.Depth() == 43, 'a new layout sets it anew'))");
}

TEST_F(
  LuaGamePanels,
  APingsFlashLeavesAFoldedPanelsIconHidden
)
{
  Module("game/pingflash.lua");
  Run(R"(
    function Control(parent)
      return {hidden = false, GetParent = function() return parent end, IsHidden = function(self) return self.hidden end,
        Hide = function(self) self.hidden = true end, Show = function(self) self.hidden = false end}
    end
    board = Control(nil)
    line = Control(board)
    icon = Control(line)
    onWait = function() end
    waits = 0
    function WaitSeconds() waits = waits + 1; onWait() end
    Flash(icon, 3, 0.4)
    assert(not icon.hidden and waits == 6, 'an open panel keeps its icon')
    board.hidden = true
    Flash(icon, 3, 0.4)
    assert(icon.hidden, 'a folded panel has none')
    board.hidden, icon.hidden, waits = false, false, 0
    onWait = function() if waits == 3 then board.hidden = true end end
    Flash(icon, 3, 0.4)
    assert(icon.hidden, 'folded during the flash')
    onWait = function() icon.destroyed = true end
    board.hidden = false
    Flash(icon, 3, 0.4))");
}

TEST_F(
  LuaGamePanels,
  AModsScorePanelGetsTheFlash
)
{
  Module("game/pingflash.lua");
  Run(R"(
    LOG = function() end
    started = {}
    ForkThread = function(f, icon) table.insert(started, icon) end
    DiskGetFileInfo = function(path) return path == '/mods/ssb/modules/score_board.lua' end
    theirs = {GetArmyLine = function(army) return army == 2 and {faction = 'icon'} or nil end,
      DisplayPingOwner = function() error('their own flash') end}
    modules['/mods/ssb/modules/score_board.lua'] = theirs
    Install({{location = '/mods/ssb', name = 'SSB'}, {location = '/mods/other'}, {}})
    theirs.DisplayPingOwner(nil, {Owner = 1})
    theirs.DisplayPingOwner(nil, {Owner = 5})
    theirs.DisplayPingOwner(nil, {Owner = 1, Marker = true})
    assert(table.getn(started) == 1 and started[1] == 'icon')
    Install(nil))");
}

TEST_F(
  LuaGamePanels,
  AnOptionNobodySetStandsAtItsDefault
)
{
  Module("lobby/optionvalue.lua");
  Run(R"(
    local languages = {key = 'Lang', default = 2, values = {{text = 'Deutsch', key = 'de'}, {text = 'English', key = 'us'}}}
    local index, isDefault = Current(languages, {})
    assert(index == 2 and isDefault)
    index, isDefault = Current(languages, {Lang = 'de'})
    assert(index == 1 and not isDefault)
    assert(Current(languages, {Lang = 'xx'}) == nil, 'a value it does not have')
    index, isDefault = Current({key = 'A', default = 'us', values = languages.values}, {})
    assert(index == 2 and isDefault, 'the default as the value itself')
    index, isDefault = Current({key = 'A', values = {'1', '2'}}, {A = 2})
    assert(index == 2 and not isDefault, 'plain values, and a number for a text')
    assert(DefaultIndex({values = {'1'}}) == 1 and DefaultIndex({default = 9, values = {'1'}}) == 1)
    index = Current({key = 'F', default = 1, values = {{key = true}, {key = false}}}, {F = false})
    assert(index == 2, 'false is a value'))");
}

TEST_F(
  LuaGamePanels,
  TheBattleBehindTheLauncherLoadsNoInterfaceMods
)
{
  Run(R"(
    GetUiMods = function() return {'ssb'} end
    GetCampaignMods = function() return {} end
    SetSelectedMods = function() end)");
  Run(Text(std::string(SCFA_HOOK_LUA_DIR) + "/mods.lua"));
  Run(R"(
    assert(GetUiMods()[1] == 'ssb', 'the menus and every other session')
    ScfaWithoutInterfaceMods = true
    assert(table.getn(GetUiMods()) == 0, 'the battle'))");
}

TEST_F(
  LuaGamePanels,
  ABattleWhoseInterfaceFailsEndsAndIsNotTriedAgain
)
{
  Run(R"(
    LOG, WARN, ConExecute = function() end, function() end, function() end
    HasCommandLineArg = function() return false end
    SetVolume, GetVolume = function() end, function() return 1 end
    frontEnd, left = {}, 0
    SetFrontEndData = function(key, value) frontEnd[key] = value end
    GetFrontEndData = function(key) return frontEnd[key] end
    ExitGame = function() left = left + 1 end
    LaunchSinglePlayerSession = function(launch) launched = launch end
    modules['/lua/maui/layouthelpers.lua'] = {}
    modules['/lua/UserMusic.lua'] = {}
    modules['/lua/user/prefs.lua'] = {GetOption = function() end, GetFromCurrentProfile = function() return 'Me' end}
    modules['/lua/ui/maputil.lua'] = {LoadScenario = function() return {} end}
    modules['/lua/ui/lobby/lobbycomm.lua'] = {GetDefaultPlayerOptions = function(name) return {PlayerName = name} end}
    modules['/lua/ui/lobby/ainames.lua'] = {ainames = {}}
    modules['/lua/factions.lua'] = {Factions = {}})");
  Module("launcher/battle.lua");
  Run(R"(
    assert(MayStart() and Start(), 'the launcher starts its battle')
    assert(launched.scfaWithoutInterfaceMods == true and table.getn(launched.scenarioMods) == 0, 'without mods')
    OnGameUIFailed('a fault')
    assert(left == 1, 'the battle ends')
    FrontEnd()
    assert(Phase() == 'idle' and not Expected() and not MayStart(), 'the menus stay without one'))");
}
