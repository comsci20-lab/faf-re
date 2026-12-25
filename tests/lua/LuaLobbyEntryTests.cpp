// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Entering a lobby from the launcher without a live FAF session: only an accepted join loads the room screen ahead
// (data/scfa/modules/lua/ui/launcher/launcher.lua Join), and a new room paints on entry and again on its first frame
// while the classic screen waits until ours is shown (data/scfa/modules/lua/ui/room/roomview.lua Create, SetClassic).

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  using LuaLobbyEntry = scfa_lua_tests::LuaFixture;

  [[nodiscard]] std::string ReadLuaFile(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  TEST_F(
    LuaLobbyEntry,
    JoinLeavesLoadingTheRoomToTheLobby
  )
  {
    LoadLauncherLang();
    Run(R"LUA(
      function LOG() end
      function FafOnline_Status() return { loadedMod = 'faf' } end
      function FafOnline_Join() sent = true return accepted, 'refused' end
      function FafOnline_JoinServer() return true end
      function FafOnline_Games() return {} end
      loads = 0
      function import(path)
        if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
        if path == '/scfa/modules/lua/ui/launcher/joinobserve.lua' then
          -- All three requests here join as a player.
          return { Uid = function() return nil end, Pending = function() return false end, Clear = function() end }
        end
        if path == '/scfa/modules/lua/ui/room/roomview.lua' then
          loads = loads + 1
        end
        return { Leave = function() return false end, SimMods = function() return {} end }
      end
    )LUA");
    Run(ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/launcher.lua") + R"LUA(
      local launcher = setmetatable({ Refresh = function() end }, Launcher)
      -- A game on our servers goes through its own join: no room screen to prepare.
      launcher:Join({ uid = '1', source = 'server' })
      assert(loads == 0)
      -- A refused FAF join prepares nothing and says why.
      accepted = false
      launcher:Join({ uid = '2' })
      assert(loads == 0 and launcher.lastError)
      -- Even an accepted join leaves the room import out of the click handler.
      sent, accepted = false, true
      launcher:Join({ uid = '3' })
      assert(sent and loads == 0 and not launcher.lastError)
    )LUA");
  }

  TEST_F(
    LuaLobbyEntry,
    ANewRoomPaintsOnEntryAndOnItsFirstFrameWhileTheClassicScreenWaits
  )
  {
    Run(R"LUA(
      function LOG() end
      local prop = setmetatable({ Set = function() end }, { __call = function() return 100 end })
      function GetFrame()
        return setmetatable({ SetNeedsFrameUpdate = function(self) ticker = self end },
          { __index = function() return prop end })
      end
      function import()
        return setmetatable({
          Colors = {}, Low = function() return false end, GetFromCurrentProfile = function() return classic end,
          FrameUnits = function() return 1600, 900 end,
          InvScaleNumber = function(n) return n end,
        }, { __index = function() return GetFrame end })
      end
    )LUA");
    Run(ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/../room/roomview.lua") + R"LUA(
      function LobbyView:BuildRows() end
      function LobbyView:BuildMap() self.mapCard = GetFrame() end
      function LobbyView:Refresh() paints = paints + 1 end
      local seats = { pairs = pairs }
      local api = { GUI = GetFrame, NumSlots = function() return 8 end, IsHost = function() return false end,
        BindRatingHeader = function(label, text) assert(label and text == 'RATING') end,
        IsSinglePlayer = function() return false end, GameInfo = function() return { PlayerOptions = seats } end }
      -- Our screen: one paint on entry and one on the first frame, which shows what a host's lobby set up after the
      -- screen was built; the next a full refresh interval later.
      paints, classic = 0, false
      local shown = Create(api)
      assert(paints == 1, 'entry paints ' .. paints)
      ticker:OnFrame(0.016)
      assert(paints == 2, 'first frame paints ' .. paints)
      ticker:OnFrame(0.1)
      assert(paints == 2)
      ticker:OnFrame(0.25)
      assert(paints == 3)
      -- A seat that changed hands: the next frame paints, and the one after it does not again.
      seats[1] = {}
      shown.rows = { { slot = 1 } }
      ticker:OnFrame(0.016)
      assert(paints == 4)
      shown.rows[1].player = seats[1]
      ticker:OnFrame(0.016)
      assert(paints == 4)
      -- The classic screen: nothing painted until ours is shown.
      paints, classic = 0, true
      local room = Create(api)
      assert(paints == 0)
      room:SetClassic(false)
      assert(paints == 1)
    )LUA");
  }
} // namespace
