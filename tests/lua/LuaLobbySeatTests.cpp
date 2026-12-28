// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// An observer's "become a player" button in the classic lobby (data/scfa/lua/ui/lobby/lobby.lua) lists the open seats;
// the pick goes out as FAF's seat request, and only while that seat is still open. In scfa-re's own lobby screen
// (data/scfa/modules/lua/ui/room/roomview.lua) a double click on an empty seat's row takes it, and a click on its start
// position on the map.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbySeat : public scfa_lua_tests::LuaLobbyHookFixture
  {
  protected:
    void SetUp() override
    {
      LuaLobbyHookFixture::SetUp();
      Run(R"(
        observer = true
        function IsObserver() return observer end
        gameInfo.firstUpdateAvailableSlotsDone = true
        restoring = false
        lobbyImports['/scfa/modules/lua/ui/lobby/restore.lua'] = { Active = function() return restoring end }
        numOpenSlots = 8
        seats = { 2, 5 }
        lobbyImports['/scfa/modules/lua/ui/room/roomview.lua'] = {
          OpenSeats = function(info, count) return seats end,
          Current = function() return currentView end,
        }
        lobbyImports['/scfa/modules/lua/ui/launcher/widgets.lua'] = {
          Dropdown = function(anchor, items, onPick)
            shown = { anchor = anchor, items = items, pick = onPick }
            return shown
          end,
        }
        requests = {}
        function DoSlotBehavior(slot, key) table.insert(requests, key .. ' ' .. slot) end
        chat = {}
        function AddChatText(text) table.insert(chat, text) end
        stockClicks = 0
        GUI.becomeObserver = { OnClick = function() stockClicks = stockClicks + 1 end }
        CreateUI(8)
      )");
    }
  };

  TEST_F(
    LuaLobbySeat,
    AnObserverPicksAnOpenSeatAndThePickGoesOutAsASeatRequest
  )
  {
    Run(R"(
      GUI.becomeObserver:OnClick()
      labels = {}
      for i, item in shown.items do labels[i] = item[1] end
      shown.pick(shown.items[2])
    )");
    EXPECT_EQ(Str("return table.concat(labels, ',')"), "Slot 2,Slot 5");
    EXPECT_TRUE(Bool("return shown.anchor == GUI.becomeObserver"));
    EXPECT_EQ(Str("return table.concat(requests, ',')"), "occupy 5");
    EXPECT_EQ(Num("return stockClicks"), 0.0);
  }

  TEST_F(
    LuaLobbySeat,
    ASeatTakenWhileTheListWasOpenSendsNoRequest
  )
  {
    Run(R"(
      GUI.becomeObserver:OnClick()
      seats = { 2 }
      shown.pick(shown.items[2])
    )");
    EXPECT_EQ(Num("return table.getn(requests)"), 0.0);
  }

  TEST_F(
    LuaLobbySeat,
    APlayerGetsFafsButtonAndAFullLobbySaysSo
  )
  {
    Run("observer = false GUI.becomeObserver:OnClick()");
    EXPECT_EQ(Num("return stockClicks"), 1.0);
    EXPECT_TRUE(Bool("return shown == nil"));
    Run("observer = true seats = {} GUI.becomeObserver:OnClick()");
    EXPECT_EQ(Str("return chat[1]"), "No open player slots.");
    EXPECT_TRUE(Bool("return shown == nil"));
  }

  TEST_F(
    LuaLobbySeat,
    BeforeTheFirstSlotUpdateAndInARestoredGameFafsRequestGoesOut
  )
  {
    Run("gameInfo.firstUpdateAvailableSlotsDone = nil GUI.becomeObserver:OnClick()");
    EXPECT_EQ(Num("return stockClicks"), 1.0);
    Run("gameInfo.firstUpdateAvailableSlotsDone = true restoring = true GUI.becomeObserver:OnClick()");
    EXPECT_EQ(Num("return stockClicks"), 2.0);
    EXPECT_TRUE(Bool("return shown == nil"));
  }

  TEST_F(
    LuaLobbySeat,
    InTheRoomViewTheListOpensAtItsObserveButtonAndItsTestCanPick
  )
  {
    Run(R"(
      currentView = { classic = false, observe = { name = 'room observe' } }
      GUI.becomeObserver:OnClick()
      GUI.scfaSeatList.Pick(GUI.scfaSeatList.seats[1])
    )");
    EXPECT_TRUE(Bool("return shown.anchor == currentView.observe"));
    EXPECT_TRUE(Bool("return GUI.scfaSeatList.menu == shown"));
    EXPECT_EQ(Str("return table.concat(requests, ',')"), "occupy 2");
  }

  // The room's own row of seat 2 and its map with three start positions, over a lobby where this player has seat 1.
  class LuaRoomSeat : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/../room/roomview.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(
        R"(
        local prop = setmetatable({ Set = function() end }, { __call = function() return 100 end })
        function control()
          return setmetatable({ DisableHitTest = function() end }, { __index = function(_, key)
            return key ~= 'player' and prop or nil
          end })
        end
        function Edge()
          local value
          return setmetatable({ Set = function(_, to) value = to end }, { __call = function() return value() end })
        end
        parts = setmetatable({
          Colors = {}, Scale = function(n) return n end, Touch = function() return touch end,
          HitArea = function(under, handler)
            under.hit = handler
            under.area = { Left = Edge(), Right = Edge(), Top = Edge(), Bottom = Edge(), Depth = prop }
            return under.area
          end,
          Tip = function()
            return { Say = function(_, text) said = text end, Quiet = function() said = nil end }
          end,
          Dropdown = function(_, items, _, opts) menu, menuOpts = items, opts end,
        }, { __index = function() return control end })
        function import() return parts end
        waiting = {}
        function ForkThread(work) table.insert(waiting, work) end
        function WaitSeconds() end
        function IsDestroyed() return false end
      )" +
        source +
        R"(
        info = {
          PlayerOptions = { { Human = true, OwnerID = 'me' } }, ClosedSlots = {}, GameOptions = { TeamSpawn = 'fixed' },
        }
        host, mySlot, asked, fafClicks = false, 1, {}, {}
        room = setmetatable({ api = {
          GameInfo = function() return info end,
          LocalSlot = function() return mySlot end,
          IsHost = function() return host end,
          SlotMenu = function() return menuKeys, menuKeys end,
          SlotAction = function(slot, key, _, meant) table.insert(asked, key .. slot .. tostring(meant)) end,
        } }, LobbyView)
        function LOC(text) return text end
        menuKeys = { 'occupy' }
        row = MakeSlotRow(room, {}, 2, 'wide')
        room.rows = { [2] = row }
        current = room

        markers = {}
        local at = { 50, 70, 300 }
        for index = 1, 3 do
          local slot = index
          local x = at[slot]
          markers[slot] = {
            Left = function() return x end, Right = function() return x + 8 end, Width = function() return 8 end,
            Top = function() return 100 end, Bottom = function() return 110 end, Height = function() return 10 end,
            IsEnabled = function() return not hidden end,
            OnClick = function() table.insert(fafClicks, tostring(slot)) end,
            OnRightClick = function() table.insert(fafClicks, 'right' .. slot) end,
            markerOverlay = { OnRolloverEvent = function(_, state) rollover = state .. slot end },
          }
        end
        picture = 370
        room.preview = { startPositions = markers, Width = function() return picture end }
      )"
      );
      Run(R"(
        function Mouse(control, kind, button)
          return control:hit({ Type = kind, MouseX = 0, Modifiers = { [button or 'Left'] = true } })
        end
        -- What was waited for is over.
        function Later()
          local due = waiting
          waiting = {}
          for _, work in due do work() end
        end
        function Asked() return table.concat(asked, ',') end
        function FafClicks() return table.concat(fafClicks, ',') end
      )");
    }
  };

  TEST_F(
    LuaRoomSeat,
    ADoubleClickOnAnEmptyRowTakesTheSeatAndOpensNoMenu
  )
  {
    Run("Mouse(row, 'ButtonPress')");
    EXPECT_TRUE(Bool("return menu == nil"));
    Run("Mouse(row, 'ButtonDClick') Later()");
    EXPECT_EQ(Str("return Asked()"), "occupy2false");
    EXPECT_TRUE(Bool("return menu == nil and said == nil"));
  }

  TEST_F(
    LuaRoomSeat,
    OneClickOnAnEmptyRowOpensItsMenuAndASlowSecondOneStillTakesTheSeat
  )
  {
    Run("Mouse(row, 'ButtonPress') Later()");
    EXPECT_EQ(Str("return menu[1].key"), "occupy");
    EXPECT_EQ(Str("return Asked()"), "");
    Run("menuOpts.onDoubleClick()"); // the list's own cover gets the second click
    EXPECT_EQ(Str("return Asked()"), "occupy2false");
  }

  TEST_F(
    LuaRoomSeat,
    ARightClickAndAClosedSeatOpenTheMenuAtOnceAndAWaitingOneNeverComesTwice
  )
  {
    Run("Mouse(row, 'ButtonPress') Mouse(row, 'ButtonPress', 'Right')");
    EXPECT_TRUE(Bool("return menu ~= nil and menuOpts.onDoubleClick == nil"));
    Run("menu = nil Later()");
    EXPECT_TRUE(Bool("return menu == nil"));
    Run("info.ClosedSlots[2] = true Mouse(row, 'ButtonPress')");
    EXPECT_TRUE(Bool("return menu ~= nil"));
  }

  TEST_F(
    LuaRoomSeat,
    ASeatTakenBetweenTheClicksIsNotAskedFor
  )
  {
    Run("Mouse(row, 'ButtonPress') info.PlayerOptions[2] = { Human = true } Mouse(row, 'ButtonDClick') Later()");
    EXPECT_EQ(Str("return Asked()"), "");
    EXPECT_TRUE(Bool("return menu == nil"));
  }

  TEST_F(
    LuaRoomSeat,
    AReadyPlayerIsToldWhyTheSeatStaysEmpty
  )
  {
    Run("info.PlayerOptions[1].Ready = true Mouse(row, 'ButtonPress') Mouse(row, 'ButtonDClick')");
    EXPECT_EQ(Str("return Asked()"), "");
    EXPECT_EQ(Str("return said"), "You are ready. Press Not ready first to change your seat.");
    Run("Later()");
    EXPECT_TRUE(Bool("return said == nil")); // it goes by itself
    // FAF leaves a ready guest nothing in the menu: one click says it too.
    Run("menuKeys = {} Mouse(row, 'ButtonPress') waiting[1]()");
    EXPECT_EQ(Str("return said"), "You are ready. Press Not ready first to change your seat.");
    Run("said = nil Mouse(row, 'ButtonPress', 'Right')");
    EXPECT_TRUE(Bool("return said ~= nil and menu == nil"));
  }

  // FAF's own click takes the seat, for a host, a guest and an observer. It would take a second one for the start of a
  // swap of the seat that the first one took.
  TEST_F(
    LuaRoomSeat,
    AClickOnAnEmptyStartPositionIsFafsAndADoubleClickIsOne
  )
  {
    Run("host = true room:WidenMapMarkers() Mouse(markers[2], 'ButtonPress')");
    EXPECT_EQ(Str("return FafClicks()"), "2");
    Run("mySlot, info.PlayerOptions = 2, { [2] = info.PlayerOptions[1] } Mouse(markers[2], 'ButtonDClick')");
    EXPECT_EQ(Str("return FafClicks()"), "2");
    // A guest's second click can come before the host's answer.
    Run("Mouse(markers[3], 'ButtonPress') Mouse(markers[3], 'ButtonDClick')");
    EXPECT_EQ(Str("return FafClicks()"), "2,3");
    // The swap of two players and the host's right click stay FAF's.
    Run("info.PlayerOptions[1] = { Human = true } Mouse(markers[1], 'ButtonPress') Mouse(markers[2], 'ButtonPress')");
    Run("Mouse(markers[3], 'ButtonPress', 'Right') Mouse(markers[3], 'MouseEnter')");
    EXPECT_EQ(Str("return FafClicks()"), "2,3,1,2,right3");
    EXPECT_EQ(Str("return rollover"), "enter3");
    EXPECT_TRUE(Bool("return said == nil"));
  }

  TEST_F(
    LuaRoomSeat,
    AStartPositionThatCannotBeChosenSaysWhy
  )
  {
    Run("room:WidenMapMarkers() info.GameOptions.TeamSpawn = 'random' Mouse(markers[2], 'ButtonPress')");
    EXPECT_EQ(
      Str("return said"),
      "The game picks everyone's start position at launch. You can choose one only with Spawn on Fixed."
    );
    Run("info.PlayerOptions[1].Ready = true Mouse(markers[2], 'ButtonPress')");
    EXPECT_EQ(Str("return said"), "You are ready. Press Not ready first to change your seat.");
    Run("info.ClosedSlots[3] = true Mouse(markers[3], 'ButtonPress')");
    EXPECT_EQ(Str("return said"), "Seat 3 is closed.");
    EXPECT_EQ(Str("return FafClicks()"), "");
    // With teams given out by hand the host's clicks are for those, one after the other.
    Run("said = nil host = true info.GameOptions.AutoTeams = 'manual'");
    Run("Mouse(markers[2], 'ButtonPress') Mouse(markers[2], 'ButtonDClick')");
    EXPECT_EQ(Str("return FafClicks()"), "2,2");
    EXPECT_TRUE(Bool("return said == nil"));
  }

  // Marks 20 apart share the way between them; one that stands alone has all of it, more of it for a finger and on the
  // large picture of a 4K screen.
  TEST_F(
    LuaRoomSeat,
    AStartPositionIsHitAroundItsMarkAndNeverInTheNextOnesPlace
  )
  {
    Run("room:WidenMapMarkers()");
    EXPECT_EQ(Num("return markers[1].area.Right()"), 64.0);
    EXPECT_EQ(Num("return markers[2].area.Left()"), 64.0);
    EXPECT_EQ(Num("return markers[3].area.Right() - markers[3].area.Left()"), 32.0);
    EXPECT_EQ(Num("return markers[3].area.Bottom() - markers[3].area.Top()"), 32.0);
    Run("touch = true room:WidenMapMarkers()");
    EXPECT_EQ(Num("return markers[3].area.Right() - markers[3].area.Left()"), 44.0);
    Run("picture = 1200 room:WidenMapMarkers()");
    EXPECT_EQ(Num("return markers[3].area.Right() - markers[3].area.Left()"), 100.0);
    EXPECT_EQ(Num("return markers[2].area.Left()"), 64.0);
    Run("hidden = true markers[1].area = nil room:WidenMapMarkers()");
    EXPECT_TRUE(Bool("return markers[1].area == nil")); // a map that hides its marks
  }
} // namespace
