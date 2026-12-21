// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The classic lobby's row order (data/scfa/lua/ui/lobby/lobby.lua): humans by rating, then AI, then open seats, then
// hidden rows. Hosts may also move occupied seats after roster or rating changes.

#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  class LuaLobbyRating : public scfa_lua_tests::LuaLobbyHookFixture
  {
    const char* BeforeHook() const override
    {
      return "function SetSlotInfo(slot, player) GUI.slots[slot].ratingText:SetText(player.PL) end";
    }
  };

  TEST_F(
    LuaLobbyRating,
    BothViewsShowWholePointTrueSkillWithoutChangingTheSlotRating
  )
  {
    Run(R"(
      GUI.slots = { { ratingText = { SetText = function(self, text) self.text = text end } } }
      player = { Human = true, PL = 1400, MEAN = 1625, DEV = 70.5 }
      SetSlotInfo(1, player)
    )");
    EXPECT_EQ(Str("return GUI.slots[1].ratingText.text"), "1414");
    EXPECT_EQ(Num("return ScfaLobbyApi.DisplayRating(player)"), 1414);
    EXPECT_EQ(Num("return player.PL"), 1400);
    EXPECT_EQ(Num("return ScfaLobbyApi.DisplayRating({Human=true, MEAN=1500, DEV=500})"), 0);
    EXPECT_EQ(Num("return ScfaLobbyApi.DisplayRating({Human=true, MEAN=1461, DEV=500})"), -39);
    EXPECT_EQ(Num("return ScfaLobbyApi.DisplayRating({Human=true, PL='1200', MEAN=1600})"), 1200);
    EXPECT_TRUE(Bool("return ScfaLobbyApi.DisplayRating({Human=false, PL=1000}) == nil"));
    EXPECT_TRUE(Bool("return ScfaLobbyApi.DisplayRating({Human=true}) == nil"));
  }

  // Three rows 20 high under column labels ending at 100, laid out by a Below that rounds as FAF's AnchorToBottom does
  // (Top = floor(parent.Bottom + padding * scale)) at a UI scale of 1.5.
  constexpr const char* kRows = R"(
    LayoutHelpers = { Below = function(control, parent, padding)
      control.parent = parent
      control.Top = function()
        if padding then return math.floor(parent.Bottom() + padding * 1.5) end
        return parent.Bottom()
      end
    end }
    GUI.labelGroup = { Bottom = function() return 100 end }
    local function Row()
      local row = {}
      row.Bottom = function() return row.Top() + 20 end
      function row:IsHidden() return false end
      return row
    end
    GUI.slots = { Row(), Row(), Row() }
  )";

  TEST_F(
    LuaLobbyRating,
    HumansGoByRatingThenAiThenOpenSeatsAndHiddenRowsLast
  )
  {
    Run(R"(
      local players = {
        { Human = true, PL = 800 }, { Human = false }, nil, { Human = true, PL = 1500 },
        { Human = true }, { Human = true, PL = '800' }, { Human = true, PL = 2000 },
      }
      local slots = ScfaRatingOrder(players, { [7] = true }, 7)
      for i, slot in slots do slots[i] = tostring(slot) end
      order = table.concat(slots, ',')
    )");
    EXPECT_EQ(Str("return order"), "4,1,6,5,2,3,7");
  }

  TEST_F(
    LuaLobbyRating,
    ARatingThatIsNotANumberCountsAsUnrated
  )
  {
    Run(R"(
      local nan = 0 / 0
      local players = { { Human = true, PL = nan }, { Human = true, PL = 1000 }, { Human = true, PL = 'x' },
        { Human = true, PL = nan }, { Human = true, PL = 1200 } }
      local slots = ScfaRatingOrder(players, {}, 5)
      for i, slot in slots do slots[i] = tostring(slot) end
      order = table.concat(slots, ',')
    )");
    EXPECT_EQ(Str("return order"), "5,2,1,3,4");
  }

  TEST_F(
    LuaLobbyRating,
    AnUpdateMovesTheRowsAndLeavesEverySeatAsItWas
  )
  {
    Run(kRows);
    Run(R"(
      gameInfo.PlayerOptions[1] = { Human = true, PL = 900, OwnerID = '10' }
      gameInfo.PlayerOptions[3] = { Human = true, PL = 1200, OwnerID = '30' }
      UpdateGame()
    )");
    EXPECT_EQ(Num("return GUI.slots[3].Top()"), 100.0);
    EXPECT_EQ(Num("return GUI.slots[1].Top()"), 124.0);
    EXPECT_EQ(Num("return GUI.slots[2].Top()"), 148.0);
    EXPECT_EQ(Str("return gameInfo.PlayerOptions[1].OwnerID .. gameInfo.PlayerOptions[3].OwnerID"), "1030");
    EXPECT_TRUE(Bool("return gameInfo.PlayerOptions[2] == nil"));
  }

  TEST_F(
    LuaLobbyRating,
    ASlotRedrawSortsOnceOnTheNextFrameAndNotOnAClosedScreen
  )
  {
    Run(kRows);
    Run(R"(
      gameInfo.PlayerOptions[2] = { Human = true, PL = 1500 }
      refreshObserverList()
      refreshObserverList()
    )");
    EXPECT_EQ(Num("return ThreadCount()"), 1.0);
    EXPECT_TRUE(Bool("return GUI.slots[2].parent == nil"));
    Run("RunThreads()");
    EXPECT_TRUE(Bool("return GUI.slots[2].parent == GUI.labelGroup and GUI.slots[1].parent == GUI.slots[2]"));
    EXPECT_TRUE(Bool("return not GUI.ratingSortQueued"));

    // The lobby screen is gone before the frame passes: nothing is moved on it.
    Run(R"(
      gameInfo.PlayerOptions[3] = { Human = true, PL = 2000 }
      refreshObserverList()
      oldSlots = GUI.slots
      GUI = { uiCreated = true }
      RunThreads()
    )");
    EXPECT_EQ(Num("return ThreadCount()"), 0.0);
    EXPECT_TRUE(Bool("return oldSlots[3].parent == oldSlots[1]"));
  }

  TEST_F(
    LuaLobbyRating,
    TheClassicListWaitsForThePointerAndTheComboThenSortsWithoutAnotherUpdate
  )
  {
    Run(kRows);
    Run(R"(
      local name = { HandleEvent = function() return true end }
      name._dropdown = { IsHidden = function() return not name.open end }
      GUI.slots[1].name = name
      gameInfo.PlayerOptions[1] = { Human = true, PL = 900 }
      UpdateGame()
      assert(name:HandleEvent({ Type = 'MouseEnter', MouseX = 150 }))
      name:HandleEvent({ Type = 'MouseExit' }) -- a start marker, not the actual pointer
      gameInfo.PlayerOptions[2] = { Human = true, PL = 1200 }
      UpdateGame()
      refreshObserverList()
      RunThreads()
      assert(GUI.slots[1].Top() == 100 and ThreadCount() == 1)
      name.open = true
      name:HandleEvent({ Type = 'MouseExit', MouseX = 700 })
      RunThreads()
      assert(GUI.slots[1].Top() == 100)
      name.open = false
      RunThreads()
    )");
    EXPECT_EQ(Num("return GUI.slots[2].Top()"), 100.0);
    EXPECT_EQ(Num("return ThreadCount()"), 0.0);
  }

  TEST_F(
    LuaLobbyRating,
    TheHostWaitsForTheNewRoomToReleaseThePointerBeforeSwappingSeats
  )
  {
    Run(kRows);
    Run(R"(
      numOpenSlots = 3
      gameInfo.firstUpdateAvailableSlotsDone = true
      gameInfo.PlayerOptions[1] = { Human = true, OwnerID = 1, PL = 900 }
      gameInfo.PlayerOptions[2] = { Human = true, OwnerID = 2, PL = 1200 }
      lobbyComm = { IsHost = function() return true end }
      HostUtils = { SwapPlayers = function(source, target) swapped = source == 2 and target == 1 end }
      GUI.holdRatingOrder = function() return true end
      refreshObserverList()
      RunThreads()
      assert(not swapped and ThreadCount() == 1)
      GUI.holdRatingOrder = function() return false end
      RunThreads()
      assert(swapped and ThreadCount() == 0)
    )");
  }

  TEST_F(
    LuaLobbyRating,
    AFailingSortLeavesTheLobbyUpdateWorking
  )
  {
    Run(R"(
      warnings = {}
      WARN = function(text) table.insert(warnings, text) end
      GUI.labelGroup = {}
      GUI.slots = { {} }
      UpdateGame()
      UpdateGame()
    )");
    EXPECT_EQ(Num("return table.getn(warnings)"), 1.0);
  }
} // namespace
