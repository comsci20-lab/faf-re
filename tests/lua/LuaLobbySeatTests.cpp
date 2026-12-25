// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// An observer's "become a player" button in the classic lobby (data/scfa/lua/ui/lobby/lobby.lua) lists the open seats;
// the pick goes out as FAF's seat request, and only while that seat is still open.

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
} // namespace
