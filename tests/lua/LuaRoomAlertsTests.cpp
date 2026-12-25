// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A room's alerts (data/scfa/modules/lua/ui/room/roomalerts.lua) without a lobby: the voice for a player who joins or
// leaves, the chime when a person takes the last open seat, and where the notice of each goes.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaRoomAlerts : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/../room/roomalerts.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(R"LUA(
        function LOG() end
        options = {}
        function import(path)
          assert(path == '/lua/user/prefs.lua', path)
          return { GetOption = function(key) return options[key] end }
        end
        sounds, notices, toasts = {}, {}, {}
        function Sound(spec) return spec end
        function PlaySound(spec) table.insert(sounds, 'sound ' .. spec.Bank .. '/' .. spec.Cue) end
        function PlayVoice(spec, duck) table.insert(sounds, 'voice ' .. spec.Bank .. '/' .. spec.Cue) end
        function FafOnline_DesktopNotice(title, text) table.insert(notices, title .. ': ' .. text) end
        fafClient = false
        function HasCommandLineArg(arg) return fafClient and arg == '/gpgnet' end
        function IsDestroyed(control) return control.gone end

        -- FAF's gameInfo: slots read by index and walked with :pairs(), as its watched tables are.
        local function Watched(list)
          return setmetatable(list, { __index = { pairs = function(self) return pairs(self) end } })
        end
        me = 1
        function Person(id, name) return { Human = true, OwnerID = id, PlayerName = name } end
        function Room(players, observers, closed)
          info = { PlayerOptions = Watched(players), Observers = Watched(observers or {}), ClosedSlots = closed or {},
                   firstUpdateAvailableSlotsDone = true }
        end
        seats, single, hosting = 4, false, true
        view = { api = {
          IsSinglePlayer = function() return single end, IsHost = function() return hosting end,
          GameInfo = function() return info end, NumSlots = function() return seats end,
          LocalPlayerID = function() return me end } }
        function Said() local all = table.concat(sounds, ', ') sounds = {} return all end
        function Told() local all = table.concat(notices, ' | ') notices = {} return all end)LUA");
      Run(source);
    }
  };

  TEST_F(
    LuaRoomAlerts,
    TheFirstLookIsSilentThenAJoinAndALeaveHaveTheirVoices
  )
  {
    Run(R"LUA(
      Room({ Person(1, 'Me'), Person(2, 'Ann') })
      Poll(view)
      assert(Said() == '' and Told() == '')
      Room({ Person(1, 'Me'), Person(2, 'Ann'), Person(3, 'Bob') })
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04716')
      assert(Told() == 'scfa-re - Bob joined: 3 of 4 players in the lobby')
      -- Nothing changed: nothing said.
      Poll(view)
      assert(Said() == '' and Told() == '')
      Room({ Person(1, 'Me'), Person(3, 'Bob') })
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04717')
      assert(Told() == 'scfa-re - Ann left: 2 of 4 players in the lobby'))LUA");
  }

  TEST_F(
    LuaRoomAlerts,
    APersonTakingTheLastOpenSeatChimesAndAnAiDoesNot
  )
  {
    Run(R"LUA(
      -- Three seats, the third closed: one open seat beside the player's.
      seats = 3
      Room({ Person(1, 'Me') }, {}, { [3] = true })
      Poll(view)
      Room({ Person(1, 'Me'), Person(2, 'Ann') }, {}, { [3] = true })
      Poll(view)
      assert(Said() == 'sound Interface/UI_Announcement_Open')
      assert(Told() == 'scfa-re - Ann joined: 2 of 3 players in the lobby | ' ..
        'scfa-re - The lobby is full: Every open seat is taken: you can start the game.')
      -- She leaves and the host puts an AI there: full again, by the host's own hand.
      Room({ Person(1, 'Me') }, {}, { [3] = true })
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04717')
      Told()
      Room({ Person(1, 'Me'), { Human = false, PlayerName = 'AI' } }, {}, { [3] = true })
      Poll(view)
      assert(Said() == '' and Told() == '')
      -- Before FAF's first slot update the seats past the map's are not closed yet: no room is full then.
      view.alertState = nil
      Room({ Person(1, 'Me') }, {}, { [3] = true })
      Poll(view)
      Room({ Person(1, 'Me'), Person(2, 'Ann') }, {}, { [3] = true })
      info.firstUpdateAvailableSlotsDone = false
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04716'))LUA");
  }

  TEST_F(
    LuaRoomAlerts,
    ObserversCountAndAMoveBetweenSeatAndObserversIsNoChange
  )
  {
    Run(R"LUA(
      Room({ Person(1, 'Me'), Person(2, 'Ann') })
      Poll(view)
      -- Ann moves to the observers, and the player moves to another seat.
      Room({ [2] = Person(1, 'Me') }, { Person(2, 'Ann') })
      Poll(view)
      assert(Said() == '' and Told() == '')
      Room({ [2] = Person(1, 'Me') }, { Person(2, 'Ann'), Person(3, 'Eve') })
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04716')
      assert(Told() == 'scfa-re - Eve joined: 1 of 4 players in the lobby'))LUA");
  }

  TEST_F(
    LuaRoomAlerts,
    TurnedOffOrAloneNothingIsSaidAndNothingIsReplayedLater
  )
  {
    Run(R"LUA(
      Room({ Person(1, 'Me') })
      Poll(view)
      options.scfa_menu_room_alerts = false
      Room({ Person(1, 'Me'), Person(2, 'Ann') })
      Poll(view)
      assert(Said() == '' and Told() == '')
      -- Turned back on: Ann is known by now, Bob is new.
      options.scfa_menu_room_alerts = true
      Room({ Person(1, 'Me'), Person(2, 'Ann'), Person(3, 'Bob') })
      Poll(view)
      assert(Told() == 'scfa-re - Bob joined: 3 of 4 players in the lobby')
      Said()
      -- A skirmish has nobody to tell about.
      single = true
      Room({ Person(1, 'Me') })
      Poll(view)
      assert(Said() == '' and Told() == '')
      -- Windows notifications turned off: the voice alone.
      single = false
      options.scfa_menu_desktop = false
      seats = 5
      Room({ Person(1, 'Me'), Person(2, 'Ann'), Person(3, 'Bob'), Person(4, 'Cid') })
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04716' and Told() == '')
      -- While the game launches FAF flattens the game info: left alone.
      info = { PlayerOptions = {} }
      Poll(view)
      assert(Said() == '' and Told() == ''))LUA");
  }

  TEST_F(
    LuaRoomAlerts,
    StartedByFafsClientTheVoicesAreLeftToFafsLobby
  )
  {
    Run(R"LUA(
      fafClient = true
      Room({ Person(1, 'Me') })
      Poll(view)
      Room({ Person(1, 'Me'), Person(2, 'Ann') })
      Poll(view)
      assert(Said() == '' and Told() == 'scfa-re - Ann joined: 2 of 4 players in the lobby')
      -- The chime for a full room is ours either way.
      seats = 3
      Room({ Person(1, 'Me'), Person(2, 'Ann'), Person(3, 'Bob') })
      Poll(view)
      assert(Said() == 'sound Interface/UI_Announcement_Open'))LUA");
  }

  TEST_F(
    LuaRoomAlerts,
    UnderTheMainMenuTheNoticeIsItsToastAndAClickGoesBackToTheRoom
  )
  {
    Run(R"LUA(
      local back = 0
      view.browser = { Back = function() back = back + 1 end, menu = { notify = {
        Add = function(self, kind, title, text, action) table.insert(toasts, { kind, title, text, action }) end } } }
      hosting = false
      seats = 2
      Room({ Person(2, 'Ann') }, { Person(1, 'Me') })
      Poll(view)
      Room({ Person(2, 'Ann'), Person(3, 'Bob') }, { Person(1, 'Me') })
      Poll(view)
      assert(Told() == '' and table.getn(toasts) == 2)
      assert(toasts[1][1] == 'room' and toasts[1][2] == 'Bob joined' and toasts[1][3] == '2 of 2 players in the lobby')
      assert(toasts[2][2] == 'The lobby is full' and toasts[2][3] == 'Every open seat is taken.')
      toasts[1][4]()
      assert(back == 1)
      -- The menu closed (its window destroyed): Windows is told instead.
      view.browser.gone = true
      Room({ Person(2, 'Ann') }, { Person(1, 'Me') })
      Poll(view)
      assert(Told() == 'scfa-re - Bob left: 1 of 2 players in the lobby' and table.getn(toasts) == 2))LUA");
  }

  TEST_F(
    LuaRoomAlerts,
    AGuestHearsNothingAboutThePeopleWhoWereThereBeforeThem
  )
  {
    Run(R"LUA(
      hosting = false
      me = 3
      seats = 5
      -- Joining: no room yet, then the host's room without the player, then the player's own seat.
      Room({})
      Poll(view)
      Room({ Person(1, 'Host'), Person(2, 'Ann') })
      Poll(view)
      Room({ Person(1, 'Host'), Person(2, 'Ann'), Person(3, 'Me') })
      Poll(view)
      assert(Said() == '' and Told() == '')
      Room({ Person(1, 'Host'), Person(2, 'Ann'), Person(3, 'Me'), Person(4, 'Bob') })
      Poll(view)
      assert(Said() == 'voice XGG/XGG_Computer__04716')
      assert(Told() == 'scfa-re - Bob joined: 4 of 5 players in the lobby')
      -- A name another computer sent: a table is no name, and a long one is cut.
      seats = 8
      local odd = Person(5, {})
      local long = Person(6, string.rep('x', 200))
      Room({ Person(1, 'Host'), Person(2, 'Ann'), Person(3, 'Me'), Person(4, 'Bob'), odd, long })
      Poll(view)
      assert(Told() == 'scfa-re - ' .. string.rep('x', 48) .. ' joined: 6 of 8 players in the lobby'))LUA");
  }
} // namespace
