// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The Notify window of the updated look (data/scfa/modules/lua/ui/game/notifyglass.lua): what it lists, what its
// switches do, and the hook that opens it in place of FAF's (data/scfa/lua/ui/notify/customiser.lua).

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

  class LuaNotify : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        warned, did, profile = {}, {}, {}
        function LOG() end
        function WARN(text) table.insert(warned, text) end
        function table.deepcopy(t)
          if type(t) ~= 'table' then return t end
          local copy = {}
          for k, v in t do copy[k] = table.deepcopy(v) end
          return copy
        end
        local function Note(name)
          return function(a, b) table.insert(did, name .. ' ' .. tostring(a) .. ' ' .. tostring(b)) end
        end
        available = true
        modules = {
          ['/lua/ui/notify/notify.lua'] = { toggleNotifyPermanent = Note('all'), toggleCustomMessages = Note('custom'),
            toggleCategoryChat = Note('category') },
          ['/lua/ui/notify/notifyoverlay.lua'] = { toggleOverlay = Note('overlay') },
          ['/lua/user/prefs.lua'] = { GetFromCurrentProfile = function(key) return profile[key] end },
          ['/scfa/modules/lua/ui/remaster/vector.lua'] = { Parts = {} },
          ['/scfa/modules/lua/ui/game/glasswin.lua'] = { Available = function() return available end },
          ['/scfa/modules/lua/ui/uiscale.lua'] = { Fitted = function(_, _, build) build() end },
          ['/scfa/modules/lua/ui/game/notifyglass.lua'] = {
            Open = function(o)
              if broken then error('no drawing', 0) end
              table.insert(did, 'glass')
              opened = o
              return { Cancel = function() table.insert(did, 'closed') o.OnClosed() end }
            end,
            Abandon = function() table.insert(did, 'abandoned') end },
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
          local text = table.concat(did, ', ')
          did = {}
          return text
        end
      )");
      Give("windowSource", LuaFile(SCFA_GAME_UI_LUA_DIR "/notifyglass.lua"));
      Give("hookSource", LuaFile(SCFA_HOOK_LUA_DIR "/ui/notify/customiser.lua"));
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
    LuaNotify,
    TheMessagesStandInGroupsByWhatTheyAreAbout
  )
  {
    Run(R"(
      local window = Load(windowSource)
      local text = {}
      for _, group in window.Groups({
        tech = { b = 'B!', a = 'A!' }, uef = { a = 'mine', unknown = 'x' }, nomads = { a = 'n' }, other = { unknown = 'x' },
        extra = { a = 'x' } }, { a = 'Zulu', b = 'Alpha' }, { uef = 1, aeon = 2 }) do
        local words = group.key .. ':'
        for _, entry in group.entries do
          words = words .. ' ' .. entry.name .. '=' .. entry.text
        end
        table.insert(text, words)
      end
      text = table.concat(text, ' | ')
      assert(text == 'uef: Zulu=mine | tech: Alpha=B! Zulu=A!', text)
    )");
  }

  TEST_F(
    LuaNotify,
    EachSwitchTurnsItsOwnThingOver
  )
  {
    Run(R"(
      local window = Load(windowSource)
      profile.Notify_tech_disabled = true
      assert(window.IsOn('acus') and not window.IsOn('tech'))
      window.Switch('all')
      window.Switch('overlay')
      window.Switch('custom')
      window.Switch('tech')
      profile.Notify_all_disabled = true
      window.Switch('all')
      local text = Did()
      assert(text == 'all true nil, overlay true false, custom true nil, category tech nil, all false nil', text)
    )");
  }

  TEST_F(
    LuaNotify,
    ANewMessageLeavesTheOriginalsAsTheyWere
  )
  {
    Run(R"(
      function Hooked()
        return Load([[
          defaultMessageTable = { uef = { Shield = 'Shield', LeftPod = 'Left Drone' }, tech = { x = 'T2' } }
          clarityTable, factions = { Shield = 'Shield' }, { uef = 1 }
          popup, kept = nil, defaultMessageTable
          function notifyOptions() return kept end
          function SavePrefs(messages) kept = messages end
          function CloseUI() end
          function CreateUI() table.insert(did, 'faf') end
        ]] .. '\n' .. hookSource)
      end
      local hook = Hooked()
      hook.CreateUI()
      assert(Did() == 'glass')
      opened.Change('uef', 'Shield', 'Bubble')
      assert(opened.Messages().uef.Shield == 'Bubble' and opened.Messages().uef.LeftPod == 'Left Drone')
      assert(hook.defaultMessageTable.uef.Shield == 'Shield', 'what others see without custom messages')
      assert(opened.Default('uef', 'Shield') == 'Shield' and opened.Default('uef', 'nothing') == '')
      opened.Reset()
      assert(opened.Messages().uef.Shield == 'Shield')
      opened.Change('tech', 'x', 'HQ')
      assert(opened.Default('tech', 'x') == 'T2', 'a change after the reset')

      -- the same button closes it and opens it again
      hook.CreateUI()
      hook.CreateUI()
      local text = Did()
      assert(text == 'closed, glass', text)
      hook.CloseUI()
      assert(Did() == 'closed')

      -- one that can't be drawn or fails leaves FAF's window
      available = false
      hook.CreateUI()
      assert(Did() == 'faf')
      available, broken = true, true
      hook.CreateUI()
      assert(Did() == 'abandoned, faf' and table.getn(warned) == 1)
    )");
  }
} // namespace
