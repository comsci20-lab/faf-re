// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa-re's lobby screen (data/scfa/modules/lua/ui/room/roomview.lua) without a lobby: which seats Fill with AI fills,
// the chat's lines, where its cards stand in any window (arrange.lua), and the Classic look's frame (classic.lua).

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
      source_ = {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      LoadModule("arrange", SCFA_LAUNCHER_LUA_DIR "/../room/arrange.lua");
      Run(
        R"(
        function LOG() end
        window, touch = { 1920, 1080 }, false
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
                     Low = function() return window[2] < 600 end, Touch = function() return touch end,
                     SetText = function(cell, text) cell.shown = text end, SetColor = function() end }
          elseif path == '/scfa/modules/lua/ui/launcher/widgets.lua' then
            return { FrameUnits = function() return window[1], window[2] end, OpenOver = function() return over end }
          elseif path == '/scfa/modules/lua/ui/launcher/anim.lua' then
            return { Quiet = function() quiet = true end }
          elseif path == '/scfa/modules/lua/ui/room/arrange.lua' then
            return arrange
          elseif path == '/lua/user/prefs.lua' then
            return { GetFromCurrentProfile = function() return false end }
          elseif path == '/scfa/modules/lua/ui/room/roomscreen.lua' then
            return { KindOf = function() return 'shared' end, Stored = function() return nil end }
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
      Run(source_);
    }

    std::string source_; ///< the screen's file, for a test that needs its locals
  };

  TEST_F(
    LuaLobbyRoom,
    AutoSeatWaitsForAnOpeningAndStopsAfterJoining
  )
  {
    Run(R"(
      view = {}
      info = {firstUpdateAvailableSlotsDone = true, PlayerOptions = { {}, {} }, ClosedSlots = { [3] = true }}
      requests = {}
      api = {IsSinglePlayer = function() return false end, NumSlots = function() return 3 end,
             SlotAction = function(slot, action) table.insert(requests, action .. slot) end}
      function refresh() UpdateAutoSeat(view, api, info, true) end
      refresh()
      view.autoSeat = true
      refresh()
    )");
    EXPECT_EQ(Num("return table.getn(requests)"), 0.0);
    Run("info.PlayerOptions[2] = nil refresh() refresh()");
    EXPECT_EQ(Str("return table.concat(requests, ',')"), "occupy2");
    Run("info.PlayerOptions[2] = {} info.PlayerOptions[1] = nil refresh()");
    EXPECT_EQ(Str("return table.concat(requests, ',')"), "occupy2,occupy1");
    Run("UpdateAutoSeat(view, api, info, false) refresh()");
    EXPECT_EQ(Num("return table.getn(requests)"), 2.0);
    Run("view.autoSeat = true api.Restore = {Active = function() return true end} refresh()");
    EXPECT_EQ(Num("return table.getn(requests)"), 2.0);
  }

  TEST_F(
    LuaLobbyRoom,
    ASteamFriendIsInvitedFromTheListAndTheChatSaysWhatTheInviteDoes
  )
  {
    Run(R"(
      T = function(text, name) return name and string.format(text, name) or text end
      function import(path)
        if path == '/scfa/modules/lua/ui/launcher/lang.lua' then
          return { T = T, EngineSays = function(why) return why end }
        elseif path == '/scfa/modules/lua/ui/launcher/theme.lua' then
          return { Colors = {}, Scale = function(n) return n end,
                   SetVisible = function(control, visible) control.visible = visible end }
        elseif path == '/scfa/modules/lua/ui/launcher/steaminvites.lua' then
          return steamInvites
        elseif path == '/scfa/modules/lua/ui/launcher/widgets.lua' then
          return { Dropdown = function(_, items, pick) shown, choose = items, pick return {} end }
        end
        return {}
      end
      secret = true
      function FafOnline_Status() return { match = 'running', matchGame = '7', serverGame = server } end
      function FafOnline_Games() return { { uid = '7', password = true, visibility = 'friends' } } end
    )");
    LoadModule("steamInvites", SCFA_LAUNCHER_LUA_DIR "/steaminvites.lua");
    Run(source_ + R"(
      lines = {}
      view = setmetatable({ api = { IsSinglePlayer = function() return alone end },
        SayBeside = function(_, _, text) beside = text end,
        AddChat = function(_, _, text) table.insert(lines, text) end,
        steamIcon = {}, steamNote = {}, steamHit = {}, headingEnd = {}, teamsNote = { Left = { Set = function() end } },
      }, LobbyView)
      view:RefreshSteamInvite() -- an engine without Steam's invites
    )");
    EXPECT_EQ(Str("return tostring(view.steamNote.visible)"), "false");
    Run(R"(
      possible = true
      function FafOnline_CanSteamInvite() return possible end
      function FafOnline_SteamFriends() return friends end
      function FafOnline_SteamInvite(id) invited = id return not refuse, refuse, secret, asks end
      view:RefreshSteamInvite()
    )");
    EXPECT_EQ(Str("return tostring(view.steamNote.visible)"), "true");
    Run("possible = false view:RefreshSteamInvite()"); // the game started
    EXPECT_EQ(Str("return tostring(view.steamHit.visible)"), "false");
    Run("possible, alone = true, true view:RefreshSteamInvite()"); // a skirmish
    EXPECT_EQ(Str("return tostring(view.steamHit.visible)"), "false");
    Run("alone, friends = false, {} view:OpenSteamInvite({})");
    EXPECT_EQ(Str("return beside"), "None of your Steam friends are online.");
    Run(R"(
      friends = { { id = '76561190000000009', name = 'Mia', playing = true },
                  { id = '76561190000000007', name = 'Adam', playing = false } }
      view:OpenSteamInvite({})
      choose(shown[1])
    )");
    EXPECT_EQ(Str("return invited"), "76561190000000009");
    EXPECT_EQ(Str("return shown[1][1] .. '|' .. shown[2][1]"), "Mia  -  in the game|Adam");
    // The password goes along; the friend's game may be the original one; FAF's own rule for a friends' game stays.
    EXPECT_EQ(Num("return table.getn(lines)"), 3.0);
    EXPECT_NE(Str("return lines[1]").find("password"), std::string::npos);
    EXPECT_NE(Str("return lines[2]").find("scfa-re running"), std::string::npos);
    EXPECT_NE(Str("return lines[3]").find("FAF friends"), std::string::npos);
    // On a server the FAF game this player was in before says nothing about this one.
    Run("lines, server, secret = {}, true, false choose(shown[2])");
    EXPECT_EQ(Num("return table.getn(lines)"), 2.0);
    EXPECT_EQ(Str("return lines[1]"), "Invited Adam over Steam.");
    // A password this game doesn't know any more: the friend is asked for it, and the player hears so.
    Run("lines, asks = {}, true choose(shown[2])");
    EXPECT_EQ(Str("return lines[1]"), "Invited Adam over Steam. The game will ask them for the password.");
    Run("lines, refuse = {}, \"Steam didn't send the invite.\" choose(shown[1])");
    EXPECT_EQ(Str("return table.concat(lines)"), "Steam didn't send the invite.");
  }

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

  /**
   * A chat panel with room for three lines of 60 units, where every character is 2 wide. Lines() is what it shows.
   */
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

  /**
   * The map's start positions: the one under the mouse lights its slot's row, and FAF's own handler still runs.
   */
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
        api = { GameInfo = function() return { PlayerOptions = {} } end },
        PaintSlot = function(self, row) table.insert(painted, tostring(row.slot)) end }, Room)
      room:LightRowsFromMap()
      function Hover(slot, state)
        markers[slot].OnRollover(markers[slot], state)
        return tostring(room.pointedSlot)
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
        api = {},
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

  /**
   * The rows' height and whether the panels take turns under tabs, for a window in units and its seats.
   */
  TEST_F(
    LuaLobbyRoom,
    ASmallWindowOrManySeatsPutThePanelsUnderTabsBesideThePlayers
  )
  {
    Run("function Fit(w, h, seats) local row, tabs = RoomFor(w, h, seats) return row .. (tabs and ' tabs' or '') end");
    EXPECT_EQ(Str("return Fit(1920, 1080, 8)"), "44");
    EXPECT_EQ(Str("return Fit(1536, 864, 16)"), "26"); // 1920 x 1080 at 125 %: every seat and the panels
    EXPECT_EQ(Str("return Fit(1280, 720, 8)"), "32");
    EXPECT_EQ(Str("return Fit(1280, 720, 16)"), "26 tabs");
    EXPECT_EQ(Str("return Fit(1033, 750, 16)"), "26 tabs");
    EXPECT_EQ(Str("return Fit(1033, 1080, 4)"), "44 tabs"); // too narrow for the map's card beside the players
    Run("touch = true");                                    // rows a finger hits
    EXPECT_EQ(Str("return Fit(1536, 864, 16)"), "34 tabs");
  }

  /**
   * Every window and number of seats: the cards stand inside the window, none over another, and every seat has its
   * line; or the window has no room for them, and the panels go under tabs.
   */
  TEST_F(
    LuaLobbyRoom,
    TheCardsOfARoomyWindowNeverOverlapAndShowEverySeat
  )
  {
    Run(R"(
      shown, tabs, wrong = 0, 0, ''
      for _, finger in { false, true } do
        touch = finger
        for width = 1000, 5120, 88 do
          for height = 560, 2160, 80 do
            for _, seats in { 2, 4, 8, 12, 16 } do
              local place = CardPlaces(width, height, seats)
              if not place then
                tabs = tabs + 1
              else
                shown = shown + 1
                local boxes = { place.seats, place.chat, place.side, place.map, place.options }
                for i, a in boxes do
                  if a.w < 200 or a.h < 100 or place.across + a.x < 0 or place.across + a.x + a.w > width or a.y < 0 or
                      a.y + a.h > height then
                    wrong = width .. ' x ' .. height .. ', ' .. seats .. ' seats: card ' .. i
                  end
                  for j, b in boxes do
                    if i < j and a.x < b.x + b.w and b.x < a.x + a.w and a.y < b.y + b.h and b.y < a.y + a.h then
                      wrong = width .. ' x ' .. height .. ', ' .. seats .. ' seats: cards ' .. i .. ' and ' .. j
                    end
                  end
                end
                if place.row * seats > place.seats.h or place.row < (finger and 40 or 24) then
                  wrong = width .. ' x ' .. height .. ', ' .. seats .. ' seats: lines of ' .. place.row
                end
              end
            end
          end
        end
      end
      touch = false
    )");
    EXPECT_EQ(Str("return wrong"), "");
    EXPECT_TRUE(Bool("return shown > 5000 and tabs > 500")) << Num("return shown") << " " << Num("return tabs");
    // what players have: 1920 x 1080 at 100 %, 125 % and 150 %, and a wide display, whose options stand in a column
    EXPECT_EQ(Num("return CardPlaces(1920, 1080, 16).row"), 40.0);
    EXPECT_EQ(Num("return CardPlaces(1536, 864, 16).row"), 26.0);
    EXPECT_TRUE(Bool("return CardPlaces(1280, 720, 8) ~= nil and CardPlaces(1280, 720, 16) == nil"));
    EXPECT_EQ(Str("return CardPlaces(2560, 1080, 8).kind .. ' ' .. CardPlaces(1920, 1080, 8).kind"), "ultra full");
    EXPECT_EQ(Num("return CardPlaces(5120, 1440, 8).across"), 616.0); // past 2.7 times the height both sides are free
  }

  /**
   * The seat table's columns at any width: in order, apart, inside the table, and a narrow one still has who sits
   * there, the colour, faction and team, and whether they are ready.
   */
  TEST_F(
    LuaLobbyRoom,
    ANarrowSeatTableDropsTheColumnsThatSayTheLeast
  )
  {
    Run(R"(
      function Keys(width, solo)
        local keys, last = {}, 0
        for _, column in arrange.SeatColumns(width, solo) do
          if column.x < last or column.x + column.w > width or column.w < 20 then
            error(column.key .. ' at ' .. column.x .. ' in ' .. width)
          end
          last = column.x + column.w
          table.insert(keys, column.key)
        end
        return table.concat(keys, ' ')
      end
      for width = 560, 2400, 7 do Keys(width, false) Keys(width, true) end
    )");
    EXPECT_EQ(
      Str("return Keys(1300, false)"), "number flag rating games name color faction team cpu link ping ready menu"
    );
    EXPECT_EQ(Str("return Keys(768, false)"), "number flag rating name color faction team link ping ready menu");
    EXPECT_EQ(Str("return Keys(560, false)"), "number name color faction team ping ready menu");
    EXPECT_EQ(Str("return Keys(900, true)"), "number name color faction team cpu menu");
    Run(R"(
      function TeamWidth(width)
        for _, column in arrange.SeatColumns(width, false) do
          if column.key == 'team' then return column.w end
        end
      end
    )");
    EXPECT_EQ(Num("return TeamWidth(1300)"), 108.0) << "room for a longer word than Team, with its number";
    EXPECT_EQ(Num("return TeamWidth(560)"), 88.0) << "no room to spare";
  }

  /**
   * The Classic look's frame: its eight pieces stand around a card of any size without a gap, and on a small one the
   * corners shrink instead of crossing.
   */
  TEST_F(
    LuaLobbyRoom,
    TheGamesFrameFitsCardsOfAnySize
  )
  {
    Run(R"(
      local function Value(value)
        local var = { value = value }
        function var:Set(v) self.value = v end
        return setmetatable(var, { __call = function(self)
          if type(self.value) == 'table' then return self.value() end
          return type(self.value) == 'function' and self.value() or self.value
        end })
      end
      made = {}
      local plain = import
      function import(path)
        if path == '/lua/maui/layouthelpers.lua' then return { ScaleNumber = function(n) return n end } end
        if path == '/lua/ui/uiutil.lua' then return { UIFile = function(file) return file end } end
        if path == '/lua/maui/bitmap.lua' then
          return { Bitmap = function(parent, file)
            local piece = { file = file, Left = Value(0), Top = Value(0), Right = Value(0), Bottom = Value(0),
              Width = Value(0), Height = Value(0), Depth = Value(0), SetUV = function() end, DisableHitTest = function() end }
            table.insert(made, piece)
            return piece
          end }
        end
        return plain(path)
      end
    )");
    LoadModule("classic", SCFA_LAUNCHER_LUA_DIR "/classic.lua");
    Run(R"(
      -- The area of the pieces is the frame's less its middle, and none is turned inside out.
      function Covered(width, height)
        made = {}
        local function At(value) return function() return value end end
        local card = { Left = At(100), Top = At(100), Right = At(100 + width), Bottom = At(100 + height), Depth = At(1) }
        classic.Frame(card)
        local area, corner = 0, made[1].Right() - made[1].Left()
        for _, piece in made do
          local wide, high = piece.Right() - piece.Left(), piece.Bottom() - piece.Top()
          if wide < 0 or high < 0 then return piece.file .. ' ' .. wide .. ' x ' .. high end
          area = area + wide * high
        end
        local middle = (width + 26 - 2 * corner) * (height + 26 - 2 * corner)
        return table.getn(made) .. ' ' .. (area + middle - (width + 26) * (height + 26)) .. ' ' .. corner
      end
    )");
    EXPECT_EQ(Str("return Covered(800, 400)"), "8 0 58");
    EXPECT_EQ(Str("return Covered(300, 40)"), "8 0 33");
    EXPECT_EQ(Str("return Covered(20, 20)"), "8 0 23");
  }

  TEST_F(
    LuaLobbyRoom,
    TheScreenIsLaidOutAgainOnceTheWindowKeepsANewSize
  )
  {
    Run(R"(
      local Room
      for i = 1, 100 do
        local name, value = debug.getupvalue(Create, i)
        if name == 'LobbyView' then Room = value end
      end
      function IsDestroyed(control) return control.gone or false end
      seats = 8
      room = setmetatable({ api = { NumSlots = function() return seats end,
                                    IsSinglePlayer = function() return false end }, low = false, tight = false,
                            builtFor = WindowKey() }, Room)
      assert(not room:LayoutIsOld())
      window = { 1033, 750 }
      assert(not room:LayoutIsOld()) -- the player may still be dragging its edge
      window = { 1033, 700 }
      assert(not room:LayoutIsOld())
      assert(room:LayoutIsOld())
      -- a page open over the room keeps it until it closes
      room.optionsPage = {}
      assert(not room:LayoutIsOld())
      room.optionsPage.gone = true
      assert(room:LayoutIsOld())
      -- so does a dialog or a list, also across the line to a low window
      over = true
      assert(not room:LayoutIsOld())
      window = { 1033, 500 }
      assert(not room:LayoutIsOld())
      over = false
      assert(room:LayoutIsOld())

      -- the same window, a map with seats that need the other layout
      window = { 1280, 720 }
      room.builtFor, room.optionsPage = WindowKey(), nil
      assert(not room:LayoutIsOld() and not room:LayoutIsOld())
      seats = 16
      assert(room:LayoutIsOld())
      room.tight = true
      assert(not room:LayoutIsOld())
      -- cards made for another number of seats
      window, seats, room.tight = { 1920, 1080 }, 8, false
      room.builtFor, room.place = WindowKey(), CardPlaces(1920, 1080, 8)
      assert(not room:LayoutIsOld() and not room:LayoutIsOld())
      seats = 4
      assert(room:LayoutIsOld())
      room.place = nil

      -- a phone's keyboard makes its low window lower
      window, touch, room.low, room.tight = { 900, 560 }, true, true, false
      room.builtFor = WindowKey()
      window = { 900, 420 }
      assert(not room:LayoutIsOld() and not room:LayoutIsOld())
      touch = false
      assert(room:LayoutIsOld())
    )");
  }

  TEST_F(
    LuaLobbyRoom,
    ARoomLaidOutAgainKeepsTheMessageBeingTypedAndWhatItAlreadyTold
  )
  {
    Run(R"(
      function IsDestroyed(control) return control.gone or false end
      local function Control() return { Destroy = function(self) self.gone = true end } end
      local focused
      local LobbyView
      for i = 1, 100 do
        local name, value = debug.getupvalue(Create, i)
        if name == 'LobbyView' then LobbyView = value end
      end
      function LobbyView:Build()
        self.root, self.backButton = Control(), Control()
        self.failedGround, self.failedNote = Control(), Control()
        self.depth = self.depth or 40
        self.chatField = { edit = {
          text = '', GetText = function(edit) return edit.text end, SetText = function(edit, text) edit.text = text end,
          AcquireFocus = function(edit) focused = edit end, GetCurrentFocusControl = function() return focused end } }
      end
      function LobbyView:ShowScreen() end

      local api = { IsSinglePlayer = function() return false end }
      local first = Create(api)
      assert(not quiet and not first.side and focused == nil)
      first.side, first.unread, first.linkStates = 'map', 2, { ['7'] = 'relay' }
      first.chat[1] = 'hello'
      local second = Create(api, first)
      assert(first.root.gone and quiet and second.depth == 40 and second.unread == 2 and second.side == 'map')
      assert(second.linkStates['7'] == 'relay' and second.chat[1] == 'hello' and focused == nil)

      -- a message half typed: its text and the keyboard stay, with the chat in front
      second.chatField.edit.text = 'half a mess'
      focused = second.chatField.edit
      local third = Create(api, second)
      assert(third.chatField.edit.text == 'half a mess' and focused == third.chatField.edit and third.side == 'chat')
    )");
  }

  /**
   * A room of three seats, those with a player in `players`.
   */
  constexpr const char* kThreeSeats = R"(
    local Room
    for i = 1, 100 do
      local name, value = debug.getupvalue(Create, i)
      if name == 'LobbyView' then Room = value end
    end
    players = { { Human = true }, { Human = true } }
    function MakeRoom(fields)
      fields.api = {}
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
  )";

  /**
   * The mouse, still on the map after the click that changed the seat, lights the new row before the rows are
   * refreshed: https://github.com/Draiget/scfa-re/issues/967
   */
  TEST_F(
    LuaLobbyRoom,
    AChangeOfSeatShowsThePlayerOnceWhenTheMouseLightsTheNewRowFirst
  )
  {
    Run(kThreeSeats);
    Run(R"(
      local me = { Human = true }
      local function Seats(list) list.pairs = pairs players = list end
      Seats({ me })
      room = MakeRoom({ rowsArea = { Top = function() return 10 end }, slotsShown = 3, builtSlots = 3 })
      room.api.NumSlots = function() return 3 end
      room.api.GameInfo = function() return { PlayerOptions = players } end
      local painted = 0
      room.PaintSlot = function(_, row) painted, row.player = painted + 1, players[row.slot] end
      room:PlaceRows()
      assert(room:SeatsChanged()) -- never painted yet
      room:RefreshRows()
      assert(painted == 3 and not room:SeatsChanged())
      room:PointAt(2)
      assert(painted == 4 and not room:SeatsChanged())

      Seats({ nil, me }) -- the click on start position 2
      room:PointAt(nil)
      room:PaintHover(room.rows[1])
      assert(painted == 4 and room:SeatsChanged()) -- the list is still the old one, as a whole
      assert(room.rows[1].player == me and room.rows[2].player == nil and room.rows[1].at() == 10)

      room:RefreshRows()
      assert(room.rows[1].player == nil and room.rows[2].player == me and not room:SeatsChanged())
      assert(room.rows[1].at() == 10 and room.rows[2].at() == 30)

      -- No refresh paints the rows then, so none is asked for, or it would run on every frame.
      Seats({ me })
      room.classic = true
      assert(not room:SeatsChanged())
      room.classic, players.pairs = false, nil -- the game launches
      assert(not room:SeatsChanged())
    )");
  }

  /**
   * A skirmish's maps on a tablet (780 units high, the panel 173): the filters took the whole panel, and the list under
   * them had no row.
   */
  TEST_F(
    LuaLobbyRoom,
    ALowMapsPanelHasItsListBesideTheFilters
  )
  {
    Run(kThreeSeats);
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
