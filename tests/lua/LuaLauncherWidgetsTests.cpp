// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The launcher's shared pieces (data/scfa/modules/lua/ui/launcher/widgets.lua) without the launcher: which picture a
// mod shows, and how a virtual row reuses a mod or map thumbnail.

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaLauncherWidgets : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/widgets.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      const std::string source{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
      Run(
        R"(
        function LOG() end
        files = {}
        lookups = 0
        function DiskGetFileInfo(path) lookups = lookups + 1 return files[path] and {} or false end
        local function Edge()
          return setmetatable({ Set = function(self, value) self.value = value end },
                              { __call = function() return 100 end })
        end
        local function Noop() end
        local function Control()
          return { Left = Edge(), Right = Edge(), Top = Edge(), Bottom = Edge(), Width = Edge(), Height = Edge(),
                   Depth = Edge(), SetText = Noop, SetSolidColor = Noop }
        end
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then
            return { Colors = {}, Scale = function(n) return n end,
                     Rect = Control, Cell = Control, Panel = Control, SetText = Noop, SetColor = Noop,
                     SetVisible = function(control, visible) control.visible = visible end }
          elseif path == '/lua/maui/group.lua' then
            return { Group = Control }
          elseif path == '/lua/maui/bitmap.lua' then
            return { Bitmap = function()
              local image = { Left = Edge(), Top = Edge(), Depth = Edge(), loads = 0 }
              function image:DisableHitTest() end
              function image:SetTexture(texture) self.texture = texture self.loads = self.loads + 1 end
              return image
            end }
          elseif path == '/lua/maui/layouthelpers.lua' then
            return { SetDimensions = Noop, AtVerticalCenterIn = Noop, AtLeftTopIn = Noop, SetHeight = Noop }
          end
          return {}
        end)"
      );
      Run(source);
    }
  };

  TEST_F(
    LuaLauncherWidgets,
    AModShowsItsOwnIconElseTheIconInItsFolderElseNone
  )
  {
    Run("files['/mods/hud/hud.png'] = true files['/mods/eco/icon.png'] = true");
    EXPECT_EQ(Str("return ModIcon({ icon = '/mods/hud/hud.png', location = '/mods/hud' })"), "/mods/hud/hud.png");
    EXPECT_EQ(Str("return ModIcon({ icon = '/mods/eco/gone.png', location = '/mods/eco' })"), "/mods/eco/icon.png");
    EXPECT_EQ(Str("return ModIcon({ icon = '', location = '/mods/eco' })"), "/mods/eco/icon.png");
    EXPECT_TRUE(Bool("return ModIcon({ icon = '/mods/x/x.png', location = '/mods/x' }) == nil"));
    EXPECT_TRUE(Bool("return ModIcon(nil) == nil"));
  }

  TEST_F(
    LuaLauncherWidgets,
    AModsPictureIsLookedUpOnce
  )
  {
    Run(
      "files['/mods/eco/icon.png'] = true eco = { location = '/mods/eco' } ModIcon(eco) first = lookups ModIcon(eco)"
    );
    EXPECT_EQ(Num("return lookups"), Num("return first"));
    EXPECT_EQ(Str("return ModIcon(eco)"), "/mods/eco/icon.png");
    Run("bare = { location = '/mods/x' } ModIcon(bare) first = lookups");
    EXPECT_TRUE(Bool("return ModIcon(bare) == nil and lookups == first"));
  }

  TEST_F(
    LuaLauncherWidgets,
    AReusedRowDropsThePreviousModsPicture
  )
  {
    Run(R"(
      thumb = Thumbnail({ Depth = function() return 1 end }, 22, function() return 0 end)
      thumb:ShowPath('/mods/hud/hud.png')
      thumb:ShowPath('/mods/hud/hud.png')
    )");
    EXPECT_TRUE(Bool("return thumb.visible == true"));
    EXPECT_EQ(Num("return thumb.loads"), 1.0);
    Run("thumb:ShowPath(nil)");
    EXPECT_TRUE(Bool("return thumb.visible == false and thumb.path == nil"));
    Run("thumb:ShowPath('/mods/hud/hud.png')");
    EXPECT_TRUE(Bool("return thumb.visible == true"));
    EXPECT_EQ(Str("return thumb.texture"), "/mods/hud/hud.png");
  }

  TEST_F(
    LuaLauncherWidgets,
    RightClickSelectsTheCurrentRowWithoutWatching
  )
  {
    Run(R"(
      function ScrollMark() end
      local function Pick(item, double) selected, watched = item.key, double end
      local function Menu(item, row, event)
        target, menuRow, mouseX, mouseY = item.key, row, event.MouseX, event.MouseY
      end
      local columns = { { 'Title', 1, function(item) return item.key end } }
      list = VirtualList({}, columns, Pick, { onContext = Menu })
      list.items = { { key = 'A' }, { key = 'B' } }
      list:Paint()
      row = list.rows[1]
      list.selectedKey = 'B'
      click = { Type = 'ButtonPress', Modifiers = { Right = true }, MouseX = 73, MouseY = 26 }
      handled = row:HandleEvent(click)
    )");
    EXPECT_TRUE(Bool("return handled and menuRow == row and mouseX == 73 and mouseY == 26"));
    EXPECT_TRUE(Bool("return target == 'A' and selected == 'A' and list:Selected().key == 'A' and not watched"));
    Run(R"(
      target = nil
      list:SetItems({})
      handled = row:HandleEvent(click)
    )");
    EXPECT_TRUE(Bool("return not handled and target == nil"));
  }

  TEST_F(
    LuaLauncherWidgets,
    OnlyVisibleReplaysBindMapPicturesAndReusedRowsClearThem
  )
  {
    Run(R"(
      function ScrollMark() end
      function MapPicture(frame)
        function frame:SetMap(folder) self.map = folder end
      end
      reads = 0
      local function Folder(item) reads = reads + 1 return item.folder end
      local function Pick(item, double) if double then watched = item.key end end
      list = VirtualList({}, { { 'Title', 1, function(item) return item.key end, mapThumbnail = Folder } }, Pick)
      list.items = { { key = 'A', folder = 'alpha' }, { key = 'B', folder = 'beta' }, { key = 'C' } }
      list:Paint()
      first, second = list.rows[1].mapFrame, list.rows[2].mapFrame
    )");
    EXPECT_EQ(Num("return reads"), 2.0); // Two 38-unit rows fit into the 100-unit body.
    EXPECT_EQ(Str("return first.map"), "alpha");
    Run("list:ScrollLines(nil, 1)");
    EXPECT_EQ(Str("return first.map"), "beta");
    EXPECT_TRUE(Bool("return second.visible and second.map == nil"));
    Run("list.rows[1]:HandleEvent({ Type = 'ButtonDClick', Modifiers = { Left = true } })");
    EXPECT_EQ(Str("return watched"), "B");
    Run("list:SetItems({})");
    EXPECT_TRUE(Bool("return not first.visible and not second.visible and first.map == nil"));
  }
} // namespace
