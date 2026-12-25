// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The chat settings window of the updated look (data/scfa/modules/lua/ui/game/chatsetglass.lua): whom it offers to
// mute, and the hook that opens it in place of FAF's (data/scfa/lua/ui/game/chat/config/ChatConfigInterface.lua).

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  [[nodiscard]] std::string LuaFile(
    const std::string& name
  )
  {
    std::ifstream in(name, std::ios::binary);
    EXPECT_TRUE(in.good()) << name;
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  class LuaChatSettings : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        warned, did = {}, {}
        function LOG() end
        function WARN(text) table.insert(warned, text) end
        available = true
        modules = {
          ['/scfa/modules/lua/ui/remaster/vector.lua'] = { Parts = {} },
          ['/scfa/modules/lua/ui/remaster/glass.lua'] = {},
          ['/scfa/modules/lua/ui/game/glasswin.lua'] = { Available = function() return available end },
          ['/lua/ui/game/chat/config/ChatConfigController.lua'] = { Cancel = function() table.insert(did, 'draft') end },
          ['/lua/ui/game/multifunction.lua'] = { CloseMapDialog = function() end },
          ['/scfa/modules/lua/ui/game/chatsetglass.lua'] = {
            Open = function(onClosed)
              if broken then error('no drawing', 0) end
              table.insert(did, 'glass')
              return { Close = function() table.insert(did, 'closed') end,
                       Cancel = function() table.insert(did, 'cancelled') onClosed() end }
            end,
            Abandon = function() table.insert(did, 'abandoned') end,
          },
        }
        function import(path) return modules[path] or {} end
        function Load(source)
          local env = setmetatable({}, { __index = _G })
          local module = assert(loadstring(source))
          setfenv(module, env)
          module()
          return env
        end
        function Did()
          local text = table.concat(did, ' ')
          did = {}
          return text
        end
      )");
      Give("windowSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/chatsetglass.lua"));
      Give("hookSource", LuaFile(SCFA_HOOK_LUA_DIR "/ui/game/chat/config/ChatConfigInterface.lua"));
      Run(R"(
        -- FAF's module with the hook appended, as the game loads it
        face = Load([[
          function Open() table.insert(did, 'faf') end
          function Close() table.insert(did, 'faf closed') end
          function Toggle() table.insert(did, 'faf toggled') end
        ]] .. '\n' .. hookSource)
      )");
    }

    void Give(
      const char* const name,
      const std::string& text
    )
    {
      lua_pushlstring(L(), text.data(), text.size());
      lua_setglobal(L(), name);
    }
  };

  TEST_F(
    LuaChatSettings,
    TheOtherPlayersCanBeMutedInTheOrderOfTheirArmies
  )
  {
    Run(R"(
      local window = Load(windowSource)
      local out = {}
      for _, player in window.Players({ focusArmy = 2, armiesTable = {
        [4] = { nickname = 'Four' }, [1] = { nickname = 'One' }, [2] = { nickname = 'Me' },
        [3] = { nickname = 'Villagers', civilian = true }, [5] = {} } }) do
        table.insert(out, player.id .. player.name)
      end
      assert(table.concat(out, ' ') == '1One 4Four', table.concat(out, ' '))
      -- a replay's viewer has no army of their own
      assert(table.getn(window.Players({ focusArmy = -1, armiesTable = { { nickname = 'One' } } })) == 1)
      assert(table.getn(window.Players(nil)) == 0)
    )");
  }

  TEST_F(
    LuaChatSettings,
    TheUpdatedWindowOpensOnceAndTheButtonClosesIt
  )
  {
    Run(R"(
      face.Toggle()
      assert(Did() == 'draft glass')
      face.Open()
      assert(Did() == '')
      face.Toggle()
      assert(Did() == 'cancelled')
      face.Toggle()
      assert(Did() == 'draft glass')
      face.Close()
      assert(Did() == 'closed faf closed')
      face.Close()
      assert(Did() == 'faf closed')
    )");
  }

  TEST_F(
    LuaChatSettings,
    FafsWindowStandsInWhenTheLookIsOffOrTheOtherFails
  )
  {
    Run(R"(
      broken = true
      face.Open()
      assert(Did() == 'draft abandoned faf' and table.getn(warned) == 1)
      available = false
      face.Open()
      assert(Did() == 'faf')
      face.Toggle()
      assert(Did() == 'faf toggled')
    )");
  }
} // namespace
