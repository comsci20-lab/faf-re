// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// A replay's generated map (data/scfa/modules/lua/ui/launcher/launcher.lua, FetchReplayMap, and mapfetch.lua):
// once FAF's map generator has made it, a live game goes on to its mods and stream and a replay file is watched; a
// live watch cancelled meanwhile goes no further.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  using LuaLauncherGeneratedMap = scfa_lua_tests::LuaFixture;

  [[nodiscard]] std::string ReadLuaFile(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  TEST_F(
    LuaLauncherGeneratedMap,
    ALiveGameGoesOnToItsStreamAndAReplayFileIsWatched
  )
  {
    LoadLauncherLang();
    Run(R"LUA(
      function import(path)
          if path == '/scfa/modules/lua/ui/launcher/lang.lua' then return launcherLang end
          if path == '/scfa/modules/lua/ui/launcher/mapfetch.lua' then return mapfetch end
          return setmetatable({ ForgetScenario = function() end }, { __index = function() return function() end end })
      end
      function LOG() end
      function WARN() end
      function ForkThread(fn) fn() end
      function WaitSeconds() end
      function FafLibrary_GenerateMap(spec) return 7 end
      function FafLibrary_Job(id) return { state = 'done' } end
      function ScfaLibrary_HasMap(folder) return true end
    )LUA");
    LoadModule("mapfetch", std::string(SCFA_LAUNCHER_LUA_DIR) + "/mapfetch.lua");
    Run(ReadLuaFile(std::string(SCFA_LAUNCHER_LUA_DIR) + "/launcher.lua") + R"LUA(
      local launcher = setmetatable({}, { __index = Launcher })
      -- A game on another featured mod should fail before fetching even its generated map.
      local view = { tab = 'live', liveList = {}, selected = { map = 'missing' },
                     Refresh = function() end, LiveReason = function() end, ShowDetails = function() end }
      function view:CancelLive() self.liveRequest = nil end
      function FafOnline_LiveReplay(uid, checkOnly)
        assert(uid == '51' and checkOnly)
        return false, 'wrong game files'
      end
      Battle.Leave = function() return false end
      current, launcher.page, launcher.replaysView = launcher, 'replays', view
      launcher:WatchLiveReplay('51')
      assert(view.liveMessage == 'wrong game files' and view.liveError and not view.liveRequest)
      watched, resumed = nil, 0
      function launcher:WatchReplay(path) watched = path return true end
      local map = 'neroxis_map_generator_1.12.0_abc'
      -- A live game: its stream goes on, the game number is never opened as a replay file.
      assert(launcher:FetchReplayMap('51', map, nil, function() resumed = resumed + 1 end, function() return true end))
      assert(resumed == 1 and watched == nil, 'live: resumed ' .. resumed .. ' watched ' .. tostring(watched))
      -- Cancelled while the map was made: nothing goes on.
      assert(launcher:FetchReplayMap('51', map, nil, function() resumed = resumed + 1 end, function() return false end))
      assert(resumed == 1 and watched == nil, 'cancelled: resumed ' .. resumed)
      -- A replay file: watched once the map is there.
      assert(launcher:FetchReplayMap('replays/x.scfareplay', map, nil))
      assert(watched == 'replays/x.scfareplay')
      -- The generator finished but the game can't see the map's files: nothing goes on.
      function ScfaLibrary_HasMap(folder) return false end
      watched, resumed = nil, 0
      assert(launcher:FetchReplayMap('51', map, nil, function() resumed = resumed + 1 end, function() return true end))
      assert(launcher:FetchReplayMap('replays/y.scfareplay', map, nil))
      assert(resumed == 0 and watched == nil, 'no map: resumed ' .. resumed .. ' watched ' .. tostring(watched))
      -- The game went to another featured mod's files in place while the map or the mods came: nothing starts there.
      function ScfaLibrary_HasMap(folder) return true end
      FafLibrary_Api = function() return 1 end
      function launcher:FetchMod() return true end
      assert(launcher:FetchReplayMods('replays/z.scfareplay', { 'uid' }))
      assert(watched == 'replays/z.scfareplay')
      watched, launcher.left = nil, true
      assert(launcher:FetchReplayMap('replays/y.scfareplay', map, nil))
      assert(launcher:FetchReplayMods('replays/z.scfareplay', { 'uid' }))
      assert(watched == nil, 'left: watched ' .. tostring(watched))
    )LUA");
  }
} // namespace
