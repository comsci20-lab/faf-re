// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The launcher's Mods page (data/scfa/modules/lua/ui/launcher/modspage.lua) without the launcher: which installed mods
// its local tab lists for a type and a search, and how a new mod is submitted.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherMods : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/modspage.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(
        R"(
        function LOG() end
        theme = { Colors = {}, Scale = function(n) return n end }
        widgets, layout = {}, {}
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then return theme end
          if path == '/scfa/modules/lua/ui/launcher/widgets.lua' then return widgets end
          if path == '/lua/maui/layouthelpers.lua' then return layout end
          if path == '/scfa/modules/lua/ui/launcher/upload.lua' then return _G end
          return {}
        end
        installed = {
          ['uid-hud'] = { name = 'Supreme HUD', author = 'Ann', ui_only = true },
          ['uid-eco'] = { name = 'eco manager', author = 'Bo', ui_only = true },
          ['uid-bal'] = { name = 'Balance Patch', author = 'Ann', ui_only = false },
          ['uid-new'] = { name = 'New Units', author = 'Cy' },
        }
        function Names(modType, filter)
          local names = {}
          for _, mod in InstalledMatching(installed, modType, filter) do
            table.insert(names, mod.name .. '=' .. mod.key)
          end
          return table.concat(names, ',')
        end)"
      );
      Run(source);
    }
  };

  TEST_F(
    LuaLauncherMods,
    SubmissionsIncludeNewLocalModsAndExcludeInvalidFolders
  )
  {
    Run(R"(
      mods = {
        a = { name = 'HUD', location = '/mods/New HUD/', author = 'Creator' },
        b = { name = 'AI', location = '/mods/Bot' },
        c = { location = '/maps/Other' }, d = { location = '/mods/..' },
        e = { location = '/mods/folder/sub' }, f = { location = '/mods/..\\other' },
        g = { location = '/mods/C:disk' }, h = {},
      }
      rows = SubmissionList(mods, '')
    )");
    ASSERT_EQ(Num("return table.getn(rows)"), 2);
    EXPECT_EQ(Str("return rows[1].folder"), "Bot");
    EXPECT_EQ(Str("return rows[2].folder"), "New HUD");
    EXPECT_EQ(Str("return SubmissionList(mods, 'new hud')[1].key"), "a");
    EXPECT_EQ(Str("return SubmissionList(mods, 'CREATOR')[1].key"), "a");
    EXPECT_EQ(Num("return table.getn(SubmissionList(mods, 'other'))"), 0);
  }

  TEST_F(
    LuaLauncherMods,
    OnlyAnExplicitSignedInConfirmationSubmitsTheSelectedFolder
  )
  {
    std::ifstream in(std::string(SCFA_LAUNCHER_LUA_DIR) + "/upload.lua", std::ios::binary);
    ASSERT_TRUE(in.good());
    Run(std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
    Run(R"(
      local function Noop() end
      local edge = { Set = Noop }
      local function Control()
        return { Left = edge, Right = edge, Top = edge, Bottom = edge, Width = edge, Height = edge,
                 Destroy = Noop, SetNeedsFrameUpdate = Noop, SetLabel = Noop, SetText = Noop,
                 OnChange = function(self, fn) filter = fn end,
                 SetEnabled = function(self, enabled) self.enabled = enabled end }
      end
      setmetatable(layout, { __index = function() return Noop end })
      theme.Title, theme.Cell, theme.Text, theme.TextField, theme.Paragraph = Control, Control, Control, Control, Control
      theme.SetText, theme.SetColor, theme.SizeFromEdges = Noop, Noop, Noop
      buttons = {}
      function theme.Button(parent, label, click)
        local button = Control()
        button.click = click
        buttons[label] = button
        return button
      end
      function widgets.Modal() local cover = Control() cover.panel = Control() return cover end
      widgets.ModIcon = Noop
      function widgets.VirtualList(parent, columns, pick)
        list = Control()
        function list:SetItems(items) self.items = items end
        function list:Selected() if self.selectedKey then return self.items[1] end end
        function list:Select() self.selectedKey = self.items[1].key pick(self.items[1], false) end
        return list
      end
      calls = 0
      function FafLibrary_ModsFolder() return 'Mods' end
      function FafLibrary_Upload(request) calls = calls + 1 sent = request return 3 end
      function FafLibrary_Job(id)
        if calls == 1 then
          return { state = 'failed', message = 'HTTP 403. Sign out of FAF and sign back in to allow mod uploads.' }
        end
        return { state = 'done' }
      end
      launcher = { lastStatus = {} }
      ChooseMod(launcher, { uid = { name = 'New mod', version = 1, location = '/mods/MyFolder' } })
      list:Select()
      filter('hidden')
    )");
    EXPECT_TRUE(Bool("return not buttons.Review.enabled and not list:Selected()"));
    Run("filter('new') list:Select() buttons.Review.click() dialog = Current() dialog:Upload()");
    EXPECT_TRUE(Bool("return calls == 0 and not buttons.Upload.enabled and dialog.subject.version == 1"));
    Run("launcher.lastStatus = { lobby = 'signedin', login = 'Author' } dialog:Poll()");
    EXPECT_TRUE(Bool("return calls == 0 and buttons.Upload.enabled"));
    Run("buttons.Upload.click() dialog:Upload() dialog:Poll() dialog:Poll()");
    EXPECT_TRUE(Bool("return calls == 1 and not dialog.done and buttons.Upload.enabled"));
    EXPECT_EQ(
      Str("return dialog.statusText"), "Not uploaded: HTTP 403. Sign out of FAF and sign back in to allow mod uploads."
    );
    Run("buttons.Upload.click() dialog:Upload() dialog:Poll() dialog:Upload()");
    EXPECT_TRUE(Bool("return calls == 2 and dialog.done and not buttons.Upload.enabled"));
    EXPECT_EQ(Str("return sent.kind .. '/' .. sent.folder"), "mod/MyFolder");
  }

  TEST_F(
    LuaLauncherMods,
    AllListsEveryInstalledModByNameWhateverItsCase
  )
  {
    EXPECT_EQ(
      Str("return Names('', '')"), "Balance Patch=uid-bal,eco manager=uid-eco,New Units=uid-new,Supreme HUD=uid-hud"
    );
  }

  TEST_F(
    LuaLauncherMods,
    UiAndSimSplitByUiOnlyAndAModWithoutTheFieldIsSim
  )
  {
    EXPECT_EQ(Str("return Names('UI', '')"), "eco manager=uid-eco,Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('SIM', '')"), "Balance Patch=uid-bal,New Units=uid-new");
  }

  TEST_F(
    LuaLauncherMods,
    TheSearchMatchesNameOrAuthorWithinTheType
  )
  {
    EXPECT_EQ(Str("return Names('', 'ann')"), "Balance Patch=uid-bal,Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('UI', 'ann')"), "Supreme HUD=uid-hud");
    EXPECT_EQ(Str("return Names('SIM', 'units')"), "New Units=uid-new");
    EXPECT_EQ(Str("return Names('UI', 'units')"), "");
  }
} // namespace
