// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Run the launcher's and game's scale transitions without a window.

#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "LuaTestSupport.h"

namespace
{
  class LuaUiScale : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      const std::string path = std::string(SCFA_LAUNCHER_LUA_DIR) + "/../uiscale.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      Run(R"(
        options = { ui_scale = 1.25, ui_scale_auto = false }
        active = false
        function SessionIsActive() return active end
        function GetNumRootFrames() return 0 end
        function LOG() end
        -- LayoutHelpers.ScaleNumber rounds down after applying the layout scale.
        function PointSize(points) return math.floor(layout * FontSize(points)) end
        function import(path)
          if path == '/lua/user/prefs.lua' then
            return {
              GetCurrentProfile = function() return 1 end,
              GetFromCurrentProfile = function() return options end,
              SetToCurrentProfile = function(key, value) options = value end,
            }
          elseif path == '/lua/maui/layouthelpers.lua' then
            return {
              GetPixelScaleFactor = function() return layout end,
              SetPixelScaleFactor = function(value) layout = value end,
            }
          end
          return {}
        end
      )");
      Run(std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()));
      Run("layout = StartupScale()");
    }
  };

  TEST_F(
    LuaUiScale,
    ExistingProfileInheritsTheOldScaleOnlyOnce
  )
  {
    EXPECT_EQ(Num("return options.menu_scale"), 1.25);
    EXPECT_EQ(Num("return PointSize(16)"), 20);
    Run("options.ui_scale = 1");
    EXPECT_EQ(Num("return StartupScale()"), 1.25);
    Run("active = true");
    EXPECT_EQ(Num("return StartupScale()"), 1);
  }

  TEST_F(
    LuaUiScale,
    BackgroundBattleUsesMenuTextAndMatchRestoresHudEvenAtTheSameLayoutScale
  )
  {
    Run("active = true options.menu_text_scale = 1.5 BeginScreen(true)");
    EXPECT_EQ(Num("return PointSize(14)"), 21);
    Run("BeginScreen(false)");
    EXPECT_EQ(Num("return PointSize(14)"), 17);
    Run("BeginScreen(true)");
    EXPECT_EQ(Num("return PointSize(14)"), 21);
  }

  TEST_F(
    LuaUiScale,
    MenuTextFitsTheRowsAndCanFollowTheLayoutAgain
  )
  {
    Run("options.menu_scale = 1 options.menu_text_scale = 2 BeginScreen(true)");
    EXPECT_EQ(Num("return PointSize(14)"), 21);
    Run("options.menu_text_scale = 0 BeginScreen(true)");
    EXPECT_EQ(Num("return PointSize(14)"), 14);
    EXPECT_EQ(Num("return options.ui_scale"), 1.25);
  }
} // namespace
