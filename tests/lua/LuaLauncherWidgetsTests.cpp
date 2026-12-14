// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// The launcher's shared pieces (data/scfa/modules/lua/ui/launcher/widgets.lua) without the launcher: which picture a
// mod shows, and a list row's thumbnail that is reused for another mod.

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
          return { Set = function(self, value) self.value = value end }
        end
        function import(path)
          if path == '/scfa/modules/lua/ui/launcher/theme.lua' then
            return { Colors = {}, Scale = function(n) return n end,
                     SetVisible = function(control, visible) control.visible = visible end }
          elseif path == '/lua/maui/bitmap.lua' then
            return { Bitmap = function()
              local image = { Left = Edge(), Top = Edge(), Depth = Edge(), loads = 0 }
              function image:DisableHitTest() end
              function image:SetTexture(texture) self.texture = texture self.loads = self.loads + 1 end
              return image
            end }
          elseif path == '/lua/maui/layouthelpers.lua' then
            return { SetDimensions = function() end, AtVerticalCenterIn = function() end }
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
} // namespace
