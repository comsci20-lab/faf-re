// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// scfa-re's lobby screen (data/scfa/modules/lua/ui/room/roomview.lua) without a lobby: which seats Fill with AI fills,
// and the chat's lines.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLobbyRoom : public scfa_lua_tests::LuaFixture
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
        function LOG() end
        -- FAF's WrapText: words on lines as wide as width(line) allows.
        function WrapText(text, width, advance)
          local lines, line = {}, ''
          for word in string.gfind(text, '%S+') do
            local longer = line == '' and word or line .. ' ' .. word
            if line ~= '' and advance(longer) > width(table.getn(lines) + 1) then
              table.insert(lines, line)
              longer = word
            end
            line = longer
          end
          table.insert(lines, line)
          return lines
        end
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then
            return { Colors = {}, Scale = function(n) return n end,
                     SetVisible = function(cell, visible) cell.visible = visible end,
                     SetText = function(cell, text) cell.shown = text end, SetColor = function() end }
          elseif path == '/lua/maui/text.lua' then
            return { WrapText = WrapText }
          end
          return {}
        end
        function Seats(info, count)
          if info.firstUpdateAvailableSlotsDone == nil then
            info.firstUpdateAvailableSlotsDone = true
          end
          local seats = OpenSeats(info, count)
          for i, slot in seats do
            seats[i] = tostring(slot)
          end
          return table.concat(seats, ',')
        end)"
      );
      Run(source);
    }
  };

  TEST_F(
    LuaLobbyRoom,
    FillWithAiTakesEmptySeatsAndLeavesPlayersAndClosedSeats
  )
  {
    EXPECT_EQ(
      Str(
        "return Seats({ PlayerOptions = { [1] = { Human = true }, [3] = { Human = false } }, ClosedSlots = { [4] = "
        "true } }, "
        "6)"
      ),
      "2,5,6"
    );
  }

  TEST_F(
    LuaLobbyRoom,
    AFullOrAllClosedLobbyHasNoSeatToFill
  )
  {
    EXPECT_EQ(Str("return Seats({ PlayerOptions = { { Human = true }, { Human = true } }, ClosedSlots = {} }, 2)"), "");
    EXPECT_EQ(Str("return Seats({ PlayerOptions = {}, ClosedSlots = { true, true } }, 2)"), "");
  }

  TEST_F(
    LuaLobbyRoom,
    AnEmptyLobbyFillsEverySeatUpToItsSlotCount
  )
  {
    EXPECT_EQ(Str("return Seats({ PlayerOptions = {}, ClosedSlots = {} }, 3)"), "1,2,3");
  }

  TEST_F(
    LuaLobbyRoom,
    NoSeatIsOpenBeforeTheMapHasSetTheSeatCount
  )
  {
    EXPECT_EQ(
      Str("return Seats({ PlayerOptions = {}, ClosedSlots = {}, firstUpdateAvailableSlotsDone = false }, 16)"), ""
    );
  }

  // A chat panel with room for three lines of 60 units, where every character is 2 wide. Lines() is what it shows.
  constexpr const char* kChat = R"(
    local Room
    for i = 1, 100 do
      local name, value = debug.getupvalue(Create, i)
      if name == 'LobbyView' then Room = value end
    end
    local function Cell()
      return { Left = { Set = function() end }, GetStringAdvance = function(self, text) return 2 * string.len(text) end }
    end
    rows = { { name = Cell(), text = Cell() }, { name = Cell(), text = Cell() }, { name = Cell(), text = Cell() } }
    room = setmetatable({
      chat = {}, chatRows = rows, chatBack = 0, chatCount = 0, unread = 0, side = 'chat', sides = {},
      chatPanel = { Width = function() return 88 end },
      ChatFit = function() return 3 end,
      ChatRow = function(self, i) return rows[i] end,
    }, Room)
    function Lines()
      local lines = {}
      for i, row in rows do
        lines[i] = (row.name.visible and row.name.shown .. ' ' or '') .. row.text.shown
      end
      return table.concat(lines, '|')
    end
  )";

  TEST_F(
    LuaLobbyRoom,
    AChatMessageLongerThanALineGoesOnInTheNext
  )
  {
    Run(kChat);
    Run("room:AddChat('Ann', 'short')");
    EXPECT_EQ(Str("return Lines()"), "||Ann: short");
    Run("room:AddChat('Bob', 'this one needs more than one line of the panel')");
    EXPECT_EQ(Str("return Lines()"), "Bob: this one needs more|than one line of the|panel");
  }

  TEST_F(
    LuaLobbyRoom,
    AChatScrolledBackStaysWhereItIsWhenAMessageComes
  )
  {
    Run(kChat);
    Run("for i = 1, 9 do room:AddChat(nil, 'line ' .. i) end");
    EXPECT_EQ(Str("return Lines()"), "line 7|line 8|line 9");
    Run("room.chatBack = 2 room:PaintChat()");
    EXPECT_EQ(Str("return Lines()"), "line 5|line 6|line 7");
    Run("room:AddChat(nil, 'line 10')");
    EXPECT_EQ(Str("return Lines()"), "line 5|line 6|line 7");
    Run("room.chatBack = 100 room:PaintChat()");
    EXPECT_EQ(Str("return Lines()"), "line 1|line 2|line 3");
    Run("room.chatBack = 0 room:AddChat(nil, 'line 11')");
    EXPECT_EQ(Str("return Lines()"), "line 9|line 10|line 11");
  }

  TEST_F(
    LuaLobbyRoom,
    ItsTabCountsThePlayersMessagesThatCameWhileAnotherSideWasOpen
  )
  {
    Run(kChat);
    Run("room:AddChat('Ann', 'seen') room.side = 'map' room:AddChat('Ann', 'new') room:AddChat(nil, 'Bob left')");
    EXPECT_EQ(Num("return room.unread"), 1.0);
  }

  // The map's start positions: the one under the mouse lights its slot's row, and FAF's own handler still runs.
  TEST_F(
    LuaLobbyRoom,
    AStartPositionUnderTheMouseLightsItsSlotsRow
  )
  {
    Run(R"(
      local Room
      for i = 1, 100 do
        local name, value = debug.getupvalue(Create, i)
        if name == 'LobbyView' then Room = value end
      end
      painted, fafSaw = {}, {}
      local markers = {}
      for slot = 1, 3 do
        local index = slot
        markers[slot] = { OnRollover = function(self, state) table.insert(fafSaw, index .. state) end }
      end
      room = setmetatable({ preview = { startPositions = markers }, rows = { { slot = 1 }, { slot = 2 }, { slot = 3 } },
        PaintSlot = function(self, row) table.insert(painted, tostring(row.slot)) end }, Room)
      room:LightRowsFromMap()
      function Hover(slot, state)
        markers[slot].OnRollover(markers[slot], state)
        return tostring(room.mapHoverSlot)
      end
    )");
    EXPECT_EQ(Str("return Hover(2, 'enter')"), "2");
    EXPECT_EQ(Str("return Hover(3, 'enter')"), "3"); // straight from one marker onto the next
    EXPECT_EQ(Str("return Hover(2, 'exit')"), "3");  // the first one's late exit leaves the second lit
    EXPECT_EQ(Str("return Hover(3, 'exit')"), "nil");
    EXPECT_EQ(Str("return table.concat(painted, ',')"), "2,2,3,3");
    EXPECT_EQ(Str("return table.concat(fafSaw, ',')"), "2enter,3enter,2exit,3exit");
  }

  TEST_F(
    LuaLobbyRoom,
    PlaceRowsWithoutSlotsDoesNotReadAreaHeight
  )
  {
    Run(R"(
      local Room
      for i = 1, 100 do
        local name, value = debug.getupvalue(Create, i)
        if name == 'LobbyView' then Room = value end
      end
      local function MakeRow()
        local row = {}
        row.Top = { Set = function(self, v) row.topFn = v end }
        return row
      end
      local rows = { MakeRow(), MakeRow(), MakeRow() }
      room = setmetatable({
        rowsArea = {
          Top = function() return 100 end,
          Height = function() error('circular dependency') end,
        },
        rowPitch = 40,
        slotsShown = 2,
        rows = rows,
        api = {},
      }, Room)
      room:PlaceRows()
      function RowState(i)
        return tostring(rows[i].topFn()) .. ':' .. tostring(rows[i].visible)
      end
    )");
    EXPECT_EQ(Str("return RowState(1)"), "100:true");
    EXPECT_EQ(Str("return RowState(2)"), "140:true");
    EXPECT_EQ(Str("return RowState(3)"), "180:false");
  }

  TEST_F(
    LuaLobbyRoom,
    PaintChatUpdatesChatContentTopOnFractionalScroll
  )
  {
    Run(kChat);
    Run(R"(
      local function Cell()
        return { Left = { Set = function() end }, GetStringAdvance = function(self, text) return 2 * string.len(text) end }
      end
      rows[4] = { name = Cell(), text = Cell() }
      room.chatHistory = { Top = function() return 200 end }
      room.chatContent = {
        Top = { Set = function(self, fn) room.contentTopFn = fn end },
        SetShift = function(self, px) self.Top:Set(function() return room.chatHistory.Top() - px end) end
      }
      for i = 1, 9 do room:AddChat(nil, 'line ' .. i) end
      room.chatBack = 1.25
      room:PaintChat()
      function ChatShiftState()
        return tostring(room.chatScrollShift) .. ':' .. tostring(room.contentTopFn()) .. ':' .. Lines()
      end
    )");
    EXPECT_EQ(Str("return ChatShiftState()"), "14:186:line 5|line 6|line 7|line 8");
  }

  TEST_F(
    LuaLobbyRoom,
    PlaceRowsWithRowsContentShiftsContainerWithoutRewritingRowTop
  )
  {
    Run(R"(
      local Room
      for i = 1, 100 do
        local name, value = debug.getupvalue(Create, i)
        if name == 'LobbyView' then Room = value end
      end
      local function MakeRow()
        local row = { topSetCount = 0 }
        row.Top = { Set = function(self, v) row.topSetCount = row.topSetCount + 1 end }
        function row:Height() return 37 end
        return row
      end
      local rows = { MakeRow(), MakeRow(), MakeRow(), MakeRow() }
      local shiftCalls = {}
      local markUpdates = 0
      room = setmetatable({
        api = {}, -- no rating order: every row keeps the place of its slot
        rowsArea = {
          Top = function() return 100 end,
          Height = function() return 70 end,
        },
        rowsContent = {
          SetShift = function(self, px) table.insert(shiftCalls, px) end,
        },
        slots = {
          top = 1.5,
          mark = { Update = function() markUpdates = markUpdates + 1 end },
        },
        rowPitch = 40,
        slotsShown = 2,
        rows = rows,
      }, Room)
      room:PlaceRows()
      function State()
        return tostring(shiftCalls[1]) .. ':' .. tostring(markUpdates) .. ':' ..
          tostring(rows[1].topSetCount) .. ':' ..
          tostring(rows[1].visible) .. ',' .. tostring(rows[2].visible) .. ',' ..
          tostring(rows[3].visible) .. ',' .. tostring(rows[4].visible)
      end
    )");
    EXPECT_EQ(Str("return State()"), "20:1:0:true,true,true,false");
  }

  // The classic lobby's rating order (data/scfa/lua/ui/lobby/lobby.lua), which the room's rows follow on screen, and a
  // room of three slots whose first two hold players with ratings in `players`.
  constexpr const char* kRatedRoom = R"(
    local Room
    for i = 1, 100 do
      local name, value = debug.getupvalue(Create, i)
      if name == 'LobbyView' then Room = value end
    end
    players = { { Human = true, PL = 500 }, { Human = true, PL = 900 } }
    function MakeRoom(fields)
      fields.api = { RatedSlotOrder = function() return ScfaRatingOrder(players, {}, 3) end }
      fields.rowPitch = 20
      fields.rows = {}
      for i = 1, 3 do
        local row = { slot = i }
        row.Top = { Set = function(_, at) row.at = at end }
        function row:Height() return 20 end
        fields.rows[i] = row
      end
      return setmetatable(fields, Room)
    end
    function Slots(rows)
      for i, row in rows do assert(row.slot == i) end
      return true
    end
  )";

  [[nodiscard]] std::string RatingOrderSource()
  {
    const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/../../../../lua/ui/lobby/lobby.lua";
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    const std::string lobby{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    const std::size_t begin = lobby.find("function ScfaRatingOrder");
    const std::size_t end = begin == std::string::npos ? begin : lobby.find("\nend", begin);
    EXPECT_NE(end, std::string::npos) << "ScfaRatingOrder in " << path;
    return end == std::string::npos ? std::string() : lobby.substr(begin, end + 4 - begin);
  }

  TEST_F(
    LuaLobbyRoom,
    RowsFollowTheRatingOrderWithoutMovingAPlayerToAnotherSlot
  )
  {
    Run(RatingOrderSource());
    Run(kRatedRoom);
    Run(R"(
      room = MakeRoom({ rowsArea = { Top = function() return 10 end }, slotsShown = 2 })
      room:PlaceRows()
      assert(room.rows[2].at() == 10 and room.rows[1].at() == 30 and room.rows[3].at() == 50)
      assert(room.rows[2].visible and room.rows[1].visible and not room.rows[3].visible)
      players[1].PL = 1000
      room:PlaceRows()
      assert(room.rows[1].at() == 10 and room.rows[2].at() == 30 and not room.rows[3].visible)
    )");
    EXPECT_TRUE(Bool("return Slots(room.rows)"));
  }

  // A map with more start spots raises the seat count before the next refresh builds rows for it.
  TEST_F(
    LuaLobbyRoom,
    ASeatCountAheadOfTheRowsKeepsTheSlotOrderUntilTheRowsAreBuilt
  )
  {
    Run(RatingOrderSource());
    Run(kRatedRoom);
    Run(R"(
      room = MakeRoom({ rowsArea = { Top = function() return 10 end }, slotsShown = 3 })
      players[5] = { Human = true, PL = 2000 }
      room.api.RatedSlotOrder = function() return ScfaRatingOrder(players, {}, 5) end
      room:PlaceRows()
      assert(room.rows[1].at() == 10 and room.rows[2].at() == 30 and room.rows[3].at() == 50)
    )");
    EXPECT_TRUE(Bool("return Slots(room.rows)"));
  }

  // The room refreshes every 0.3 s; its rows are laid out again only when the rating order changes.
  TEST_F(
    LuaLobbyRoom,
    ARefreshPlacesTheRowsOnlyWhenTheRatingOrderChanges
  )
  {
    Run(RatingOrderSource());
    Run(kRatedRoom);
    Run(R"(
      room = MakeRoom({ rowsArea = { Top = function() return 10 end }, slotsShown = 3, builtSlots = 3 })
      room.api.NumSlots = function() return 3 end
      room.PaintSlot = function() end
      sets = 0
      for _, row in room.rows do
        local set = row.Top.Set
        row.Top.Set = function(self, at) sets = sets + 1 set(self, at) end
      end
      room:RefreshRows()
      assert(sets == 3 and room.rows[2].at() == 10)
      room:RefreshRows()
      room:RefreshRows()
      assert(sets == 3)
      players[1].PL = 1000
      room:RefreshRows()
      assert(sets == 6 and room.rows[1].at() == 10)
    )");
  }

  TEST_F(
    LuaLobbyRoom,
    AJoinKeepsTheHoveredRowInPlaceUntilThePointerLeavesAndItsMenuCloses
  )
  {
    Run(RatingOrderSource());
    Run(kRatedRoom);
    Run(R"(
      function IsDestroyed(menu) return menu.closed end
      room = MakeRoom({ rowsArea = { Top = function() return 10 end }, slotsShown = 3, builtSlots = 3 })
      room.api.NumSlots = function() return 3 end
      room.PaintSlot = function(_, row) row.player = players[row.slot] end
      room:RefreshRows()
      local target = room.rows[2]
      assert(target.at() == 10)
      target.over = true
      players[3] = { Human = true, PL = 1500 }
      room:RefreshRows()
      assert(target.at() == 10 and target.player == players[2])
      assert(room.rows[3].player == players[3])
      target.over = false
      room:RefreshRows()
      assert(room.rows[3].at() == 10 and target.at() == 30)

      target.overPart = 'team'
      players[2].PL = 2000
      room:PlaceRows() -- scrolling also places rows
      assert(target.at() == 30)
      room.slotMenu = {}
      target.overPart = nil
      room:RefreshRows()
      assert(target.at() == 30)
      room.slotMenu.closed = true
      room:RefreshRows()
      assert(target.at() == 10)
    )");
    EXPECT_TRUE(Bool("return Slots(room.rows)"));
  }

  TEST_F(
    LuaLobbyRoom,
    AScrolledRoomMovesOnlyTheRowsARatingChangeReorders
  )
  {
    Run(RatingOrderSource());
    Run(kRatedRoom);
    Run(R"(
      shift = nil
      room = MakeRoom({ rowsArea = { Top = function() return 10 end, Height = function() return 40 end },
                        rowsContent = { Top = function() return 100 end,
                                        SetShift = function(_, px) shift = px end },
                        slots = { top = 1, mark = { Update = function() end } } })
      room:PlaceRows()
      -- The higher rating first: slot 2's row on top, slot 1's below it, slot 3's left where its slot put it.
      assert(room.rows[2].at() == 100 and room.rows[1].at() == 120 and room.rows[3].at == nil)
      assert(room.rows[2].visible and room.rows[1].visible and not room.rows[3].visible)
      players[1].PL = 1000
      room.slots.top = 2
      room:PlaceRows()
      assert(shift == 20 and room.rows[1].at() == 100 and room.rows[2].at() == 120)
      assert(not room.rows[1].visible and room.rows[2].visible and room.rows[3].visible)
    )");
    EXPECT_TRUE(Bool("return Slots(room.rows)"));
  }

  // A skirmish's maps on a tablet (780 units high, the panel 173): the filters took the whole panel, and the list under
  // them had no row.
  TEST_F(
    LuaLobbyRoom,
    ALowMapsPanelHasItsListBesideTheFilters
  )
  {
    Run(kRatedRoom);
    Run(R"(
      -- A control's edges as values that are worked out when they are read, as FA's lazy variables are.
      local function Var(value)
        return setmetatable({ Set = function(self, to) value = to end },
          { __call = function() return type(value) == 'function' and value() or value end })
      end
      local function Control(width, height)
        local control = { Left = Var(0), Top = Var(0), Width = Var(width or 0), Height = Var(height or 0) }
        control.Right = Var(function() return control.Left() + control.Width() end)
        control.Bottom = Var(function() return control.Top() + control.Height() end)
        for _, name in { 'SetNeedsFrameUpdate', 'OnChange', 'SetItems', 'ResetScroll', 'IndexOf', 'Set', 'Paint' } do
          control[name] = function() end
        end
        return control
      end
      local Room = getmetatable(MakeRoom({}))
      local parts = {}
      for i = 1, 100 do
        local name, value = debug.getupvalue(Room.BuildMapList, i)
        if name then parts[name] = value end
      end
      local field, list, chips
      parts.Theme.Caption = function() return Control(40, 16) end
      parts.Theme.Loader = function() return Control(20, 6) end
      parts.Theme.Text = function() return Control(44, 14) end
      parts.Theme.TextField = function(_, width)
        field = Control(width, 34)
        field.edit = { GetText = function() return '' end }
        return field
      end
      parts.LayoutHelpers.AtLeftTopIn = function(control, parent, left, top)
        control.Left:Set(function() return parent.Left() + left end)
        control.Top:Set(function() return parent.Top() + top end)
      end
      parts.Widgets.VirtualList = function()
        list = Control()
        list.header = Control(0, 22)
        return list
      end
      parts.Widgets.Chips = function(_, entries)
        table.insert(chips, Control(table.getn(entries) == 5 and 181 or 234, 24))
        return chips[table.getn(chips)]
      end
      function DiskFindFiles() return {} end
      function Places(width, height, rowHeight)
        parts.Theme.RowHeight = function() return rowHeight end
        chips = {}
        local panel = Control(width, height)
        panel.Left:Set(100)
        panel.Top:Set(500)
        local room = setmetatable({ api = { GameInfo = function() return { GameOptions = {} } end } }, Room)
        room:BuildMapList(panel)
        return field.Left() .. '-' .. field.Right() .. ' ' .. list.Left() .. '-' .. list.Right() .. ' ' ..
          list.Top() .. '-' .. list.Bottom()
      end
    )");
    EXPECT_EQ(Str("return Places(517, 400, 28)"), "110-607 106-611 642-892") << "room for rows under the filters";
    EXPECT_EQ(Str("return Places(517, 173, 36)"), "110-412 422-611 510-665") << "a tablet: 155 high, over three rows";
    EXPECT_EQ(Str("return Places(400, 173, 36)"), "110-490 106-494 642-665") << "too narrow for a list beside them";
  }
} // namespace
