// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Which patch notes the lobby opens (data/scfa/lua/ui/lobby/changelog/changelogdialog.lua): the launcher's page or
// FAF's own window, by the options Remastered UI look and Launcher-style menus.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLobbyPatchNotes : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(R"(
        function LOG() end
        function WARN(text) warned = text end
        local function Noop() end
        local function Edge() return setmetatable({ Set = Noop }, { __call = function() return 1000 end }) end
        local function Control()
          return setmetatable({ Left = Edge(), Top = Edge(), Right = Edge(), Bottom = Edge(), Width = Edge(),
                                Height = Edge(), Depth = Edge() }, { __index = function() return Noop end })
        end
        function GetFrame() return Control() end
        function IsDestroyed() return false end
        remastered, menus = false, false
        local any = setmetatable({}, { __index = function() return Noop end })
        local modules = {
          ['/lua/maui/group.lua'] = { Group = Control },
          ['/scfa/modules/lua/ui/launcher/theme.lua'] = { Scale = function(n) return n end, Button = Control },
          ['/scfa/modules/lua/ui/launcher/widgets.lua'] = {
            FrameUnits = function() return 1920, 1080 end,
            Modal = function() return { panel = Control() } end },
          ['/scfa/modules/lua/ui/launcher/changelog.lua'] = { Build = function()
            if broken then error('no page') end
            return { items = {}, document = {}, Refresh = Noop }
          end },
          ['/scfa/modules/lua/ui/remaster/remaster.lua'] = { Enabled = function() return remastered end },
          ['/scfa/modules/lua/ui/fafstart.lua'] = { On = function() return menus end },
        }
        function import(path) return modules[path] or any end
        -- FAF's own functions, which the hook replaces
        function CreateChangelogDialog() return 'faf' end
        function CloseChangelogDialog() end
        function IsOpen() return false end
        function Opened()
          local dialog = CreateChangelogDialog(GetFrame())
          return dialog == 'faf' and 'faf' or CurrentLauncherChangelog() == dialog and 'ours' or 'nothing'
        end
      )");
      std::ifstream in(std::string(SCFA_HOOK_LUA_DIR) + "/ui/lobby/changelog/changelogdialog.lua", std::ios::binary);
      ASSERT_TRUE(in.good());
      Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()}.c_str());
    }
  };

  TEST_F(
    LuaLobbyPatchNotes,
    FafWindowOnlyWithBothOptionsOff
  )
  {
    Run(R"(
      assert(Opened() == 'faf', 'both off')
      menus = true
      assert(Opened() == 'ours', 'launcher-style menus')
      -- A game FAF's client started: Launcher-style menus on Auto is off there, the updated look still brings ours.
      menus, remastered = false, true
      assert(Opened() == 'ours', 'the updated look alone')
      assert(warned == nil, tostring(warned))
    )");
  }

  TEST_F(
    LuaLobbyPatchNotes,
    FafWindowWhenThePageFails
  )
  {
    Run(R"(
      remastered, broken = true, true
      assert(Opened() == 'faf')
      assert(string.find(warned, 'no page', 1, true))
    )");
  }
} // namespace
