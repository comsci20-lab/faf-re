// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Added in our engine implementation: a second lobby in one process launches with its own settings
// (data/scfa/modules/lua/ui/lobby/reload.lua), and a "last game" preset that can't be saved doesn't stop the launch
// (data/scfa/lua/ui/lobby/presets.lua). The import here records who imported a module as it loaded, as FAF's does; the
// lobby and the presets are stand-ins that hold each other as FAF's files do.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  std::string ReadScript(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    EXPECT_TRUE(in.good()) << path;
    return std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  class LuaLobbyReload : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        warned = {}
        function WARN(text) table.insert(warned, text) end
        __modules, files, loads = {}, {}, {}
        function import(name)
          if __modules[name] then return __modules[name] end
          local info = { name = name, used_by = {}, track_imports = true }
          local module = setmetatable({ __moduleinfo = info }, { __index = _G })
          module.import = function(other)
            local imported = import(other)
            if info.track_imports then imported.__moduleinfo.used_by[name] = true end
            return imported
          end
          __modules[name] = module
          loads[name] = (loads[name] or 0) + 1
          files[name](module)
          info.track_imports = false
          return module
        end

        LOBBY, PRESETS = '/lua/ui/lobby/lobby.lua', '/lua/ui/lobby/presets.lua'
        files[LOBBY] = function(module)
          local presets = module.import(PRESETS)
          local gameInfo = { GameOptions = {} }
          module.GetGameSettings = function() return gameInfo end
          module.Launch = function()
            presets.SaveLastGamePreset()
            launched = gameInfo.GameOptions.ScenarioFile
          end
        end
        files[PRESETS] = function(module)
          local lobby = module.import(LOBBY)
          module.SaveLastGamePreset = function()
            local map = lobby.GetGameSettings().GameOptions.ScenarioFile
            if not map then error('string expected but got nil') end
            saved = map
          end
        end
        files['/lua/multiplayer/gpgnet.lua'] = function() end
        files['/lua/ui/uiutil.lua'] = function() end
      )");
      const std::string hooks = SCFA_HOOK_LUA_DIR;
      Run(
        "reload = setmetatable({}, { __index = _G })\nlocal function Load()\n" +
        ReadScript(hooks + "/../modules/lua/ui/lobby/reload.lua") + "\nend\nsetfenv(Load, reload)\nLoad()"
      );
      m_presetsHook = ReadScript(hooks + "/ui/lobby/presets.lua");
    }

    std::string m_presetsHook;
  };

  TEST_F(
    LuaLobbyReload,
    TheNextLobbyLaunchesWithItsOwnMapAfterOneThatNeverReachedItsHost
  )
  {
    Run(R"(
      import(LOBBY) -- left before its host answered: no map
      reload.ForgetLobby()
      local second = import(LOBBY)
      second.GetGameSettings().GameOptions.ScenarioFile = 'second'
      second.Launch()
      assert(launched == 'second' and saved == 'second')

      reload.ForgetLobby()
      local third = import(LOBBY)
      third.GetGameSettings().GameOptions.ScenarioFile = 'third'
      third.Launch()
      assert(launched == 'third' and saved == 'third')
      assert(loads[LOBBY] == 3 and loads[PRESETS] == 3)
    )");
  }

  TEST_F(
    LuaLobbyReload,
    ModulesThatDontHoldTheLobbyStayLoaded
  )
  {
    Run(R"(
      reload.ForgetLobby() -- nothing is loaded yet
      import(LOBBY)
      import('/lua/multiplayer/gpgnet.lua')
      local kept = import('/lua/ui/uiutil.lua')
      reload.ForgetLobby()
      assert(not __modules[LOBBY] and not __modules[PRESETS] and not __modules['/lua/multiplayer/gpgnet.lua'])
      assert(__modules['/lua/ui/uiutil.lua'] == kept)
    )");
  }

  TEST_F(
    LuaLobbyReload,
    APresetThatCantBeSavedIsLoggedAndTheLaunchGoesOn
  )
  {
    // The hook runs in one chunk with FAF's file, as the engine loads them.
    Run("function CreateUI() end\nfunction SaveLastGamePreset() error('no map') end\n" + m_presetsHook);
    Run(R"(
      SaveLastGamePreset()
      assert(table.getn(warned) == 1 and string.find(warned[1], 'no map', 1, true))
    )");
  }
} // namespace
